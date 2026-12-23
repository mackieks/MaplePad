#pragma once

#include <stdint.h>

typedef struct tImage_s {
  // packed rows, MSB first, zero bits are foreground pixels
  const uint8_t *data;
  uint16_t width;
  uint16_t height;
  uint8_t dataSize;
} tImage;

typedef struct tChar_s {
  long int code;
  const tImage *image;
} tChar;

typedef struct tFont_s {
  int length;
  const tChar *chars;
} tFont;

extern tFont Font;
extern const tFont arial_11px;
extern const tFont hex_5px;

// RAM-resident page digits for mono rendering while Maple is running
extern const tFont sadana;

// compact vertical chevrons appended to Arial, using character codes 0x1e and 0x1f
enum {
  ARIAL_CHEVRON_UP = 82,
  ARIAL_CHEVRON_DOWN = 83
};
