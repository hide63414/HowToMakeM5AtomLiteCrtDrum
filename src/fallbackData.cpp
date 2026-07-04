#include "fallbackData.h"

#include "dat/arpeggioAhi_1minBIN565_900_first15.h"
#include "dat/arpeggioAlow_1minBIN565_900_first15.h"
#include "dat/arpeggioBhi_1minBIN565_900_first15.h"
#include "dat/arpeggioBlow_1minBIN565_900_first15.h"
#include "dat/dr_hihat_1minBIN565_900_first15.h"
#include "dat/dr_snare_1minBIN565_900_first15.h"
#include "dat/dr_kick_1minBIN565_900_first15.h"
#include "dat/lowpulse1_1minBIN565_900_first15.h"
#include "dat/lowpulse2_1minBIN565_900_first15.h"
#include "dat/lowpulse3_1minBIN565_900_first15.h"
#include "dat/lowpulse4_1minBIN565_900_first15.h"
#include "dat/lowpulse5_1minBIN565_900_first15.h"
#include "dat/org1_30secBIN565_900_first15.h"
#include "dat/org2_30secBIN565_900_first15.h"
#include "dat/org3_30secBIN565_900_first15.h"
#include "dat/org4_30secBIN565_900_first15.h"
#include "dat/org5_30secBIN565_900_first15.h"
#include "dat/org6_30secBIN565_900_first15.h"
#include "dat/org7_30secBIN565_900_first15.h"
#include "dat/org8_30secBIN565_900_first15.h"
#include "dat/org9_30secBIN565_900_first15.h"
#include "dat/org10_30secBIN565_900_first15.h"
#include "dat/tri1_1minBIN565_900_first15.h"
#include "dat/tri2_1minBIN565_900_first15.h"
#include "dat/tri3_1minBIN565_900_first15.h"
#include "dat/tri4_1minBIN565_900_first15.h"
#include "dat/tri5_1minBIN565_900_first15.h"
#include "dat/tri6_1minBIN565_900_first15.h"
#include "dat/tri7_1minBIN565_900_first15.h"
#include "dat/tri8_1minBIN565_900_first15.h"
#include "dat/tri9_1minBIN565_900_first15.h"
#include "dat/tri10_1minBIN565_900_first15.h"
#include "dat/tri11_1minBIN565_900_first15.h"

const FallbackEntry fallbackList[] = {
  { arpeggioAhi_1minBIN565_900, arpeggioAhi_1minBIN565_900FrameSize, arpeggioAhi_1minBIN565_900FrameCount },
  { arpeggioAlow_1minBIN565_900, arpeggioAlow_1minBIN565_900FrameSize, arpeggioAlow_1minBIN565_900FrameCount },
  { arpeggioBhi_1minBIN565_900, arpeggioBhi_1minBIN565_900FrameSize, arpeggioBhi_1minBIN565_900FrameCount },
  { arpeggioBlow_1minBIN565_900, arpeggioBlow_1minBIN565_900FrameSize, arpeggioBlow_1minBIN565_900FrameCount },
  { dr_hihat_1minBIN565_900, dr_hihat_1minBIN565_900FrameSize, dr_hihat_1minBIN565_900FrameCount },
  { dr_snare_1minBIN565_900, dr_snare_1minBIN565_900FrameSize, dr_snare_1minBIN565_900FrameCount },
  { dr_kick_1minBIN565_900, dr_kick_1minBIN565_900FrameSize, dr_kick_1minBIN565_900FrameCount },
  { lowpulse1_1minBIN565_900, lowpulse1_1minBIN565_900FrameSize, lowpulse1_1minBIN565_900FrameCount },
  { lowpulse2_1minBIN565_900, lowpulse2_1minBIN565_900FrameSize, lowpulse2_1minBIN565_900FrameCount },
  { lowpulse3_1minBIN565_900, lowpulse3_1minBIN565_900FrameSize, lowpulse3_1minBIN565_900FrameCount },
  { lowpulse4_1minBIN565_900, lowpulse4_1minBIN565_900FrameSize, lowpulse4_1minBIN565_900FrameCount },
  { lowpulse5_1minBIN565_900, lowpulse5_1minBIN565_900FrameSize, lowpulse5_1minBIN565_900FrameCount },
  { org1_30secBIN565_900, org1_30secBIN565_900FrameSize, org1_30secBIN565_900FrameCount },
  { org2_30secBIN565_900, org2_30secBIN565_900FrameSize, org2_30secBIN565_900FrameCount },
  { org3_30secBIN565_900, org3_30secBIN565_900FrameSize, org3_30secBIN565_900FrameCount },
  { org4_30secBIN565_900, org4_30secBIN565_900FrameSize, org4_30secBIN565_900FrameCount },
  { org5_30secBIN565_900, org5_30secBIN565_900FrameSize, org5_30secBIN565_900FrameCount },
  { org6_30secBIN565_900, org6_30secBIN565_900FrameSize, org6_30secBIN565_900FrameCount },
  { org7_30secBIN565_900, org7_30secBIN565_900FrameSize, org7_30secBIN565_900FrameCount },
  { org8_30secBIN565_900, org8_30secBIN565_900FrameSize, org8_30secBIN565_900FrameCount },
  { org9_30secBIN565_900, org9_30secBIN565_900FrameSize, org9_30secBIN565_900FrameCount },
  { org10_30secBIN565_900, org10_30secBIN565_900FrameSize, org10_30secBIN565_900FrameCount },
  { tri1_1minBIN565_900, tri1_1minBIN565_900FrameSize, tri1_1minBIN565_900FrameCount },
  { tri2_1minBIN565_900, tri2_1minBIN565_900FrameSize, tri2_1minBIN565_900FrameCount },
  { tri3_1minBIN565_900, tri3_1minBIN565_900FrameSize, tri3_1minBIN565_900FrameCount },
  { tri4_1minBIN565_900, tri4_1minBIN565_900FrameSize, tri4_1minBIN565_900FrameCount },
  { tri5_1minBIN565_900, tri5_1minBIN565_900FrameSize, tri5_1minBIN565_900FrameCount },
  { tri6_1minBIN565_900, tri6_1minBIN565_900FrameSize, tri6_1minBIN565_900FrameCount },
  { tri7_1minBIN565_900, tri7_1minBIN565_900FrameSize, tri7_1minBIN565_900FrameCount },
  { tri8_1minBIN565_900, tri8_1minBIN565_900FrameSize, tri8_1minBIN565_900FrameCount },
  { tri9_1minBIN565_900, tri9_1minBIN565_900FrameSize, tri9_1minBIN565_900FrameCount },
  { tri10_1minBIN565_900, tri10_1minBIN565_900FrameSize, tri10_1minBIN565_900FrameCount },
  { tri11_1minBIN565_900, tri11_1minBIN565_900FrameSize, tri11_1minBIN565_900FrameCount },
};

const int fallbackFileCount = sizeof(fallbackList) / sizeof(fallbackList[0]);
