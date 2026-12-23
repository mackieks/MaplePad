#include "vmu_lcd.h"
#include "pico/stdlib.h"
#include "display/display.h"
#include "display/font.h"
#include "hardware/sync.h"
#include "maple/maple_frame.h"
#include "maple/reply.h"
#include "settings.h"
#include <string.h>

#define LCD_WIDTH 48u
#define LCD_HEIGHT 32u
#define LCD_NUM_COLS 6u
#define LCD_FRAMEBUFFER_SIZE 192u

static FLCDInfoPacket LCDInfoPacket;
static uint8_t lcdFramebuffer[LCD_FRAMEBUFFER_SIZE];
// core 1 counts each LCD frame after copying it; core 0 redraws when the count changes
static uint32_t lcdUpdateCount;
static bool redrawRequested;
static bool endSplash = true;

#define VMU_NUMBER_DURATION_US 2000000u
static uint8_t numberPage;
static bool numberVisible;
static uint64_t numberUntil;

// "ANALOG AXES" / "UNCALIBRATED" from uncal_warning.png, two 96x10 strips
// screen-order bits stay in RAM, so the warning never reads the flash-only font
static const uint8_t calibrationWarning[2][10][12] = {
    {{0},
     {0x00, 0x02, 0x10, 0x84, 0x20, 0x38, 0x38, 0x02, 0x10, 0xbe, 0x78, 0x00},
     {0x00, 0x05, 0x18, 0x8a, 0x20, 0x44, 0x44, 0x05, 0x09, 0x20, 0x84, 0x00},
     {0x00, 0x05, 0x14, 0x8a, 0x20, 0x82, 0x82, 0x05, 0x09, 0x20, 0x80, 0x00},
     {0x00, 0x05, 0x14, 0x8a, 0x20, 0x82, 0x80, 0x05, 0x06, 0x3e, 0x60, 0x00},
     {0x00, 0x08, 0x92, 0x91, 0x20, 0x82, 0x8e, 0x08, 0x86, 0x20, 0x18, 0x00},
     {0x00, 0x0f, 0x92, 0x9f, 0x20, 0x82, 0x82, 0x0f, 0x89, 0x20, 0x04, 0x00},
     {0x00, 0x10, 0x51, 0xa0, 0xa0, 0x44, 0x44, 0x10, 0x49, 0x20, 0x84, 0x00},
     {0x00, 0x10, 0x50, 0xa0, 0xbe, 0x38, 0x38, 0x10, 0x50, 0xbe, 0x78, 0x00},
     {0}},
    {{0},
     {0x00, 0x21, 0x42, 0x38, 0x21, 0x05, 0xf3, 0xe0, 0x87, 0xdf, 0x78, 0x00},
     {0x00, 0x21, 0x62, 0x44, 0x51, 0x05, 0x0a, 0x11, 0x41, 0x10, 0x44, 0x00},
     {0x00, 0x21, 0x52, 0x80, 0x51, 0x05, 0x0a, 0x11, 0x41, 0x10, 0x42, 0x00},
     {0x00, 0x21, 0x52, 0x80, 0x51, 0x05, 0xfb, 0xe1, 0x41, 0x1f, 0x42, 0x00},
     {0x00, 0x21, 0x4a, 0x80, 0x89, 0x05, 0x0a, 0x42, 0x21, 0x10, 0x42, 0x00},
     {0x00, 0x21, 0x4a, 0x80, 0xf9, 0x05, 0x0a, 0x23, 0xe1, 0x10, 0x42, 0x00},
     {0x00, 0x21, 0x46, 0x45, 0x05, 0x05, 0x0a, 0x24, 0x11, 0x10, 0x44, 0x00},
     {0x00, 0x1e, 0x42, 0x39, 0x05, 0xf5, 0xf2, 0x14, 0x11, 0x1f, 0x78, 0x00},
     {0}}};

// save only the covered strips, so a quiet splash or LCD frame can be restored
static uint16_t warningBackground[2][10][96];
static uint64_t warningUntil;

_Static_assert(sizeof(PacketLCDInfo) == 8u, "FT2 media reply must contain two data words");

// animation speeds in milliseconds; rainbow matches the menu's 10ms hue steps
static const uint32_t gradientCycleMs = 4000;
static const uint32_t plasmaCycleMs = 6000;
static const uint32_t rainbowHueMs = 10;

// a small RAM sine table avoids thousands of trig calls per OLED frame
// signed amplitude is -256..256; the sum of three waves is -768..768
static const int16_t paletteSine[256];

static void drawCalibrationWarning(void);
static void drawMonoPageNumber(void);

bool vmuLcdExecuteRequest(const MapleRequest *request, MapleReply *reply)
{
  if (request->header.Command == CMD_GET_MEDIA_INFO) {
    reply->frame = (uint8_t *)&LCDInfoPacket;
    reply->length = sizeof(LCDInfoPacket);
    return true;
  }

  if (request->header.Command != CMD_BLOCK_WRITE || request->dataLength < 8u) {
    return false;
  }

  const uint32_t address = mapleFrameReadLe32(request->data + 4u);

  if (address != 0u && address != 0x10u) {
    return false;
  }

  if (request->dataLength != 8u + LCD_FRAMEBUFFER_SIZE) {
    return false;
  }

  // block zero updates the live image; retain the existing ACK-only 0x10 behavior
  if (address == 0u) {
    memcpy(lcdFramebuffer, request->data + 8u, LCD_FRAMEBUFFER_SIZE);
    __atomic_store_n(&lcdUpdateCount, __atomic_load_n(&lcdUpdateCount, __ATOMIC_RELAXED) + 1u, __ATOMIC_RELEASE);
  }

  mapleReplyAck(reply, 0u);
  return true;
}

void vmuLcdInitReplies(void)
{
  // the Maple loop assigns the selected slot address before transmission
  LCDInfoPacket.Header.Command = CMD_RESPOND_DATA_TRANSFER;
  LCDInfoPacket.Header.Destination = ADDRESS_DREAMCAST;
  LCDInfoPacket.Header.Origin = 0u;
  LCDInfoPacket.Header.NumWords = sizeof(LCDInfoPacket.Info) / 4u;
  LCDInfoPacket.Info.Func = FUNC_LCD;
  LCDInfoPacket.Info.Unknown = 0x02u;     // captured retail VMU value
  LCDInfoPacket.Info.DisplayMode = 0x10u; // two shades, no contrast adjustment
  LCDInfoPacket.Info.HeightMinus1 = LCD_HEIGHT - 1u;
  LCDInfoPacket.Info.WidthMinus1 = LCD_WIDTH - 1u;
}

void vmuLcdRenderPending(void)
{
  static uint32_t renderedUpdateCount = 0;
  static uint8_t renderedPage = 0;
  static uint64_t nextFrame = 0;
  const uint32_t updateCount = __atomic_load_n(&lcdUpdateCount, __ATOMIC_ACQUIRE);

  if (updateCount == 0u) { // no live LCD data yet; preserve the splash screen
    return;
  }

  const uint8_t page = flashData.vmu.currentPage;

  if (page < 1u || page > 8u) {
    return;
  }

  const VmuPalette *palette = &flashData.vmu.vmu[page - 1u];
  const bool animated = DISPLAY_COLOR && palette->palette == PALETTE_ANIMATED;
  const uint64_t now = to_us_since_boot(get_absolute_time());

  if (updateCount == renderedUpdateCount && page == renderedPage && !redrawRequested && (!animated || now < nextFrame)) {
    return;
  }

  // deadlines are fixed start-to-start, not drawing-time plus delay; skip missed ticks
  // new Maple data bypasses the animation deadline and is displayed immediately
  nextFrame = now - now % VMU_ANIMATION_FRAME_US + VMU_ANIMATION_FRAME_US;
  redrawRequested = false;
  renderedUpdateCount = updateCount;
  renderedPage = page;
  const uint32_t timeMs = now / 1000;
  displayWaitIdle();
  uint16_t foreground = DISPLAY_COLOR ? palette->color.word : 0xffff;
  const bool spatial = DISPLAY_COLOR && (palette->palette == PALETTE_GRADIENT ||
                                         (animated && palette->animType != ANIM_RAINBOW));

  if (animated && !spatial) {
    foreground = vmuPaletteColor(palette, 0, 0, 1, 1, timeMs);
  }

  if (!DISPLAY_COLOR && endSplash) {
    displayClear();

    if (numberVisible) {
      drawMonoPageNumber();
    }

    endSplash = false;
  }

  if (DISPLAY_COLOR && (palette->palette == PALETTE_LCD || palette->palette == PALETTE_LCD_INVERT)) {
    const bool invert = palette->palette == PALETTE_LCD_INVERT;

    for (int y = 0; y < 64; y++) {
      for (int x = 0; x < 96; x++) {
        displaySetPixel(x, y, 0x544e);
      }
    }

    // one source-pixel shadow becomes a 2x2 block shifted two OLED pixels right and down
    // native axes are reversed; skip row/column zero to clip the bottom/right edges
    for (int pass = 0; pass < 2; pass++) {
      const int offset = pass == 0 ? 2 : 0;
      const int firstColumn = pass == 0 ? 1 : 0;
      const int firstRow = pass == 0 ? 1 : 0;
      const uint16_t ink = pass == 0 ? 0x43ad : 0x1a49;

      for (int row = firstRow; row < LCD_HEIGHT; row++) {
        for (int column = firstColumn; column < LCD_WIDTH; column++) {
          const int fb = row * LCD_NUM_COLS + column / 8;
          const bool on = lcdFramebuffer[fb ^ 3] & (0x80u >> (column % 8));

          if (on == invert) {
            continue;
          }

          const int x = column * 2 - offset;
          const int y = row * 2 - offset;
          displaySetPixel(x, y, ink);
          displaySetPixel(x + 1, y, ink);
          displaySetPixel(x, y + 1, ink);
          displaySetPixel(x + 1, y + 1, ink);
        }
      }
    }

    drawCalibrationWarning();
    displayFlush();
    return;
  }

  // fit spatial effects to the displayed icon boundaries
  int minX = LCD_WIDTH, maxX = -1;
  int minY = LCD_HEIGHT, maxY = -1;

  if (spatial) {
    for (int row = 0; row < LCD_HEIGHT; row++) {
      for (int column = 0; column < LCD_WIDTH; column++) {
        const int fb = row * LCD_NUM_COLS + column / 8;

        if (lcdFramebuffer[fb ^ 3] & (0x80u >> (column % 8))) {
          if (column < minX) {
            minX = column;
          }

          if (column > maxX) {
            maxX = column;
          }

          if (row < minY) {
            minY = row;
          }

          if (row > maxY) {
            maxY = row;
          }
        }
      }
    }
  }

  const int width = (maxX - minX + 1) * 2;
  const int height = (maxY - minY + 1) * 2;
  const int xOffset = DISPLAY_COLOR ? 0 : 16;

  for (int row = 0; row < LCD_HEIGHT; row++) {
    for (int column = 0; column < LCD_WIDTH; column++) {
      const int fb = row * LCD_NUM_COLS + column / 8;
      const bool lit = lcdFramebuffer[fb ^ 3] & (0x80u >> (column % 8));

      // sample each OLED pixel after scaling; native framebuffer axes are reversed
      for (int dy = 0; dy < 2; dy++) {
        for (int dx = 0; dx < 2; dx++) {
          uint16_t ink = lit ? foreground : 0;

          if (lit && spatial && maxX >= minX && maxY >= minY) {
            const int x = (maxX - column) * 2 + 1 - dx;
            const int y = (maxY - row) * 2 + 1 - dy;
            ink = vmuPaletteColor(palette, x, y, width, height, timeMs);
          }

          displaySetPixel(xOffset + column * 2 + dx, row * 2 + dy, ink);
        }
      }
    }
  }

  drawCalibrationWarning();
  displayFlush();
}

void vmuLcdRequestRedraw(void)
{
  redrawRequested = true;
}

// core 0: start a fresh interval after the splash or a menu visit
void vmuLcdStartPageNumber(void)
{
  if (flashData.sys.oledType) {
    return;
  }

  numberPage = 0;
  vmuLcdUpdatePageNumber();
}

void vmuLcdUpdatePageNumber(void)
{
  if (flashData.sys.oledType) {
    return; // even the SSD1331 mono-debug path must not draw these glyphs
  }

  const uint8_t page = flashData.vmu.currentPage;
  const uint64_t now = to_us_since_boot(get_absolute_time());
  const bool pageChanged = page != numberPage;

  if (pageChanged) {
    numberUntil = now + VMU_NUMBER_DURATION_US;
  }

  const bool validPage = page >= 1u && page <= 8u;
  const bool showNumber = validPage && (flashData.vmu.showNumber == VMU_NUMBER_ALWAYS || (flashData.vmu.showNumber == VMU_NUMBER_ON_CHANGE && now < numberUntil));

  if (!pageChanged && showNumber == numberVisible) {
    return;
  }

  numberPage = page;
  numberVisible = showNumber;
  drawMonoPageNumber();
  displayFlush();
}

static void drawMonoPageNumber(void)
{
  if (flashData.sys.oledType) {
    return;
  }

  // erase only the 11x16 digit footprint; the splash uses the rest of the margin
  // native framebuffer axes are reversed, so this is the bottom-right corner
  displayFillRect(2, 12, 2, 17, 0);

  if (!numberVisible) {
    return;
  }

  const tImage *glyph = sadana.chars[numberPage - 1u].image;
  const int bytesPerRow = (glyph->width + 7) / 8;
  const int left = 112 + (16 - glyph->width + 1) / 2; // odd gaps bias right
  const int top = 64 - 2 - glyph->height;             // two blank rows below

  for (int row = 0; row < glyph->height; row++) {
    for (int column = 0; column < glyph->width; column++) {
      const uint8_t bits = glyph->data[row * bytesPerRow + column / 8];
      const bool lit = !(bits & (0x80u >> (column % 8)));
      displaySetPixel(127 - left - column, 63 - top - row, lit ? 0xffff : 0);
    }
  }
}

void vmuLcdStartCalibrationWarning(bool enabled)
{
  warningUntil = 0;

  if (!enabled) {
    return; // menu entry will replace the display, so discard the saved background
  }

  warningUntil = to_us_since_boot(get_absolute_time()) + 10000000u;
  displayWaitIdle();
  drawCalibrationWarning();
  displayFlush();
}

void vmuLcdUpdateCalibrationWarning(void)
{
  if (!warningUntil || to_us_since_boot(get_absolute_time()) < warningUntil) {
    return;
  }

  warningUntil = 0;
  displayWaitIdle();
  const int offset = DISPLAY_COLOR ? 0 : 16;

  for (int band = 0; band < 2; band++) {
    for (int row = 0; row < 10; row++) {
      for (int column = 0; column < 96; column++) {
        displaySetPixel(95 - column + offset, 63 - (band * 54 + row), warningBackground[band][row][column]);
      }
    }
  }

  displayFlush();
}

static void drawCalibrationWarning(void)
{
  if (!warningUntil) {
    return;
  }

  if (to_us_since_boot(get_absolute_time()) >= warningUntil) {
    warningUntil = 0; // a freshly rendered LCD already replaced the old warning
    return;
  }

  const int offset = DISPLAY_COLOR ? 0 : 16;
  const uint16_t color = DISPLAY_COLOR ? 0xf800 : 0xffff;

  for (int band = 0; band < 2; band++) {
    for (int row = 0; row < 10; row++) {
      for (int column = 0; column < 96; column++) {
        const int x = 95 - column + offset;
        const int y = 63 - (band * 54 + row);
        warningBackground[band][row][column] = displayGetPixel(x, y);
        const bool ink = calibrationWarning[band][row][column / 8] & (0x80u >> (column % 8));
        displaySetPixel(x, y, ink ? color : 0); // black backing replaces existing pixels on both OLEDs
      }
    }
  }
}

uint16_t vmuPaletteColor(const VmuPalette *palette, int x, int y, int width, int height, uint32_t timeMs)
{
  if (palette->palette != PALETTE_GRADIENT && palette->palette != PALETTE_ANIMATED) {
    return palette->color.word;
  }

  uint16_t hue = 0;
  uint8_t saturation = 255;
  uint8_t brightness = 255;

  if (palette->palette == PALETTE_ANIMATED && palette->animType == ANIM_RAINBOW) {
    hue = (timeMs / rainbowHueMs) % 1536;
  } else if (palette->palette == PALETTE_ANIMATED && palette->animType == ANIM_PLASMA) {
    // scale previews to the same 96x64 effect field as the live LCD
    const int px = width > 1 ? x * 95 / (width - 1) : 0;
    const int py = height > 1 ? y * 63 / (height - 1) : 0;
    const int phase = (timeMs % plasmaCycleMs) * 256 / plasmaCycleMs;
    const int waveX = paletteSine[(px * 3 + phase) & 255];
    const int waveY = paletteSine[(py * 4 - phase * 2) & 255];
    const int waveDiagonal = paletteSine[((px + py) * 2 + phase * 3) & 255];
    const int value = (waveX + waveY + waveDiagonal + 768) * 255 / 1536;

    switch (palette->plasmaType) {
    case PLASMA_GRADIENT:
      return displayGradientColor(palette->gColor1.word, palette->gColor2.word, value, 255);

    case PLASMA_COOL:
      hue = 512 + value * 3; // green through blue to purple
      break;

    case PLASMA_WARM:
      hue = value; // red through orange to yellow
      break;

    case PLASMA_MONO:
      saturation = 0;
      brightness = 16 + value * value * 239 / 65025; // dark midtones, reaching white at the peak
      break;

    default:
      hue = value * 6;
      break;
    }
  } else {
    const uint8_t direction = palette->palette == PALETTE_GRADIENT ? palette->gradDir : palette->gradAnimDir;
    int position, span;

    // equal X/Y weights make the diagonal directions true 45-degree gradients
    switch (direction) {
    case GRAD_N:
      position = height - 1 - y;
      span = height - 1;
      break;

    case GRAD_S:
      position = y;
      span = height - 1;
      break;

    case GRAD_W:
      position = width - 1 - x;
      span = width - 1;
      break;

    case GRAD_NW:
      position = width - 1 - x + height - 1 - y;
      span = width + height - 2;
      break;

    case GRAD_NE:
      position = x + height - 1 - y;
      span = width + height - 2;
      break;

    case GRAD_SW:
      position = width - 1 - x + y;
      span = width + height - 2;
      break;

    case GRAD_SE:
      position = x + y;
      span = width + height - 2;
      break;

    default:
      position = x;
      span = width - 1;
      break;
    }

    if (span <= 0) {
      return palette->gColor1.word;
    }

    if (palette->palette == PALETTE_ANIMATED) {
      // move toward the selected compass direction; reflect the ramp for a seamless loop
      const int period = span * 2;
      const int travel = (timeMs % gradientCycleMs) * period / gradientCycleMs;
      position = (position - travel + period) % period;

      if (position > span) {
        position = period - position;
      }
    }

    return displayGradientColor(palette->gColor1.word, palette->gColor2.word, position, span);
  }

  uint8_t red, green, blue;
  displayHsvToRgb(hue, saturation, brightness, &red, &green, &blue);
  return ((red & 0xf8) << 8) | ((green & 0xfc) << 3) | (blue >> 3);
}

// one turn sampled into 256 fixed-point sine values; kept in RAM for live palettes
static const int16_t paletteSine[256] = {
    0,
    6,
    13,
    19,
    25,
    31,
    38,
    44,
    50,
    56,
    62,
    68,
    74,
    80,
    86,
    92,
    98,
    104,
    109,
    115,
    121,
    126,
    132,
    137,
    142,
    147,
    152,
    157,
    162,
    167,
    172,
    177,
    181,
    185,
    190,
    194,
    198,
    202,
    206,
    209,
    213,
    216,
    220,
    223,
    226,
    229,
    231,
    234,
    237,
    239,
    241,
    243,
    245,
    247,
    248,
    250,
    251,
    252,
    253,
    254,
    255,
    255,
    256,
    256,
    256,
    256,
    256,
    255,
    255,
    254,
    253,
    252,
    251,
    250,
    248,
    247,
    245,
    243,
    241,
    239,
    237,
    234,
    231,
    229,
    226,
    223,
    220,
    216,
    213,
    209,
    206,
    202,
    198,
    194,
    190,
    185,
    181,
    177,
    172,
    167,
    162,
    157,
    152,
    147,
    142,
    137,
    132,
    126,
    121,
    115,
    109,
    104,
    98,
    92,
    86,
    80,
    74,
    68,
    62,
    56,
    50,
    44,
    38,
    31,
    25,
    19,
    13,
    6,
    0,
    -6,
    -13,
    -19,
    -25,
    -31,
    -38,
    -44,
    -50,
    -56,
    -62,
    -68,
    -74,
    -80,
    -86,
    -92,
    -98,
    -104,
    -109,
    -115,
    -121,
    -126,
    -132,
    -137,
    -142,
    -147,
    -152,
    -157,
    -162,
    -167,
    -172,
    -177,
    -181,
    -185,
    -190,
    -194,
    -198,
    -202,
    -206,
    -209,
    -213,
    -216,
    -220,
    -223,
    -226,
    -229,
    -231,
    -234,
    -237,
    -239,
    -241,
    -243,
    -245,
    -247,
    -248,
    -250,
    -251,
    -252,
    -253,
    -254,
    -255,
    -255,
    -256,
    -256,
    -256,
    -256,
    -256,
    -255,
    -255,
    -254,
    -253,
    -252,
    -251,
    -250,
    -248,
    -247,
    -245,
    -243,
    -241,
    -239,
    -237,
    -234,
    -231,
    -229,
    -226,
    -223,
    -220,
    -216,
    -213,
    -209,
    -206,
    -202,
    -198,
    -194,
    -190,
    -185,
    -181,
    -177,
    -172,
    -167,
    -162,
    -157,
    -152,
    -147,
    -142,
    -137,
    -132,
    -126,
    -121,
    -115,
    -109,
    -104,
    -98,
    -92,
    -86,
    -80,
    -74,
    -68,
    -62,
    -56,
    -50,
    -44,
    -38,
    -31,
    -25,
    -19,
    -13,
    -6,
};
