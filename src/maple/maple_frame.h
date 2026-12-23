#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MAPLE_DATA_MAX_BYTES 1024u
#define MAPLE_FRAME_MAX_BYTES (MAPLE_DATA_MAX_BYTES + 1u)

// a whole frame: four header bytes, NumWords payload words and the checksum byte
#define MAPLE_FRAME_BYTES(numWords) (4u + (size_t)(numWords) * 4u + 1u)

bool mapleFrameExpectedLength(const uint8_t header[4], size_t capacity, size_t *length);
bool mapleFrameChecksumValid(const uint8_t *frame, size_t length);
uint32_t mapleFrameReadLe32(const uint8_t *bytes);
void mapleFrameWriteLe32(uint8_t bytes[4], uint32_t value);
void mapleFrameApplyPort(uint8_t header[4], uint8_t requestOrigin);

// the frame already has wire byte order. The last byte is its XOR checksum
bool mapleFrameSetChecksum(uint8_t *frame, size_t length);
