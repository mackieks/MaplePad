#pragma once

// set to 1 to preview the mono renderer on SSD1331, without changing saved settings
#ifndef DEBUG_MONO_OLED
#define DEBUG_MONO_OLED 0
#endif
#define DISPLAY_COLOR (flashData.sys.oledType && !DEBUG_MONO_OLED)

#include <stdbool.h>
#include <stdint.h>
#include "settings.h"

void displayHsvToRgb(uint16_t h, uint8_t s, uint8_t v, uint8_t *r, uint8_t *g, uint8_t *b);

// drawing uses signed framebuffer coordinates, clipped to the active display
void displaySetPixel(int x, int y, uint16_t color);
uint16_t displayGetPixel(int x, int y);

void displayDrawHline(int x0, int y0, int w, uint16_t color);

void displayDrawLine(int x0, int y0, int x1, int y1, uint16_t color);

void displayFillRect(int x0, int x1, int y0, int y1, uint16_t color);

void displayDrawRect(int x0, int x1, int y0, int y1, uint16_t color);

// filled 4x7 arrow; x,y mark the center of its flat edge
// direction is +1 toward increasing framebuffer X, or -1 toward decreasing X
void displayDrawArrow(int x, int y, int direction, uint16_t color);

// RGB565 interpolation with solid ends and a central blend; position is 0..span
uint16_t displayGradientColor(uint16_t first, uint16_t last, int position, int span);

void displayFillCircle(int x0, int y0, int r, uint16_t color);
void displayDrawCircle(int x0, int y0, int r, uint16_t color);

// x,y are the minimum-x, minimum-y corner of the 5x5 cursor or 18x7 toggle
void displayDrawCursor(int x, int y, uint16_t color);

void displayDrawToggle(int x, int y, uint16_t color, bool on);

// text uses the existing font orientation: x is the right edge, y the bottom
// glyphs occupy x-width+1..x and y..y+height-1; strings advance toward lower x
void displayPutLetter(int x, int y, int index, uint16_t color);

// two 5px hex digits, using the same right-edge/bottom anchor as text
void displayPutHexByte(int x, int y, uint8_t value, uint16_t color);

// three 5px hex digits for the low 12 bits, with the same text anchor
void displayPutHex12(int x, int y, uint16_t value, uint16_t color);

void displayPutString(char *text, int x, int y, uint16_t color);

// inclusive visible-pixel X bounds for text anchored at x=0; blank text returns 0,0
void displayMeasureString(const char *text, int *minX, int *maxX);

// preserve pixels behind blank glyph padding
void displayPutStringOverlay(char *text, int x, int y, uint16_t color);

void displayFlush(void);
void displayWaitIdle(void);

void displayClear(void);
