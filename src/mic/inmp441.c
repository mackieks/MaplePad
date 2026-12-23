#include "inmp441.h"
#include "settings.h"

void inmp441ConvertSamples(const uint32_t *words, uint16_t *samples, unsigned int count)
{
  const int32_t gain = flashData.sys.micGain;

  for (unsigned int i = 0u; i < count; ++i) {
    // PIO receives signed 24-bit audio followed by eight padding bits
    int32_t sample = (int32_t)(words[i] >> 8u);

    if (sample & 0x00800000) {
      sample -= 0x01000000;
    }

    int32_t linear = sample * gain / 1024;

    if (linear > 8191) {
      linear = 8191;
    } else if (linear < -8191) {
      // avoid INT16_MIN: 240p TS 2.03's abs(-32768) peak calculation
      // otherwise silences the recording during playback amplification
      linear = -8191;
    }

    samples[i] = (uint16_t)(linear * 4);
  }
}
