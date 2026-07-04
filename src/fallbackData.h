#ifndef FALLBACKDATA_H
#define FALLBACKDATA_H

#include <stdint.h>

struct FallbackEntry {
  const uint8_t *data;
  uint32_t frameSize;
  uint32_t frameCount;
};

extern const FallbackEntry fallbackList[];
extern const int fallbackFileCount;

#endif // FALLBACKDATA_H
