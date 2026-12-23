#include "maple_frame.h"

bool mapleFrameExpectedLength(const uint8_t header[4], size_t capacity, size_t *length)
{
  if (header == NULL || length == NULL) {
    return false;
  }

  const size_t expected = MAPLE_FRAME_BYTES(header[0]);

  if (expected > MAPLE_FRAME_MAX_BYTES || expected > capacity) {
    return false;
  }

  *length = expected;
  return true;
}

bool mapleFrameChecksumValid(const uint8_t *frame, size_t length)
{
  if (frame == NULL || length < 5u) {
    return false;
  }

  uint8_t checksum = 0;

  for (size_t i = 0; i + 1u < length; ++i) {
    checksum ^= frame[i];
  }

  return checksum == frame[length - 1u];
}

uint32_t mapleFrameReadLe32(const uint8_t *bytes)
{
  return (uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8) | ((uint32_t)bytes[2] << 16) |
         ((uint32_t)bytes[3] << 24);
}

void mapleFrameWriteLe32(uint8_t bytes[4], uint32_t value)
{
  bytes[0] = (uint8_t)value;
  bytes[1] = (uint8_t)(value >> 8);
  bytes[2] = (uint8_t)(value >> 16);
  bytes[3] = (uint8_t)(value >> 24);
}

void mapleFrameApplyPort(uint8_t header[4], uint8_t requestOrigin)
{
  const uint8_t port = requestOrigin & 0xc0u;
  header[1] = (header[1] & 0x3fu) | port;
  header[2] = (header[2] & 0x3fu) | port;
}

bool mapleFrameSetChecksum(uint8_t *frame, size_t length)
{
  if (frame == NULL || length < 5u || length > MAPLE_FRAME_MAX_BYTES || ((length - 1u) & 3u) != 0u) {
    return false;
  }

  uint8_t checksum = 0;

  for (size_t offset = 0; offset + 1u < length; ++offset) {
    checksum ^= frame[offset];
  }

  frame[length - 1u] = checksum;
  return true;
}
