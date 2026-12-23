#pragma once

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

#include "maple_frame.h"

typedef enum MapleTransportResult {
  MAPLE_TRANSPORT_OK = 0,
  MAPLE_TRANSPORT_BAD_ARGUMENT,
  MAPLE_TRANSPORT_BAD_START,
  MAPLE_TRANSPORT_BAD_LENGTH,
  MAPLE_TRANSPORT_BAD_CHECKSUM,
  MAPLE_TRANSPORT_TIMEOUT,
  MAPLE_TRANSPORT_RX_OVERFLOW,
  MAPLE_TRANSPORT_TX_BUSY,
  MAPLE_TRANSPORT_PAUSED
} MapleTransportResult;

// claims both PIO state machines and a DMA channel, loads the programs and sets up the
// two Maple pins starting at firstPin. Call once on core 0 before launching core 1
void mapleTransportInit(unsigned int firstPin);

// core 1: blocks until a whole frame arrives (OK), the bus has been idle while
// *pauseRequested is set (PAUSED), pauseAfterUs passes with no frame, or the frame is bad
MapleTransportResult mapleTransportReceive(uint8_t *frame, size_t capacity, size_t *length,
                                           const bool *pauseRequested, uint32_t pauseAfterUs);

// core 1: sends a finished frame and returns once the last bit is on the wire and RX is
// listening again. The frame buffer must stay unchanged until then
MapleTransportResult mapleTransportTransmit(const uint8_t *frame, size_t length);

// core 1: drop any partial frame and listen for a new one
void mapleTransportResetRx(void);

// core 1, between frames: stop both state machines and release the bus pins
void mapleTransportPause(void);
