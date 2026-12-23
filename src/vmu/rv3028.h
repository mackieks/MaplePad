#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "board.h"

#define RV3028_I2C BOARD_I2C
#define RV3028_ADDRESS 0x52u
#define RV3028_SPEED 2500000u

typedef struct RtcDateTime {
  uint16_t year;
  uint8_t month;
  uint8_t day;
  uint8_t hour;
  uint8_t minute;
  uint8_t second;
  uint8_t weekday;
} RtcDateTime;

// core 0 only; initialization configures backup power without resetting time
// main must initialize the shared I2C bus/pins and allow 200 ms cold-start settling
bool rv3028Init(void);
bool rv3028Read(RtcDateTime *date);
bool rv3028Write(const RtcDateTime *date);
