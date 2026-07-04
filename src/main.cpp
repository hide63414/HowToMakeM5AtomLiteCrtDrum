#include <Arduino.h>

// エディタの自動整形(アルファベット順並び替え)によるエラーを防ぐため
// 以下の順番を固定します
// clang-format off
#include <M5UnitRCA.h>
#include <M5Unified.h>
// clang-format on

#include <SD.h>
#include <Preferences.h>

#include "fallbackData.h"
#include "mp4Dat.h"

const int crtImageHeight = 480; // 縦解像度　横縞本数なので480本は変えない
const int crtImageWidth = 120;  // CRT16bit表示するために横144
const int crtFrameSize = crtImageHeight * 2;
const int fileNumberMax = sizeof(sdDataFile) / sizeof(struct sdBinData) - 1; // ファイル数-1 配列の最大要素

const int sdCsPin = 14;          // AtomLite では CS=-1 を指定すると SD.begin() でエラーになるため、使っていないピンを明示的に指定する
const int spiClkPin = 23;        // SD SPI CLK
const int spiMisoPin = 33;       // SD SPI MISO
const int spiMosiPin = 19;       // SD SPI MOSI
const uint32_t sdSpiFrequency = 40000000; // SD SPI クロック

File dataFile;          // SDカードのファイルを開くためのFileクラス
static M5Canvas canvas; // ブラウン管表示前のスプライト
uint8_t buffer[crtFrameSize]; // 1列分の画像データ　rgb565は1データあたり2バイト　960バイト

int fileNumber = 0;    // 表示ファイル番号　構造体配列の番号
int frame = 0;         // 表示フレームカウント
uint32_t fpsCount = 0; // fps表示用
uint32_t fpsSec = 0;   // fps表示用
bool useFallbackData = false;
bool sdReady = false;
hw_timer_t *timer = NULL; // ハードウエアタイマ
portMUX_TYPE timerMux = portMUX_INITIALIZER_UNLOCKED;     // ミューテックス
                                      // 変数に同時アクセスしないようにする
volatile SemaphoreHandle_t semaphore; // セマフォ　割込みのタイミング同期に使う
volatile uint32_t counter = 0;        // 割込み回数
uint32_t timerus = 33333;             // フレーム周期

// Preferences for storing last selected file number
Preferences prefs;

// Save-on-release logic: when user long-presses to change files repeatedly,
// we only commit the last selection when the button is released.
bool pendingFileSave = false;
uint32_t lastFileChangeMillis = 0;
bool lastBtnAPressed = false;
bool longPressHandled = false;
bool waitForBootButtonRelease = false;
const uint32_t fileChangeRepeatMs = 150;

bool fileCloseOpen(int fNum); // 開いているファイルを閉じてfNum番目のファイルを開く
bool readFrameToBuffer();
void showFileNumber(int fNum); // ファイル番号を表示
void updateScreen(); // スプライトバッファにセットされている画像を表示する
void updateScreenSlidein(); // ファイルから1画面分データを読み込んで左端からスライドイン　ファイル変更時に使う
void setAtomLED(uint16_t c); // 16bitカラー(RGB565)を解析して内蔵LEDを光らせる
bool tryOpenSdFile(int fNum); // SDを再初期化してfNum番目のファイルを開く
void saveCurrentFileSelection() {
  prefs.putInt("fileNumber", fileNumber);
  prefs.putInt("fileSource", useFallbackData ? 1 : 0);
}

// onTimer(): ハードウェアタイマ割り込み。フレーム同期用カウンタを増やし、セマフォを解放する
void IRAM_ATTR onTimer() {
  portENTER_CRITICAL_ISR(&timerMux); // ミューテックスを利用して排他制御
  counter++;
  portEXIT_CRITICAL_ISR(&timerMux);
  xSemaphoreGiveFromISR(semaphore, NULL); // セマフォを開放
}

// setup(): M5UnitRCA と SD を初期化し、保存されたファイル番号を復元して
//             SDまたはフォールバックのいずれかを開き、タイマーを開始する
void setup(void) {
  auto cfg = M5.config();
  cfg.external_display.unit_rca = true; // default=true. use UnitRCA VideoOutput
#if defined(__M5GFX_M5UNITRCA__)        // setting for Unit RCA.
  cfg.unit_rca.logical_width = crtImageWidth;
  cfg.unit_rca.logical_height = crtImageHeight;
  cfg.unit_rca.output_width = crtImageWidth;
  cfg.unit_rca.output_height = crtImageHeight;
  cfg.unit_rca.signal_type = M5UnitRCA::signal_type_t::NTSC_J; //  NTSC / NTSC_J / PAL_M / PAL_N
  cfg.unit_rca.use_psram = M5UnitRCA::use_psram_t::psram_use; // psram_no_use / psram_half_use
  cfg.unit_rca.pin_dac = GPIO_NUM_26;
  cfg.unit_rca.output_level = 128;
#endif

  M5.begin(cfg);

  Serial.begin(115200);

  M5.Display.setFont(&fonts::Font4);
  M5.Display.setColorDepth(16); // 16bitカラー
  M5.Display.setTextSize(1, 4);
  M5.Display.setTextColor(TFT_GREEN);
  M5.Display.setTextDatum(top_right); // ファイル番号右詰め表示

  canvas.setColorDepth(16);
  canvas.createSprite(1, 480);

  SPI.begin(spiClkPin, spiMisoPin, spiMosiPin, -1); // CLK,MISO,MOSI.CS
  sdReady = SD.begin(sdCsPin, SPI, sdSpiFrequency); // AtomLite では CS=-1 が使えないため、使っていない GPIO14 を CS ピンとして指定

  M5.update();
  const bool forceFirstFileAtBoot = M5.BtnA.isPressed();
  waitForBootButtonRelease = forceFirstFileAtBoot;

  // Initialize preferences and restore last selected file number
  prefs.begin("nicos", false);
  int savedFile = prefs.getInt("fileNumber", 0);

  if (!sdReady) {
    Serial.println("Card Mount Failed");
    useFallbackData = true;
    if (forceFirstFileAtBoot) {
      fileNumber = 0;
    } else if (savedFile >= 0 && savedFile < fallbackFileCount) {
      fileNumber = savedFile;
    } else {
      fileNumber = 0;
    }
  } else {
    // SDカードが挿入されていれば起動時はSDを優先
    if (forceFirstFileAtBoot) {
      fileNumber = 0;
    } else if (savedFile >= 0 && savedFile <= fileNumberMax) {
      fileNumber = savedFile;
    } else {
      fileNumber = 0;
    }
    if (!tryOpenSdFile(fileNumber)) {
      Serial.println(F("error opening dataFile, use fallback data"));
      useFallbackData = true;
      if (fileNumber >= fallbackFileCount) {
        fileNumber = 0;
      }
    }
  }

  updateScreenSlidein();      // データを読み込んでスライドイン
  showFileNumber(fileNumber); // ファイル番号表示

  semaphore = xSemaphoreCreateBinary(); // バイナリセマフォ作成
  timer = timerBegin(0, 80, true);      // タイマ作成 80MHzを80分周
  timerAttachInterrupt(timer, &onTimer, true);
  timerAlarmWrite(timer, timerus, true); // タイマ周期設定
  timerAlarmEnable(timer);               // タイマ有効化
}

// loop(): ボタン入力と長押しファイル切り替えを処理し、
//          フレーム読み込み・表示・LED更新を繰り返す
void loop(void) {
  if (dataFile || useFallbackData) {
    while (useFallbackData || dataFile.available()) {
      M5.update(); // ボタン情報更新

      // 長押しとリリースを判定して保存処理を制御
      const bool currentBtnAPressed = M5.BtnA.isPressed();

      if (waitForBootButtonRelease) {
        if (lastBtnAPressed && !currentBtnAPressed) {
          waitForBootButtonRelease = false;
          pendingFileSave = false;
          longPressHandled = false;
          saveCurrentFileSelection();
          Serial.println("boot button release confirmed");
        }
        lastBtnAPressed = currentBtnAPressed;
        showFileNumber(fileNumber);
        delayMicroseconds(500000);
      } else {
        if (lastBtnAPressed && !currentBtnAPressed) {
          // button was released
          if (pendingFileSave) {
            saveCurrentFileSelection();
            pendingFileSave = false;
            Serial.printf("saved fileNumber=%d, source=%d\n", fileNumber, useFallbackData ? 1 : 0);
          }
          longPressHandled = false;
        }
        lastBtnAPressed = currentBtnAPressed;

        if (currentBtnAPressed) {
          const uint32_t now = millis();
          const bool shouldRepeat = longPressHandled && (now - lastFileChangeMillis >= fileChangeRepeatMs);
          if ((M5.BtnA.pressedFor(200) && !longPressHandled) || shouldRepeat) {
            timerAlarmDisable(timer);

            if (useFallbackData) {
              fileNumber++;
              if (fileNumber >= fallbackFileCount) {
                fileNumber = 0;
              }
            } else {
              fileNumber++;
              if (fileNumber > fileNumberMax) {
                fileNumber = 0;
              }
              if (!fileCloseOpen(fileNumber)) {
                // SD読込できなくなったらメモリに切り替える
                useFallbackData = true;
                sdReady = false;
                if (fileNumber >= fallbackFileCount) {
                  fileNumber = 0;
                }
                frame = 0;
                if (dataFile) {
                  dataFile.close();
                }
              } else {
                frame = 0;
              }
            }

            if (useFallbackData) {
              frame = 0;
            }

            updateScreenSlidein();
            showFileNumber(fileNumber);
            pendingFileSave = true;
            longPressHandled = true;
            lastFileChangeMillis = now;
            delayMicroseconds(400000);
            timerAlarmEnable(timer);
          } else if (!longPressHandled) { // クリック時はファイル番号表示だけ
            showFileNumber(fileNumber);
            delayMicroseconds(500000);
          }
        }

        // リリース時に保存を確定
        if (!currentBtnAPressed && pendingFileSave) {
          saveCurrentFileSelection();
          pendingFileSave = false;
          longPressHandled = false;
          Serial.printf("saved fileNumber=%d, source=%d\n", fileNumber, useFallbackData ? 1 : 0);
        }
      }

      if (!readFrameToBuffer()) {
        Serial.println(F("error reading frame, use fallback data"));
        // 読み込み失敗はSD未使用へ切り替える
        if (sdReady) {
          sdReady = false;
          Serial.println(F("sdReady=false (read failure)"));
        }
        useFallbackData = true;
        frame = 0;
        continue;
      }

      // 読み込んだ1列分をスプライトにセット
      canvas.setBuffer(buffer, 1, crtImageHeight, 16);
      canvas.setPivot(0, 0);
      xSemaphoreTake(semaphore, portMAX_DELAY); // タイマー割り込みでセマフォ開放されるのを待つ、解放されたらセマフォ取得
      updateScreen(); // bufferデータを表示

      int state;
      portENTER_CRITICAL(&timerMux);
      state = counter % 3;
      portEXIT_CRITICAL(&timerMux);

      // 使用している縞模様をすべて見たときに色が異なるラインを選び、
      // 点滅時にLEDの色を変えるためのサンプル位置
      const int ledSampleIndexA = 0;
      const int ledSampleIndexB = 442;

      uint16_t color = 0;
      if (state == 1) {
        color = (buffer[ledSampleIndexB] << 8) | buffer[ledSampleIndexB + 1];
      } else if (state == 2) {
        color = (buffer[ledSampleIndexA] << 8) | buffer[ledSampleIndexA + 1];
      }
      setAtomLED(color);

      // Count Frame rate
      fpsCount++;
      if (fpsSec != millis() / 1000) {
        fpsSec = millis() / 1000;
        // Serial.printf("fileNum:%d,fps:%d\r\n", fileNumber, fpsCount);
        fpsCount = 0;
      }
    }
  } else {
    Serial.println(F("error opening dataFile"));
  }
}

// updateScreen(): 現在のバッファをディスプレイに出力し、
//                 フレームインデックスを進める
void updateScreen() {
  canvas.pushRotateZoom(
      &M5.Display, crtImageWidth / 2, 0, 0, crtImageWidth, 1); // crt 120x480に表示 Xの中央60 Y0 角度0　横倍率120　縦倍率1
  frame++;
  if (useFallbackData) {
    int idx = fileNumber;
    if (idx < 0 || idx >= fallbackFileCount) {
      idx = 0;
    }
    const FallbackEntry &fe = fallbackList[idx];
    if (frame >= fe.frameCount) {
      frame = 0;
    }
    return;
  }
  if (dataFile.position() >=
      (crtImageHeight * sdDataFile[fileNumber].frameNum) * 2) {
    dataFile.seek(0);
    frame = 0;
  }
  // Serial.printf("frame:%d\r\n", frame); //
  // 毎フレームのSerial通信は遅延の原因になるためコメントアウト
}

// updateScreenSlidein(): 1フレーム分を読み込んでから、
//                        左からスライドイン表示する
void updateScreenSlidein() {
  readFrameToBuffer(); // 480バイト分バッファに読み込む
  canvas.setBuffer(buffer, 1, crtImageHeight, 16); // canvasバッファにセット 1x480
  canvas.setPivot(0, 0);
  for (int i = -(crtImageWidth * 3) / 2; i < (crtImageWidth / 2 + 1); i += 2) { // 浮動小数点演算(-1.5)を整数演算に最適化
    canvas.pushRotateZoom(&M5.Display, i, 0, 0, crtImageWidth, 1); // crt 120x480を、-180~61まで順にスライドさせる
  }
}

// readFrameToBuffer(): SDまたはフォールバックメモリから次のフレームを読み込み、
//                      buffer に格納する
bool readFrameToBuffer() {
  if (useFallbackData) {
    int idx = fileNumber;
    if (idx < 0 || idx >= fallbackFileCount) idx = 0;
    const FallbackEntry &fe = fallbackList[idx];

    // フレーム数の範囲チェック
    if (frame >= fe.frameCount) {
      frame = 0;
    }
    const uint32_t offset = (uint32_t)frame * fe.frameSize;

    // フォールバックデータのフレームサイズが期待値より小さい場合は読み出し失敗扱い
    if (fe.frameSize < (uint32_t)crtFrameSize) {
      return false;
    }
    memcpy(buffer, fe.data + offset, crtFrameSize);
    return true;
  }

  if (!dataFile) {
    return false;
  }

  return dataFile.read(buffer, crtFrameSize) == crtFrameSize;
}

// showFileNumber(): 現在のファイル番号を画面に表示し、
//                   SD/フォールバックで色を切り替える
void showFileNumber(int fNum) {
  String label = String(fNum + 1);
  M5.Display.setTextSize(1, 4);
  M5.Display.setTextDatum(top_right);
  // SD のデータを使っているときは緑、メモリ(フォールバック)のときは紫で表示
  // 紫は16bitカラーマゼンタ(0xF81F)を使用
  uint16_t col = useFallbackData ? 0xF81F : TFT_GREEN;
  // Clear previous number area to avoid leftover digits
  // x=0,y=30,width=crtImageWidth,height=40 should cover the top-right number area
  M5.Display.fillRect(0, 30, crtImageWidth, 40, TFT_BLACK);
  M5.Display.setTextColor(col);
  M5.Display.drawString(label, 110, 50);
}

// fileCloseOpen(): 開いているSDファイルを閉じ、
//                  指定インデックスのファイルを開く
bool fileCloseOpen(int fNum) {
  if (dataFile) {
    dataFile.close();
  }
  dataFile = SD.open("/nicos/BIN565_900data/" + String(sdDataFile[fNum].filename));
  frame = 0;
  if (!dataFile) {
    // if opening failed, treat SD as unavailable
    if (sdReady) {
      sdReady = false;
      Serial.println(F("sdReady=false (open failed)"));
    }
  }
  return (bool)dataFile;
}

// tryOpenSdFile(): SD を再初期化して指定ファイルを開く。成功なら true
bool tryOpenSdFile(int fNum) {
  if (!SD.begin(14, SPI, 40000000)) {
    return false;
  }
  sdReady = true;
  return fileCloseOpen(fNum);
}

// setAtomLED(): RGB565 値を NeoPixel 用 RGB に変換し、AtomLite の LED を点灯する
void setAtomLED(uint16_t c) {
  if (c == 0) {
    neopixelWrite(27, 0, 0, 0);
    return;
  }
  // RGB565から各色を抽出しつつ、計算を1回にまとめて直接「明るさ50」の8bit値(0-255)に変換する
  // 5bit(0-31)の赤・青は * 50 / 31
  // 6bit(0-63)の緑は * 50 / 63
  uint8_t r = ((c >> 11) & 0x1F) * 50 / 31;
  uint8_t g = ((c >> 5) & 0x3F) * 50 / 63;
  uint8_t b = (c & 0x1F) * 50 / 31;

  // AtomLiteのLED (GPIO27) に書き込み
  neopixelWrite(27, r, g, b);
}
