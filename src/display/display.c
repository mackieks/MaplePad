/* display.c
 *  drawing functions for all OLEDs
 */

#include "display.h"
#include "ssd1331.h"
#include "ssd1306.h"
#include "font.h"
#include <stdlib.h>
#include <string.h>

#define HSV_HUE_SEXTANT 256
#define HSV_HUE_STEPS (6 * HSV_HUE_SEXTANT)

#define HSV_HUE_MIN 0
#define HSV_HUE_MAX (HSV_HUE_STEPS - 1)

#define HSV_SWAPPTR(a, b) \
  do {                    \
    uint8_t *tmp = (a);   \
    (a) = (b);            \
    (b) = tmp;            \
  } while (0)
#define HSV_POINTER_SWAP(sextant, r, g, b) \
  do {                                     \
    if ((sextant) & 2) {                   \
      HSV_SWAPPTR((r), (b));               \
    }                                      \
    if ((sextant) & 4) {                   \
      HSV_SWAPPTR((g), (b));               \
    }                                      \
    if (!((sextant) & 6)) {                \
      if (!((sextant) & 1)) {              \
        HSV_SWAPPTR((r), (g));             \
      }                                    \
    } else {                               \
      if ((sextant) & 1) {                 \
        HSV_SWAPPTR((r), (g));             \
      }                                    \
    }                                      \
  } while (0)

#define HSV_SEXTANT_TEST(sextant) \
  do {                            \
    if ((sextant) > 5) {          \
      (sextant) = 5;              \
    }                             \
  } while (0)

void displayHsvToRgb(uint16_t h, uint8_t s, uint8_t v, uint8_t *r, uint8_t *g, uint8_t *b)
{
  uint8_t sextant = h >> 8;

  HSV_SEXTANT_TEST(sextant);

  HSV_POINTER_SWAP(sextant, r, g, b); // swap pointers depending which sextant we are in

  *g = v; // top level

  // perform actual calculations

  /*
   * bottom level: v * (1.0 - s)
   * --> (v * (255 - s) + error_corr + 1) / 256
   */
  uint16_t ww;        // intermediate result
  ww = v * (255 - s); // we don't use ~s to prevent size-promotion side effects
  ww += 1;            // error correction
  ww += ww >> 8;      // error correction
  *b = ww >> 8;

  uint8_t hFraction = h & 0xff; // 0...255
  uint32_t d;                   // intermediate result

  if (!(sextant & 1)) {
    // fade this channel up across the sextant
    d = v * (uint32_t)((255 << 8) - (uint16_t)(s * (256 - hFraction)));
    d += d >> 8; // error correction
    d += v;      // error correction
    *r = d >> 16;
  } else {
    // fade this channel down across the sextant
    d = v * (uint32_t)((255 << 8) - (uint16_t)(s * hFraction));
    d += d >> 8; // error correction
    d += v;      // error correction
    *r = d >> 16;
  }
}

uint16_t displayGetPixel(int x, int y)
{
  const int width = DISPLAY_COLOR ? OLED_W : SSD1306_LCDWIDTH;

  if (x < 0 || x >= width || y < 0 || y >= OLED_H) {
    return 0;
  }

  if (DISPLAY_COLOR) {
    return ssd1331GetPixel(x, y);
  }

  return ssd1306GetPixel(x, y) ? 0xffff : 0;
}

void displaySetPixel(int x, int y, uint16_t color)
{
  const int width = DISPLAY_COLOR ? OLED_W : SSD1306_LCDWIDTH;
  const int height = DISPLAY_COLOR ? OLED_H : SSD1306_LCDHEIGHT;

  if (x < 0 || x >= width || y < 0 || y >= height) {
    return;
  }

  if (DISPLAY_COLOR) { // 1
    ssd1331SetPixel(x, y, color);
  } else { // 0
    ssd1306SetPixel(x, y, color ? 1 : 0);
  }
}

void displayDrawHline(int x0, int y0, int w, uint16_t color)
{
  displayDrawLine(x0, y0, x0 + w, y0, color);
}

void displayDrawLine(int x0, int y0, int x1, int y1, uint16_t color)
{
  int dx;
  int sx;
  int dy;
  int sy;
  int err;
  int e2;

  dx = abs(x1 - x0);
  sx = x0 < x1 ? 1 : -1;
  dy = abs(y1 - y0);
  sy = y0 < y1 ? 1 : -1;
  err = (dx > dy ? dx : -dy) / 2;

  while (1) {
    displaySetPixel(x0, y0, color);

    if (x0 == x1 && y0 == y1) {
      break;
    };

    e2 = err + err;

    if (e2 > -dx) {
      err -= dy;
      x0 += sx;
    }

    if (e2 < dy) {
      err += dx;
      y0 += sy;
    }
  }
}

void displayFillRect(int x0, int x1, int y0, int y1, uint16_t color)
{
  for (int i = y0; i <= y1; i++) {
    displayDrawLine(x0, i, x1, i, color);
  }
}

void displayDrawRect(int x0, int x1, int y0, int y1, uint16_t color)
{
  for (int x = x0; x <= x1; x++) {
    displaySetPixel(x, y0, color);
    displaySetPixel(x, y1, color);
  }

  for (int y = y0 + 1; y < y1; y++) {
    displaySetPixel(x0, y, color);
    displaySetPixel(x1, y, color);
  }
}

void displayDrawArrow(int x, int y, int direction, uint16_t color)
{
  for (int row = -3; row <= 3; row++) {
    for (int column = 0; column <= 3 - abs(row); column++) {
      displaySetPixel(x + direction * column, y + row, color);
    }
  }
}

uint16_t displayGradientColor(uint16_t first, uint16_t last, int position, int span)
{
  if (position <= 0 || span <= 0) {
    return first;
  }

  if (position >= span) {
    return last;
  }

  // blend only across the middle third, keeping solid color at either side
  // percentages of the span; use 0 and 100 for a full-width transition
  const int transitionStart = 33;
  const int transitionEnd = 67;
  const int blendSpan = span * (transitionEnd - transitionStart);
  const int lastWeight = position * 100 - span * transitionStart;

  if (lastWeight <= 0) {
    return first;
  }

  if (lastWeight >= blendSpan) {
    return last;
  }

  const int firstWeight = blendSpan - lastWeight;

  // interpolate RGB565 channels directly, rounding to the nearest channel value
  const int red = (((first >> 11) & 31) * firstWeight + ((last >> 11) & 31) * lastWeight + blendSpan / 2) / blendSpan;
  const int green = (((first >> 5) & 63) * firstWeight + ((last >> 5) & 63) * lastWeight + blendSpan / 2) / blendSpan;
  const int blue = ((first & 31) * firstWeight + (last & 31) * lastWeight + blendSpan / 2) / blendSpan;
  return (red << 11) | (green << 5) | blue;
}

void displayFillCircle(int x0, int y0, int r, uint16_t color)
{
  int f = 1 - r;
  int ddFx = 1;
  int ddFy = -2 * r;
  int x = 0;
  int y = r;

  displayFillRect(x0, x0, y0 - r, y0 + r, color);
  displayFillRect(x0 - r, x0 + r, y0, y0, color);

  while (x < y) {
    if (f >= 0) {
      y--;
      ddFy += 2;
      f += ddFy;
    }

    x++;
    ddFx += 2;
    f += ddFx;

    displayFillRect(x0 - x, x0 + x, y0 + y, y0 + y, color);
    displayFillRect(x0 - x, x0 + x, y0 - y, y0 - y, color);
    displayFillRect(x0 - y, x0 + y, y0 + x, y0 + x, color);
    displayFillRect(x0 - y, x0 + y, y0 - x, y0 - x, color);
  }
}

void displayDrawCircle(int x0, int y0, int r, uint16_t color)
{
  int x = 0, y = r;
  int error = 1 - r;

  while (x <= y) {
    displaySetPixel(x0 + x, y0 + y, color);
    displaySetPixel(x0 - x, y0 + y, color);
    displaySetPixel(x0 + x, y0 - y, color);
    displaySetPixel(x0 - x, y0 - y, color);
    displaySetPixel(x0 + y, y0 + x, color);
    displaySetPixel(x0 - y, y0 + x, color);
    displaySetPixel(x0 + y, y0 - x, color);
    displaySetPixel(x0 - y, y0 - x, color);

    if (error >= 0) {
      y--;
      error -= 2 * y;
    }

    x++;
    error += 2 * x + 1;
  }
}

void displayDrawCursor(int x, int y, uint16_t color)
{
  for (int column = 0; column < 5; column++) {
    for (int row = 0; row < 5; row++) {
      const bool filled = column >= 2 ||
                          (column == 1 && row >= 1 && row <= 3) || (column == 0 && row == 2);
      displaySetPixel(x + column, y + row, filled ? color : 0x0000);
    }
  }
}

void displayDrawToggle(int x, int y, uint16_t color, bool on)
{
  // erase only this icon's bounding box
  displayFillRect(x, x + 17, y, y + 6, 0x0000);

  if (on) {
    for (int i = 17; i >= 0; i--) {
      for (int j = 6; j >= 0; j--) {
        if (!((i >= 1 && i <= 5) && (j >= 1 && j <= 5))) {
          displaySetPixel(x + i, y + j, color);
        }
      }
    }

    displaySetPixel(x + 17, y + 6, 0x0000);
    displaySetPixel(x + 17, y + 5, 0x0000);
    displaySetPixel(x + 17, y + 1, 0x0000);
    displaySetPixel(x + 17, y, 0x0000);
    displaySetPixel(x + 16, y + 6, 0x0000);
    displaySetPixel(x + 16, y, 0x0000);

    displaySetPixel(x, y + 6, 0x0000);
    displaySetPixel(x, y + 5, 0x0000);
    displaySetPixel(x, y + 1, 0x0000);
    displaySetPixel(x, y, 0x0000);
    displaySetPixel(x + 1, y + 6, 0x0000);
    displaySetPixel(x + 1, y, 0x0000);

    displaySetPixel(x + 1, y + 5, color);
    displaySetPixel(x + 5, y + 5, color);
    displaySetPixel(x + 5, y + 1, color);
    displaySetPixel(x + 1, y + 1, color);
  } else {
    for (int i = 15; i >= 2; i--) {
      displaySetPixel(x + i, y + 6, color);
      displaySetPixel(x + i, y, color);
    }

    for (int j = 4; j >= 2; j--) {
      displaySetPixel(x, y + j, color);
      displaySetPixel(x + 11, y + j, color);
      displaySetPixel(x + 17, y + j, color);
    }

    displaySetPixel(x + 1, y + 5, color);
    displaySetPixel(x + 1, y + 1, color);
    displaySetPixel(x + 12, y + 5, color);
    displaySetPixel(x + 12, y + 1, color);
    displaySetPixel(x + 16, y + 5, color);
    displaySetPixel(x + 16, y + 1, color);
  }
}

// x,y anchor the glyph's maximum-x, minimum-y corner in framebuffer coordinates
static void drawGlyph(int x, int y, const tImage *image, uint16_t color, bool opaque)
{
  const int bytesPerRow = (image->width + 7) / 8;
  const int left = x - image->width + 1;

  const int top = y + image->height - 1;

  for (int row = 0; row < image->height; row++) {
    const int pixelY = top - row;

    for (int column = 0; column < image->width; column++) {
      const int pixelX = left + column;
      const uint8_t bits = image->data[row * bytesPerRow + column / 8];
      const uint8_t mask = 0x80u >> (column % 8);

      if (opaque || !(bits & mask)) {
        displaySetPixel(pixelX, pixelY, (bits & mask) ? 0x0000 : color);
      }
    }
  }
}

void displayPutHexByte(int x, int y, uint8_t value, uint16_t color)
{
  drawGlyph(x, y, hex_5px.chars[value >> 4].image, color, true);
  drawGlyph(x - 5, y, hex_5px.chars[value & 0x0f].image, color, true);
}

void displayPutHex12(int x, int y, uint16_t value, uint16_t color)
{
  drawGlyph(x, y, hex_5px.chars[(value >> 8) & 0x0f].image, color, true);
  drawGlyph(x - 5, y, hex_5px.chars[(value >> 4) & 0x0f].image, color, true);
  drawGlyph(x - 10, y, hex_5px.chars[value & 0x0f].image, color, true);
}

void displayPutLetter(int x, int y, int index, uint16_t color)
{
  if (index < 0 || index >= Font.length) {
    return;
  }

  drawGlyph(x, y, Font.chars[index].image, color, true);
}

void displayPutString(char *text, int x, int y, uint16_t color)
{
  for (int i = 0; text[i] != '\0'; i++) {
    int index;

    for (index = 0; index < Font.length; index++) {
      if (Font.chars[index].code == (unsigned char)text[i]) {
        break;
      }
    }

    if (index == Font.length) {
      x -= Font.chars[0].image->width;
      continue;
    }

    const tImage *image = Font.chars[index].image;

    // the wider Arial t needs one pixel less advance when its arms meet another t
    if (Font.chars == arial_11px.chars && i > 0 && text[i] == 't' && text[i - 1] == 't') {
      x++;
    }

    drawGlyph(x, y, image, color, true);
    x -= image->width;
  }
}

void displayMeasureString(const char *text, int *minX, int *maxX)
{
  int x = 0;
  bool found = false;
  *minX = *maxX = 0;

  for (int i = 0; text[i] != '\0'; i++) {
    int index;

    for (index = 0; index < Font.length; index++) {
      if (Font.chars[index].code == (unsigned char)text[i]) {
        break;
      }
    }

    if (index == Font.length) {
      x -= Font.chars[0].image->width;
      continue;
    }

    const tImage *image = Font.chars[index].image;

    if (Font.chars == arial_11px.chars && i > 0 && text[i] == 't' && text[i - 1] == 't') {
      x++;
    }

    const int bytesPerRow = (image->width + 7) / 8;
    const int left = x - image->width + 1;

    // exclude blank glyph padding so centering and spacing follow the actual ink
    for (int row = 0; row < image->height; row++) {
      for (int column = 0; column < image->width; column++) {
        const uint8_t bits = image->data[row * bytesPerRow + column / 8];

        if (bits & (0x80u >> (column % 8))) {
          continue;
        }

        const int pixelX = left + column;

        if (!found || pixelX < *minX) {
          *minX = pixelX;
        }

        if (!found || pixelX > *maxX) {
          *maxX = pixelX;
        }

        found = true;
      }
    }

    x -= image->width;
  }
}

// draw just the ink when text overlaps another glyph's blank padding
void displayPutStringOverlay(char *text, int x, int y, uint16_t color)
{
  for (int i = 0; text[i] != '\0'; i++) {
    int index;

    for (index = 0; index < Font.length; index++) {
      if (Font.chars[index].code == (unsigned char)text[i]) {
        break;
      }
    }

    if (index == Font.length) {
      x -= Font.chars[0].image->width;
      continue;
    }

    const tImage *image = Font.chars[index].image;

    if (Font.chars == arial_11px.chars && i > 0 && text[i] == 't' && text[i - 1] == 't') {
      x++;
    }

    drawGlyph(x, y, image, color, false);
    x -= image->width;
  }
}

void displayFlush(void)
{
  if (flashData.sys.oledType) { // 1
    ssd1331Flush();
  } else { // 0
    ssd1306Flush();
  }
}

void displayWaitIdle(void)
{
  if (flashData.sys.oledType) {
    ssd1331WaitForSpiIdle();
  }
}

void displayClear(void)
{
  if (DISPLAY_COLOR) {
    ssd1331Clear();
  } else { // 0
    ssd1306Clear();
  }
}
