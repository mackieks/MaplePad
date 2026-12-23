#include "font.h"

// Pixel Arial 11, Regular (lcd-image-converter rev.030b30d)
// packed rows, MSB first, zero = foreground
// widths above eight pixels use two bytes per row; dataSize stays eight bits
// menu-only flash assets; settings writes disable the redraw interrupt while XIP is off

static const uint8_t image_data_arial_11px_0x20[12] __attribute__((section(".flashdata.font"))) = {
    // ███
    // ███
    // ███
    // ███
    // ███
    // ███
    // ███
    // ███
    // ███
    // ███
    // ███
    // ███
    0xe0,
    0xe0,
    0xe0,
    0xe0,
    0xe0,
    0xe0,
    0xe0,
    0xe0,
    0xe0,
    0xe0,
    0xe0,
    0xe0};
static const tImage arial_11px_0x20 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x20, 3, 12, 8};

static const uint8_t image_data_arial_11px_0x21[12] __attribute__((section(".flashdata.font"))) = {
    // ██
    // ██
    // █∙
    // █∙
    // █∙
    // █∙
    // █∙
    // █∙
    // ██
    // █∙
    // ██
    // ██
    0xc0,
    0xc0,
    0x80,
    0x80,
    0x80,
    0x80,
    0x80,
    0x80,
    0xc0,
    0x80,
    0xc0,
    0xc0};
static const tImage arial_11px_0x21 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x21, 2, 12, 8};

static const uint8_t image_data_arial_11px_0x23[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // █∙█∙██
    // █∙█∙██
    // █∙∙∙∙∙
    // ██∙█∙█
    // ██∙█∙█
    // █∙∙∙∙∙
    // ███∙█∙
    // ███∙█∙
    // ██████
    // ██████
    0xfc,
    0xfc,
    0xac,
    0xac,
    0x80,
    0xd4,
    0xd4,
    0x80,
    0xe8,
    0xe8,
    0xfc,
    0xfc};
static const tImage arial_11px_0x23 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x23, 6, 12, 8};

static const uint8_t image_data_arial_11px_0x25[24] __attribute__((section(".flashdata.font"))) = {
    // ██████████
    // ██████████
    // ███∙███∙∙█
    // ████∙█∙██∙
    // ████∙█∙██∙
    // █████∙█∙∙█
    // ██∙∙█∙████
    // █∙██∙█∙███
    // █∙██∙█∙███
    // ██∙∙███∙██
    // ██████████
    // ██████████
    0xff, 0xc0,
    0xff, 0xc0,
    0xee, 0x40,
    0xf5, 0x80,
    0xf5, 0x80,
    0xfa, 0x40,
    0xcb, 0xc0,
    0xb5, 0xc0,
    0xb5, 0xc0,
    0xce, 0xc0,
    0xff, 0xc0,
    0xff, 0xc0};
static const tImage arial_11px_0x25 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x25, 10, 12, 8};

static const uint8_t image_data_arial_11px_0x26[12] __attribute__((section(".flashdata.font"))) = {
    // ███████
    // ███████
    // ███∙∙██
    // ██∙██∙█
    // ██∙██∙█
    // ███∙∙██
    // ███∙█∙█
    // █∙∙███∙
    // ██∙███∙
    // █∙█∙∙∙█
    // ███████
    // ███████
    0xfe,
    0xfe,
    0xe6,
    0xda,
    0xda,
    0xe6,
    0xea,
    0x9c,
    0xdc,
    0xa2,
    0xfe,
    0xfe};
static const tImage arial_11px_0x26 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x26, 7, 12, 8};

static const uint8_t image_data_arial_11px_0x27[12] __attribute__((section(".flashdata.font"))) = {
    // ██
    // ██
    // █∙
    // █∙
    // █∙
    // ██
    // ██
    // ██
    // ██
    // ██
    // ██
    // ██
    0xc0,
    0xc0,
    0x80,
    0x80,
    0x80,
    0xc0,
    0xc0,
    0xc0,
    0xc0,
    0xc0,
    0xc0,
    0xc0};
static const tImage arial_11px_0x27 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x27, 2, 12, 8};

static const uint8_t image_data_arial_11px_0x28[12] __attribute__((section(".flashdata.font"))) = {
    // ████
    // ████
    // █∙██
    // ██∙█
    // ███∙
    // ███∙
    // ███∙
    // ███∙
    // ███∙
    // ███∙
    // ██∙█
    // █∙██
    0xf0,
    0xf0,
    0xb0,
    0xd0,
    0xe0,
    0xe0,
    0xe0,
    0xe0,
    0xe0,
    0xe0,
    0xd0,
    0xb0};
static const tImage arial_11px_0x28 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x28, 4, 12, 8};

static const uint8_t image_data_arial_11px_0x29[12] __attribute__((section(".flashdata.font"))) = {
    // ████
    // ████
    // ███∙
    // ██∙█
    // █∙██
    // █∙██
    // █∙██
    // █∙██
    // █∙██
    // █∙██
    // ██∙█
    // ███∙
    0xf0,
    0xf0,
    0xe0,
    0xd0,
    0xb0,
    0xb0,
    0xb0,
    0xb0,
    0xb0,
    0xb0,
    0xd0,
    0xe0};
static const tImage arial_11px_0x29 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x29, 4, 12, 8};

static const uint8_t image_data_arial_11px_0x2a[12] __attribute__((section(".flashdata.font"))) = {
    // ████
    // ████
    // ██∙█
    // █∙∙∙
    // ██∙█
    // █∙█∙
    // ████
    // ████
    // ████
    // ████
    // ████
    // ████
    0xf0,
    0xf0,
    0xd0,
    0x80,
    0xd0,
    0xa0,
    0xf0,
    0xf0,
    0xf0,
    0xf0,
    0xf0,
    0xf0};
static const tImage arial_11px_0x2a __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x2a, 4, 12, 8};

static const uint8_t image_data_arial_11px_0x2b[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // ██████
    // ██████
    // ██∙███
    // ██∙███
    // ∙∙∙∙∙█
    // ██∙███
    // ██∙███
    // ██████
    // ██████
    // ██████
    0xfc,
    0xfc,
    0xfc,
    0xfc,
    0xdc,
    0xdc,
    0x04,
    0xdc,
    0xdc,
    0xfc,
    0xfc,
    0xfc};
static const tImage arial_11px_0x2b __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x2b, 6, 12, 8};

static const uint8_t image_data_arial_11px_0x2c[12] __attribute__((section(".flashdata.font"))) = {
    // ██
    // ██
    // ██
    // ██
    // ██
    // ██
    // ██
    // ██
    // ██
    // █∙
    // █∙
    // █∙
    0xc0,
    0xc0,
    0xc0,
    0xc0,
    0xc0,
    0xc0,
    0xc0,
    0xc0,
    0xc0,
    0x80,
    0x80,
    0x80};
static const tImage arial_11px_0x2c __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x2c, 2, 12, 8};

static const uint8_t image_data_arial_11px_0x2d[12] __attribute__((section(".flashdata.font"))) = {
    // ████
    // ████
    // ████
    // ████
    // ████
    // ████
    // ████
    // █∙∙∙
    // ████
    // ████
    // ████
    // ████
    0xf0,
    0xf0,
    0xf0,
    0xf0,
    0xf0,
    0xf0,
    0xf0,
    0x80,
    0xf0,
    0xf0,
    0xf0,
    0xf0};
static const tImage arial_11px_0x2d __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x2d, 4, 12, 8};

static const uint8_t image_data_arial_11px_0x2e[12] __attribute__((section(".flashdata.font"))) = {
    // ██
    // ██
    // ██
    // ██
    // ██
    // ██
    // ██
    // ██
    // ██
    // █∙
    // ██
    // ██
    0xc0,
    0xc0,
    0xc0,
    0xc0,
    0xc0,
    0xc0,
    0xc0,
    0xc0,
    0xc0,
    0x80,
    0xc0,
    0xc0};
static const tImage arial_11px_0x2e __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x2e, 2, 12, 8};

static const uint8_t image_data_arial_11px_0x30[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // ██∙∙∙█
    // █∙███∙
    // █∙███∙
    // █∙███∙
    // █∙███∙
    // █∙███∙
    // █∙███∙
    // ██∙∙∙█
    // ██████
    // ██████
    0xfc,
    0xfc,
    0xc4,
    0xb8,
    0xb8,
    0xb8,
    0xb8,
    0xb8,
    0xb8,
    0xc4,
    0xfc,
    0xfc};
static const tImage arial_11px_0x30 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x30, 6, 12, 8};

static const uint8_t image_data_arial_11px_0x31[12] __attribute__((section(".flashdata.font"))) = {
    // █████
    // █████
    // █∙███
    // █∙∙██
    // █∙█∙█
    // █∙███
    // █∙███
    // █∙███
    // █∙███
    // █∙███
    // █████
    // █████
    0xf8,
    0xf8,
    0xb8,
    0x98,
    0xa8,
    0xb8,
    0xb8,
    0xb8,
    0xb8,
    0xb8,
    0xf8,
    0xf8};
static const tImage arial_11px_0x31 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x31, 5, 12, 8};

static const uint8_t image_data_arial_11px_0x32[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // ██∙∙∙█
    // █∙███∙
    // █∙████
    // █∙████
    // ██∙███
    // ███∙██
    // ████∙█
    // █∙∙∙∙∙
    // ██████
    // ██████
    0xfc,
    0xfc,
    0xc4,
    0xb8,
    0xbc,
    0xbc,
    0xdc,
    0xec,
    0xf4,
    0x80,
    0xfc,
    0xfc};
static const tImage arial_11px_0x32 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x32, 6, 12, 8};

static const uint8_t image_data_arial_11px_0x33[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // ██∙∙∙█
    // █∙███∙
    // █∙████
    // ██∙∙∙█
    // █∙████
    // █∙████
    // █∙███∙
    // ██∙∙∙█
    // ██████
    // ██████
    0xfc,
    0xfc,
    0xc4,
    0xb8,
    0xbc,
    0xc4,
    0xbc,
    0xbc,
    0xb8,
    0xc4,
    0xfc,
    0xfc};
static const tImage arial_11px_0x33 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x33, 6, 12, 8};

static const uint8_t image_data_arial_11px_0x34[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // ██∙███
    // ██∙∙██
    // ██∙█∙█
    // ██∙█∙█
    // ██∙██∙
    // █∙∙∙∙∙
    // ██∙███
    // ██∙███
    // ██████
    // ██████
    0xfc,
    0xfc,
    0xdc,
    0xcc,
    0xd4,
    0xd4,
    0xd8,
    0x80,
    0xdc,
    0xdc,
    0xfc,
    0xfc};
static const tImage arial_11px_0x34 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x34, 6, 12, 8};

static const uint8_t image_data_arial_11px_0x35[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // █∙∙∙∙█
    // ████∙█
    // █████∙
    // ██∙∙∙∙
    // █∙████
    // █∙████
    // █∙███∙
    // ██∙∙∙█
    // ██████
    // ██████
    0xfc,
    0xfc,
    0x84,
    0xf4,
    0xf8,
    0xc0,
    0xbc,
    0xbc,
    0xb8,
    0xc4,
    0xfc,
    0xfc};
static const tImage arial_11px_0x35 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x35, 6, 12, 8};

static const uint8_t image_data_arial_11px_0x36[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // ██∙∙∙█
    // █∙███∙
    // █████∙
    // ██∙∙∙∙
    // █∙███∙
    // █∙███∙
    // █∙███∙
    // ██∙∙∙█
    // ██████
    // ██████
    0xfc,
    0xfc,
    0xc4,
    0xb8,
    0xf8,
    0xc0,
    0xb8,
    0xb8,
    0xb8,
    0xc4,
    0xfc,
    0xfc};
static const tImage arial_11px_0x36 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x36, 6, 12, 8};

static const uint8_t image_data_arial_11px_0x37[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // █∙∙∙∙∙
    // ██∙███
    // ██∙███
    // ███∙██
    // ███∙██
    // ████∙█
    // ████∙█
    // ████∙█
    // ██████
    // ██████
    0xfc,
    0xfc,
    0x80,
    0xdc,
    0xdc,
    0xec,
    0xec,
    0xf4,
    0xf4,
    0xf4,
    0xfc,
    0xfc};
static const tImage arial_11px_0x37 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x37, 6, 12, 8};

static const uint8_t image_data_arial_11px_0x38[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // ██∙∙∙█
    // █∙███∙
    // █∙███∙
    // ██∙∙∙█
    // █∙███∙
    // █∙███∙
    // █∙███∙
    // ██∙∙∙█
    // ██████
    // ██████
    0xfc,
    0xfc,
    0xc4,
    0xb8,
    0xb8,
    0xc4,
    0xb8,
    0xb8,
    0xb8,
    0xc4,
    0xfc,
    0xfc};
static const tImage arial_11px_0x38 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x38, 6, 12, 8};

static const uint8_t image_data_arial_11px_0x39[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // ██∙∙∙█
    // █∙███∙
    // █∙███∙
    // █∙███∙
    // █∙∙∙∙█
    // █∙████
    // █∙███∙
    // ██∙∙∙█
    // ██████
    // ██████
    0xfc,
    0xfc,
    0xc4,
    0xb8,
    0xb8,
    0xb8,
    0x84,
    0xbc,
    0xb8,
    0xc4,
    0xfc,
    0xfc};
static const tImage arial_11px_0x39 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x39, 6, 12, 8};

static const uint8_t image_data_arial_11px_0x3a[12] __attribute__((section(".flashdata.font"))) = {
    // ██
    // ██
    // ██
    // ██
    // █∙
    // ██
    // ██
    // ██
    // ██
    // █∙
    // ██
    // ██
    0xc0,
    0xc0,
    0xc0,
    0xc0,
    0x80,
    0xc0,
    0xc0,
    0xc0,
    0xc0,
    0x80,
    0xc0,
    0xc0};
static const tImage arial_11px_0x3a __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x3a, 2, 12, 8};

static const uint8_t image_data_arial_11px_0x3b[12] __attribute__((section(".flashdata.font"))) = {
    // ██
    // ██
    // ██
    // ██
    // █∙
    // ██
    // ██
    // ██
    // ██
    // █∙
    // █∙
    // █∙
    0xc0,
    0xc0,
    0xc0,
    0xc0,
    0x80,
    0xc0,
    0xc0,
    0xc0,
    0xc0,
    0x80,
    0x80,
    0x80};
static const tImage arial_11px_0x3b __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x3b, 2, 12, 8};

static const uint8_t image_data_arial_11px_0x41[12] __attribute__((section(".flashdata.font"))) = {
    // ████████
    // ████████
    // ████∙███
    // ███∙█∙██
    // ███∙█∙██
    // ███∙█∙██
    // ██∙███∙█
    // ██∙∙∙∙∙█
    // █∙█████∙
    // █∙█████∙
    // ████████
    // ████████
    0xff,
    0xff,
    0xf7,
    0xeb,
    0xeb,
    0xeb,
    0xdd,
    0xc1,
    0xbe,
    0xbe,
    0xff,
    0xff};
static const tImage arial_11px_0x41 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x41, 8, 12, 8};

static const uint8_t image_data_arial_11px_0x42[12] __attribute__((section(".flashdata.font"))) = {
    // ███████
    // ███████
    // ██∙∙∙∙∙
    // █∙████∙
    // █∙████∙
    // █∙∙∙∙∙∙
    // █∙████∙
    // █∙████∙
    // █∙████∙
    // ██∙∙∙∙∙
    // ███████
    // ███████
    0xfe,
    0xfe,
    0xc0,
    0xbc,
    0xbc,
    0x80,
    0xbc,
    0xbc,
    0xbc,
    0xc0,
    0xfe,
    0xfe};
static const tImage arial_11px_0x42 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x42, 7, 12, 8};

static const uint8_t image_data_arial_11px_0x43[12] __attribute__((section(".flashdata.font"))) = {
    // ███████
    // ███████
    // ██∙∙∙██
    // █∙███∙█
    // ██████∙
    // ██████∙
    // ██████∙
    // ██████∙
    // █∙███∙█
    // ██∙∙∙██
    // ███████
    // ███████
    0xfe,
    0xfe,
    0xc6,
    0xba,
    0xfc,
    0xfc,
    0xfc,
    0xfc,
    0xba,
    0xc6,
    0xfe,
    0xfe};
static const tImage arial_11px_0x43 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x43, 7, 12, 8};

static const uint8_t image_data_arial_11px_0x44[12] __attribute__((section(".flashdata.font"))) = {
    // ███████
    // ███████
    // ███∙∙∙∙
    // ██∙███∙
    // █∙████∙
    // █∙████∙
    // █∙████∙
    // █∙████∙
    // ██∙███∙
    // ███∙∙∙∙
    // ███████
    // ███████
    0xfe,
    0xfe,
    0xe0,
    0xdc,
    0xbc,
    0xbc,
    0xbc,
    0xbc,
    0xdc,
    0xe0,
    0xfe,
    0xfe};
static const tImage arial_11px_0x44 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x44, 7, 12, 8};

static const uint8_t image_data_arial_11px_0x45[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // █∙∙∙∙∙
    // █████∙
    // █████∙
    // █∙∙∙∙∙
    // █████∙
    // █████∙
    // █████∙
    // █∙∙∙∙∙
    // ██████
    // ██████
    0xfc,
    0xfc,
    0x80,
    0xf8,
    0xf8,
    0x80,
    0xf8,
    0xf8,
    0xf8,
    0x80,
    0xfc,
    0xfc};
static const tImage arial_11px_0x45 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x45, 6, 12, 8};

static const uint8_t image_data_arial_11px_0x46[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // █∙∙∙∙∙
    // █████∙
    // █████∙
    // ██∙∙∙∙
    // █████∙
    // █████∙
    // █████∙
    // █████∙
    // ██████
    // ██████
    0xfc,
    0xfc,
    0x80,
    0xf8,
    0xf8,
    0xc0,
    0xf8,
    0xf8,
    0xf8,
    0xf8,
    0xfc,
    0xfc};
static const tImage arial_11px_0x46 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x46, 6, 12, 8};

static const uint8_t image_data_arial_11px_0x47[12] __attribute__((section(".flashdata.font"))) = {
    // ████████
    // ████████
    // ███∙∙∙██
    // ██∙███∙█
    // █∙█████∙
    // ███████∙
    // █∙∙∙███∙
    // █∙█████∙
    // ██∙███∙█
    // ███∙∙∙██
    // ████████
    // ████████
    0xff,
    0xff,
    0xe3,
    0xdd,
    0xbe,
    0xfe,
    0x8e,
    0xbe,
    0xdd,
    0xe3,
    0xff,
    0xff};
static const tImage arial_11px_0x47 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x47, 8, 12, 8};

static const uint8_t image_data_arial_11px_0x48[12] __attribute__((section(".flashdata.font"))) = {
    // ███████
    // ███████
    // █∙████∙
    // █∙████∙
    // █∙████∙
    // █∙∙∙∙∙∙
    // █∙████∙
    // █∙████∙
    // █∙████∙
    // █∙████∙
    // ███████
    // ███████
    0xfe,
    0xfe,
    0xbc,
    0xbc,
    0xbc,
    0x80,
    0xbc,
    0xbc,
    0xbc,
    0xbc,
    0xfe,
    0xfe};
static const tImage arial_11px_0x48 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x48, 7, 12, 8};

static const uint8_t image_data_arial_11px_0x49[12] __attribute__((section(".flashdata.font"))) = {
    // ██
    // ██
    // █∙
    // █∙
    // █∙
    // █∙
    // █∙
    // █∙
    // █∙
    // █∙
    // ██
    // ██
    0xc0,
    0xc0,
    0x80,
    0x80,
    0x80,
    0x80,
    0x80,
    0x80,
    0x80,
    0x80,
    0xc0,
    0xc0};
static const tImage arial_11px_0x49 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x49, 2, 12, 8};

static const uint8_t image_data_arial_11px_0x4a[12] __attribute__((section(".flashdata.font"))) = {
    // █████
    // █████
    // █∙███
    // █∙███
    // █∙███
    // █∙███
    // █∙███
    // █∙██∙
    // █∙██∙
    // ██∙∙█
    // █████
    // █████
    0xf8,
    0xf8,
    0xb8,
    0xb8,
    0xb8,
    0xb8,
    0xb8,
    0xb0,
    0xb0,
    0xc8,
    0xf8,
    0xf8};
static const tImage arial_11px_0x4a __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x4a, 5, 12, 8};

static const uint8_t image_data_arial_11px_0x4b[12] __attribute__((section(".flashdata.font"))) = {
    // ███████
    // ███████
    // █∙████∙
    // ██∙███∙
    // ███∙██∙
    // ███∙∙█∙
    // ███∙█∙∙
    // ██∙███∙
    // ██∙███∙
    // █∙████∙
    // ███████
    // ███████
    0xfe,
    0xfe,
    0xbc,
    0xdc,
    0xec,
    0xe4,
    0xe8,
    0xdc,
    0xdc,
    0xbc,
    0xfe,
    0xfe};
static const tImage arial_11px_0x4b __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x4b, 7, 12, 8};

static const uint8_t image_data_arial_11px_0x4c[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // █████∙
    // █████∙
    // █████∙
    // █████∙
    // █████∙
    // █████∙
    // █████∙
    // █∙∙∙∙∙
    // ██████
    // ██████
    0xfc,
    0xfc,
    0xf8,
    0xf8,
    0xf8,
    0xf8,
    0xf8,
    0xf8,
    0xf8,
    0x80,
    0xfc,
    0xfc};
static const tImage arial_11px_0x4c __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x4c, 6, 12, 8};

static const uint8_t image_data_arial_11px_0x4d[12] __attribute__((section(".flashdata.font"))) = {
    // ████████
    // ████████
    // █∙█████∙
    // █∙∙███∙∙
    // █∙∙███∙∙
    // █∙█∙█∙█∙
    // █∙█∙█∙█∙
    // █∙█∙█∙█∙
    // █∙██∙██∙
    // █∙██∙██∙
    // ████████
    // ████████
    0xff,
    0xff,
    0xbe,
    0x9c,
    0x9c,
    0xaa,
    0xaa,
    0xaa,
    0xb6,
    0xb6,
    0xff,
    0xff};
static const tImage arial_11px_0x4d __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x4d, 8, 12, 8};

static const uint8_t image_data_arial_11px_0x4e[12] __attribute__((section(".flashdata.font"))) = {
    // ███████
    // ███████
    // █∙████∙
    // █∙███∙∙
    // █∙██∙█∙
    // █∙██∙█∙
    // █∙█∙██∙
    // █∙█∙██∙
    // █∙∙███∙
    // █∙████∙
    // ███████
    // ███████
    0xfe,
    0xfe,
    0xbc,
    0xb8,
    0xb4,
    0xb4,
    0xac,
    0xac,
    0x9c,
    0xbc,
    0xfe,
    0xfe};
static const tImage arial_11px_0x4e __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x4e, 7, 12, 8};

static const uint8_t image_data_arial_11px_0x4f[12] __attribute__((section(".flashdata.font"))) = {
    // ████████
    // ████████
    // ███∙∙∙██
    // ██∙███∙█
    // █∙█████∙
    // █∙█████∙
    // █∙█████∙
    // █∙█████∙
    // ██∙███∙█
    // ███∙∙∙██
    // ████████
    // ████████
    0xff,
    0xff,
    0xe3,
    0xdd,
    0xbe,
    0xbe,
    0xbe,
    0xbe,
    0xdd,
    0xe3,
    0xff,
    0xff};
static const tImage arial_11px_0x4f __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x4f, 8, 12, 8};

static const uint8_t image_data_arial_11px_0x50[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // ██∙∙∙∙
    // █∙███∙
    // █∙███∙
    // █∙███∙
    // ██∙∙∙∙
    // █████∙
    // █████∙
    // █████∙
    // ██████
    // ██████
    0xfc,
    0xfc,
    0xc0,
    0xb8,
    0xb8,
    0xb8,
    0xc0,
    0xf8,
    0xf8,
    0xf8,
    0xfc,
    0xfc};
static const tImage arial_11px_0x50 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x50, 6, 12, 8};

static const uint8_t image_data_arial_11px_0x51[12] __attribute__((section(".flashdata.font"))) = {
    // ████████
    // ████████
    // ███∙∙∙██
    // ██∙███∙█
    // █∙█████∙
    // █∙█████∙
    // █∙█████∙
    // █∙█∙∙██∙
    // ██∙███∙█
    // █∙█∙∙∙██
    // ████████
    // ████████
    0xff,
    0xff,
    0xe3,
    0xdd,
    0xbe,
    0xbe,
    0xbe,
    0xa6,
    0xdd,
    0xa3,
    0xff,
    0xff};
static const tImage arial_11px_0x51 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x51, 8, 12, 8};

static const uint8_t image_data_arial_11px_0x52[12] __attribute__((section(".flashdata.font"))) = {
    // ███████
    // ███████
    // ██∙∙∙∙∙
    // █∙████∙
    // █∙████∙
    // ██∙∙∙∙∙
    // ███∙██∙
    // ██∙███∙
    // ██∙███∙
    // █∙████∙
    // ███████
    // ███████
    0xfe,
    0xfe,
    0xc0,
    0xbc,
    0xbc,
    0xc0,
    0xec,
    0xdc,
    0xdc,
    0xbc,
    0xfe,
    0xfe};
static const tImage arial_11px_0x52 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x52, 7, 12, 8};

static const uint8_t image_data_arial_11px_0x53[12] __attribute__((section(".flashdata.font"))) = {
    // ███████
    // ███████
    // ██∙∙∙∙█
    // █∙████∙
    // ██████∙
    // ████∙∙█
    // ██∙∙███
    // █∙█████
    // █∙████∙
    // ██∙∙∙∙█
    // ███████
    // ███████
    0xfe,
    0xfe,
    0xc2,
    0xbc,
    0xfc,
    0xf2,
    0xce,
    0xbe,
    0xbc,
    0xc2,
    0xfe,
    0xfe};
static const tImage arial_11px_0x53 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x53, 7, 12, 8};

static const uint8_t image_data_arial_11px_0x54[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // █∙∙∙∙∙
    // ███∙██
    // ███∙██
    // ███∙██
    // ███∙██
    // ███∙██
    // ███∙██
    // ███∙██
    // ██████
    // ██████
    0xfc,
    0xfc,
    0x80,
    0xec,
    0xec,
    0xec,
    0xec,
    0xec,
    0xec,
    0xec,
    0xfc,
    0xfc};
static const tImage arial_11px_0x54 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x54, 6, 12, 8};

static const uint8_t image_data_arial_11px_0x55[12] __attribute__((section(".flashdata.font"))) = {
    // ███████
    // ███████
    // █∙████∙
    // █∙████∙
    // █∙████∙
    // █∙████∙
    // █∙████∙
    // █∙████∙
    // █∙████∙
    // ██∙∙∙∙█
    // ███████
    // ███████
    0xfe,
    0xfe,
    0xbc,
    0xbc,
    0xbc,
    0xbc,
    0xbc,
    0xbc,
    0xbc,
    0xc2,
    0xfe,
    0xfe};
static const tImage arial_11px_0x55 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x55, 7, 12, 8};

static const uint8_t image_data_arial_11px_0x56[12] __attribute__((section(".flashdata.font"))) = {
    // ████████
    // ████████
    // █∙█████∙
    // █∙█████∙
    // ██∙███∙█
    // ██∙███∙█
    // ███∙█∙██
    // ███∙█∙██
    // ████∙███
    // ████∙███
    // ████████
    // ████████
    0xff,
    0xff,
    0xbe,
    0xbe,
    0xdd,
    0xdd,
    0xeb,
    0xeb,
    0xf7,
    0xf7,
    0xff,
    0xff};
static const tImage arial_11px_0x56 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x56, 8, 12, 8};

static const uint8_t image_data_arial_11px_0x57[24] __attribute__((section(".flashdata.font"))) = {
    // ███████████
    // ███████████
    // ∙████∙████∙
    // ∙███∙█∙███∙
    // █∙██∙█∙██∙█
    // █∙██∙█∙██∙█
    // █∙█∙███∙█∙█
    // █∙█∙███∙█∙█
    // ██∙█████∙██
    // ██∙█████∙██
    // ███████████
    // ███████████
    0xff, 0xe0,
    0xff, 0xe0,
    0x7b, 0xc0,
    0x75, 0xc0,
    0xb5, 0xa0,
    0xb5, 0xa0,
    0xae, 0xa0,
    0xae, 0xa0,
    0xdf, 0x60,
    0xdf, 0x60,
    0xff, 0xe0,
    0xff, 0xe0};
static const tImage arial_11px_0x57 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x57, 11, 12, 8};

static const uint8_t image_data_arial_11px_0x58[12] __attribute__((section(".flashdata.font"))) = {
    // ███████
    // ███████
    // █∙████∙
    // ██∙██∙█
    // ██∙██∙█
    // ███∙∙██
    // ███∙∙██
    // ██∙██∙█
    // ██∙██∙█
    // █∙████∙
    // ███████
    // ███████
    0xfe,
    0xfe,
    0xbc,
    0xda,
    0xda,
    0xe6,
    0xe6,
    0xda,
    0xda,
    0xbc,
    0xfe,
    0xfe};
static const tImage arial_11px_0x58 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x58, 7, 12, 8};

static const uint8_t image_data_arial_11px_0x59[12] __attribute__((section(".flashdata.font"))) = {
    // ████████
    // ████████
    // █∙█████∙
    // ██∙███∙█
    // ██∙███∙█
    // ███∙█∙██
    // ████∙███
    // ████∙███
    // ████∙███
    // ████∙███
    // ████████
    // ████████
    0xff,
    0xff,
    0xbe,
    0xdd,
    0xdd,
    0xeb,
    0xf7,
    0xf7,
    0xf7,
    0xf7,
    0xff,
    0xff};
static const tImage arial_11px_0x59 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x59, 8, 12, 8};

// Z from buttontest_panther.png, including the extra top-stroke pixel
static const uint8_t image_data_arial_11px_0x5a[12] __attribute__((section(".flashdata.font"))) = {
    0xfe, 0xfe, 0x80, 0xde, 0xee, 0xee, 0xf6, 0xf6, 0xfa, 0x80, 0xfe, 0xfe};
static const tImage arial_11px_0x5a __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x5a, 7, 12, 8};

static const uint8_t image_data_arial_11px_0x61[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // ██████
    // ██████
    // ██∙∙∙█
    // █∙███∙
    // █∙∙∙∙█
    // █∙███∙
    // █∙∙██∙
    // █∙█∙∙█
    // ██████
    // ██████
    0xfc,
    0xfc,
    0xfc,
    0xfc,
    0xc4,
    0xb8,
    0x84,
    0xb8,
    0x98,
    0xa4,
    0xfc,
    0xfc};
static const tImage arial_11px_0x61 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x61, 6, 12, 8};

static const uint8_t image_data_arial_11px_0x62[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // █████∙
    // █████∙
    // ██∙∙█∙
    // █∙██∙∙
    // █∙███∙
    // █∙███∙
    // █∙██∙∙
    // ██∙∙█∙
    // ██████
    // ██████
    0xfc,
    0xfc,
    0xf8,
    0xf8,
    0xc8,
    0xb0,
    0xb8,
    0xb8,
    0xb0,
    0xc8,
    0xfc,
    0xfc};
static const tImage arial_11px_0x62 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x62, 6, 12, 8};

static const uint8_t image_data_arial_11px_0x63[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // ██████
    // ██████
    // ██∙∙∙█
    // █∙███∙
    // █████∙
    // █████∙
    // █∙███∙
    // ██∙∙∙█
    // ██████
    // ██████
    0xfc,
    0xfc,
    0xfc,
    0xfc,
    0xc4,
    0xb8,
    0xf8,
    0xf8,
    0xb8,
    0xc4,
    0xfc,
    0xfc};
static const tImage arial_11px_0x63 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x63, 6, 12, 8};

static const uint8_t image_data_arial_11px_0x64[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // █∙████
    // █∙████
    // █∙█∙∙█
    // █∙∙██∙
    // █∙███∙
    // █∙███∙
    // █∙∙██∙
    // █∙█∙∙█
    // ██████
    // ██████
    0xfc,
    0xfc,
    0xbc,
    0xbc,
    0xa4,
    0x98,
    0xb8,
    0xb8,
    0x98,
    0xa4,
    0xfc,
    0xfc};
static const tImage arial_11px_0x64 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x64, 6, 12, 8};

static const uint8_t image_data_arial_11px_0x65[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // ██████
    // ██████
    // ██∙∙∙█
    // █∙███∙
    // █∙∙∙∙∙
    // █████∙
    // █∙███∙
    // ██∙∙∙█
    // ██████
    // ██████
    0xfc,
    0xfc,
    0xfc,
    0xfc,
    0xc4,
    0xb8,
    0x80,
    0xf8,
    0xb8,
    0xc4,
    0xfc,
    0xfc};
static const tImage arial_11px_0x65 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x65, 6, 12, 8};

static const uint8_t image_data_arial_11px_0x66[12] __attribute__((section(".flashdata.font"))) = {
    // ████
    // ████
    // █∙██
    // ██∙█
    // █∙∙∙
    // ██∙█
    // ██∙█
    // ██∙█
    // ██∙█
    // ██∙█
    // ████
    // ████
    0xf0,
    0xf0,
    0xb0,
    0xd0,
    0x80,
    0xd0,
    0xd0,
    0xd0,
    0xd0,
    0xd0,
    0xf0,
    0xf0};
static const tImage arial_11px_0x66 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x66, 4, 12, 8};

static const uint8_t image_data_arial_11px_0x67[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // ██████
    // ██████
    // █∙█∙∙█
    // █∙∙██∙
    // █∙███∙
    // █∙███∙
    // █∙∙██∙
    // █∙█∙∙█
    // █∙████
    // ██∙∙∙∙
    0xfc,
    0xfc,
    0xfc,
    0xfc,
    0xa4,
    0x98,
    0xb8,
    0xb8,
    0x98,
    0xa4,
    0xbc,
    0xc0};
static const tImage arial_11px_0x67 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x67, 6, 12, 8};

static const uint8_t image_data_arial_11px_0x68[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // █████∙
    // █████∙
    // ██∙∙█∙
    // █∙██∙∙
    // █∙███∙
    // █∙███∙
    // █∙███∙
    // █∙███∙
    // ██████
    // ██████
    0xfc,
    0xfc,
    0xf8,
    0xf8,
    0xc8,
    0xb0,
    0xb8,
    0xb8,
    0xb8,
    0xb8,
    0xfc,
    0xfc};
static const tImage arial_11px_0x68 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x68, 6, 12, 8};

static const uint8_t image_data_arial_11px_0x69[12] __attribute__((section(".flashdata.font"))) = {
    // ██
    // ██
    // █∙
    // ██
    // █∙
    // █∙
    // █∙
    // █∙
    // █∙
    // █∙
    // ██
    // ██
    0xc0,
    0xc0,
    0x80,
    0xc0,
    0x80,
    0x80,
    0x80,
    0x80,
    0x80,
    0x80,
    0xc0,
    0xc0};
static const tImage arial_11px_0x69 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x69, 2, 12, 8};

static const uint8_t image_data_arial_11px_0x6a[12] __attribute__((section(".flashdata.font"))) = {
    // ███
    // ███
    // █∙█
    // ███
    // █∙█
    // █∙█
    // █∙█
    // █∙█
    // █∙█
    // █∙█
    // █∙█
    // ██∙
    0xe0,
    0xe0,
    0xa0,
    0xe0,
    0xa0,
    0xa0,
    0xa0,
    0xa0,
    0xa0,
    0xa0,
    0xa0,
    0xc0};
static const tImage arial_11px_0x6a __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x6a, 3, 12, 8};

static const uint8_t image_data_arial_11px_0x6b[12] __attribute__((section(".flashdata.font"))) = {
    // █████
    // █████
    // ████∙
    // ████∙
    // █∙██∙
    // ██∙█∙
    // ███∙∙
    // ██∙█∙
    // ██∙█∙
    // █∙██∙
    // █████
    // █████
    0xf8,
    0xf8,
    0xf0,
    0xf0,
    0xb0,
    0xd0,
    0xe0,
    0xd0,
    0xd0,
    0xb0,
    0xf8,
    0xf8};
static const tImage arial_11px_0x6b __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x6b, 5, 12, 8};

static const uint8_t image_data_arial_11px_0x6c[12] __attribute__((section(".flashdata.font"))) = {
    // ██
    // ██
    // █∙
    // █∙
    // █∙
    // █∙
    // █∙
    // █∙
    // █∙
    // █∙
    // ██
    // ██
    0xc0,
    0xc0,
    0x80,
    0x80,
    0x80,
    0x80,
    0x80,
    0x80,
    0x80,
    0x80,
    0xc0,
    0xc0};
static const tImage arial_11px_0x6c __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x6c, 2, 12, 8};

static const uint8_t image_data_arial_11px_0x6d[12] __attribute__((section(".flashdata.font"))) = {
    // ████████
    // ████████
    // ████████
    // ████████
    // ██∙∙∙∙█∙
    // █∙██∙█∙∙
    // █∙██∙██∙
    // █∙██∙██∙
    // █∙██∙██∙
    // █∙██∙██∙
    // ████████
    // ████████
    0xff,
    0xff,
    0xff,
    0xff,
    0xc2,
    0xb4,
    0xb6,
    0xb6,
    0xb6,
    0xb6,
    0xff,
    0xff};
static const tImage arial_11px_0x6d __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x6d, 8, 12, 8};

static const uint8_t image_data_arial_11px_0x6e[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // ██████
    // ██████
    // ██∙∙∙∙
    // █∙███∙
    // █∙███∙
    // █∙███∙
    // █∙███∙
    // █∙███∙
    // ██████
    // ██████
    0xfc,
    0xfc,
    0xfc,
    0xfc,
    0xc0,
    0xb8,
    0xb8,
    0xb8,
    0xb8,
    0xb8,
    0xfc,
    0xfc};
static const tImage arial_11px_0x6e __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x6e, 6, 12, 8};

static const uint8_t image_data_arial_11px_0x6f[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // ██████
    // ██████
    // ██∙∙∙█
    // █∙███∙
    // █∙███∙
    // █∙███∙
    // █∙███∙
    // ██∙∙∙█
    // ██████
    // ██████
    0xfc,
    0xfc,
    0xfc,
    0xfc,
    0xc4,
    0xb8,
    0xb8,
    0xb8,
    0xb8,
    0xc4,
    0xfc,
    0xfc};
static const tImage arial_11px_0x6f __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x6f, 6, 12, 8};

static const uint8_t image_data_arial_11px_0x70[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // ██████
    // ██████
    // ██∙∙█∙
    // █∙██∙∙
    // █∙███∙
    // █∙███∙
    // █∙██∙∙
    // ██∙∙█∙
    // █████∙
    // █████∙
    0xfc,
    0xfc,
    0xfc,
    0xfc,
    0xc8,
    0xb0,
    0xb8,
    0xb8,
    0xb0,
    0xc8,
    0xf8,
    0xf8};
static const tImage arial_11px_0x70 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x70, 6, 12, 8};

static const uint8_t image_data_arial_11px_0x71[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // ██████
    // ██████
    // █∙█∙∙█
    // █∙∙██∙
    // █∙███∙
    // █∙███∙
    // █∙∙██∙
    // █∙█∙∙█
    // █∙████
    // █∙████
    0xfc,
    0xfc,
    0xfc,
    0xfc,
    0xa4,
    0x98,
    0xb8,
    0xb8,
    0x98,
    0xa4,
    0xbc,
    0xbc};
static const tImage arial_11px_0x71 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x71, 6, 12, 8};

static const uint8_t image_data_arial_11px_0x72[12] __attribute__((section(".flashdata.font"))) = {
    // ████
    // ████
    // ████
    // ████
    // █∙█∙
    // ██∙∙
    // ███∙
    // ███∙
    // ███∙
    // ███∙
    // ████
    // ████
    0xf0,
    0xf0,
    0xf0,
    0xf0,
    0xa0,
    0xc0,
    0xe0,
    0xe0,
    0xe0,
    0xe0,
    0xf0,
    0xf0};
static const tImage arial_11px_0x72 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x72, 4, 12, 8};

static const uint8_t image_data_arial_11px_0x73[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // ██████
    // ██████
    // ██∙∙∙█
    // █∙███∙
    // ███∙∙█
    // ██∙███
    // █∙███∙
    // ██∙∙∙█
    // ██████
    // ██████
    0xfc,
    0xfc,
    0xfc,
    0xfc,
    0xc4,
    0xb8,
    0xe4,
    0xdc,
    0xb8,
    0xc4,
    0xfc,
    0xfc};
static const tImage arial_11px_0x73 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x73, 6, 12, 8};

static const uint8_t image_data_arial_11px_0x74[12] __attribute__((section(".flashdata.font"))) = {
    // ████
    // ████
    // ██∙█
    // ██∙█
    // █∙∙∙
    // ██∙█
    // ██∙█
    // ██∙█
    // ██∙█
    // █∙∙█
    // ████
    // ████
    0xf0,
    0xf0,
    0xd0,
    0xd0,
    0x80,
    0xd0,
    0xd0,
    0xd0,
    0xd0,
    0x90,
    0xf0,
    0xf0};
static const tImage arial_11px_0x74 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x74, 4, 12, 8};

static const uint8_t image_data_arial_11px_0x75[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // ██████
    // ██████
    // █∙███∙
    // █∙███∙
    // █∙███∙
    // █∙███∙
    // █∙∙██∙
    // █∙█∙∙█
    // ██████
    // ██████
    0xfc,
    0xfc,
    0xfc,
    0xfc,
    0xb8,
    0xb8,
    0xb8,
    0xb8,
    0x98,
    0xa4,
    0xfc,
    0xfc};
static const tImage arial_11px_0x75 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x75, 6, 12, 8};

static const uint8_t image_data_arial_11px_0x76[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // ██████
    // ██████
    // █∙███∙
    // █∙███∙
    // ██∙█∙█
    // ██∙█∙█
    // ███∙██
    // ███∙██
    // ██████
    // ██████
    0xfc,
    0xfc,
    0xfc,
    0xfc,
    0xb8,
    0xb8,
    0xd4,
    0xd4,
    0xec,
    0xec,
    0xfc,
    0xfc};
static const tImage arial_11px_0x76 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x76, 6, 12, 8};

static const uint8_t image_data_arial_11px_0x77[24] __attribute__((section(".flashdata.font"))) = {
    // ██████████
    // ██████████
    // ██████████
    // ██████████
    // █∙███∙███∙
    // █∙██∙█∙██∙
    // ██∙█∙█∙█∙█
    // ██∙█∙█∙█∙█
    // ███∙███∙██
    // ███∙███∙██
    // ██████████
    // ██████████
    0xff, 0xc0,
    0xff, 0xc0,
    0xff, 0xc0,
    0xff, 0xc0,
    0xbb, 0x80,
    0xb5, 0x80,
    0xd5, 0x40,
    0xd5, 0x40,
    0xee, 0xc0,
    0xee, 0xc0,
    0xff, 0xc0,
    0xff, 0xc0};
static const tImage arial_11px_0x77 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x77, 10, 12, 8};

static const uint8_t image_data_arial_11px_0x78[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // ██████
    // ██████
    // █∙███∙
    // ██∙█∙█
    // ███∙██
    // ███∙██
    // ██∙█∙█
    // █∙███∙
    // ██████
    // ██████
    0xfc,
    0xfc,
    0xfc,
    0xfc,
    0xb8,
    0xd4,
    0xec,
    0xec,
    0xd4,
    0xb8,
    0xfc,
    0xfc};
static const tImage arial_11px_0x78 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x78, 6, 12, 8};

static const uint8_t image_data_arial_11px_0x79[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // ██████
    // ██████
    // █∙███∙
    // █∙███∙
    // ██∙█∙█
    // ██∙█∙█
    // ███∙██
    // ███∙██
    // ███∙██
    // ████∙█
    0xfc,
    0xfc,
    0xfc,
    0xfc,
    0xb8,
    0xb8,
    0xd4,
    0xd4,
    0xec,
    0xec,
    0xec,
    0xf4};
static const tImage arial_11px_0x79 __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x79, 6, 12, 8};

static const uint8_t image_data_arial_11px_0x7a[12] __attribute__((section(".flashdata.font"))) = {
    // ██████
    // ██████
    // ██████
    // ██████
    // █∙∙∙∙∙
    // ██∙███
    // ███∙██
    // ███∙██
    // ████∙█
    // █∙∙∙∙∙
    // ██████
    // ██████
    0xfc,
    0xfc,
    0xfc,
    0xfc,
    0x80,
    0xdc,
    0xec,
    0xec,
    0xf4,
    0x80,
    0xfc,
    0xfc};
static const tImage arial_11px_0x7a __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x7a, 6, 12, 8};

// two Arial hyphen bars replace the old borrowed '=' glyph
static const uint8_t image_data_arial_11px_0x3d[12] __attribute__((section(".flashdata.font"))) = {
    0xf0, 0xf0, 0xf0, 0xf0, 0xf0, 0x80,
    0xf0, 0x80, 0xf0, 0xf0, 0xf0, 0xf0};
static const tImage arial_11px_0x3d __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x3d, 4, 12, 8};

// chevron.png, padded with two blank rows above and below for Arial's line height
// columns follow Arial's mirrored packing for the OLED's native X direction
static const uint8_t image_data_arial_11px_0x3e[12] __attribute__((section(".flashdata.font"))) = {
    0xfc, 0xfc, 0xfc, 0xfc, 0xec, 0xdc,
    0xbc, 0xdc, 0xec, 0xfc, 0xfc, 0xfc};
static const tImage arial_11px_0x3e __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x3e, 6, 12, 8};

// the same chevron mirrored horizontally for '<'
static const uint8_t image_data_arial_11px_0x3c[12] __attribute__((section(".flashdata.font"))) = {
    0xfc, 0xfc, 0xfc, 0xfc, 0xdc, 0xec,
    0xf4, 0xec, 0xdc, 0xfc, 0xfc, 0xfc};
static const tImage arial_11px_0x3c __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x3c, 6, 12, 8};

// slash glyphs, repacked from one byte per pixel
static const uint8_t image_data_arial_11px_0x2f[12] __attribute__((section(".flashdata.font"))) = {
    0xf0, 0xf0, 0xd0, 0xd0, 0xb0, 0xb0,
    0xb0, 0xb0, 0x70, 0x70, 0xf0, 0xf0};
static const tImage arial_11px_0x2f __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x2f, 4, 12, 8};

static const uint8_t image_data_arial_11px_0x5c[12] __attribute__((section(".flashdata.font"))) = {
    0xf0, 0xf0, 0x70, 0x70, 0xb0, 0xb0,
    0xb0, 0xb0, 0xd0, 0xd0, 0xf0, 0xf0};
static const tImage arial_11px_0x5c __attribute__((section(".flashdata.font"))) = {image_data_arial_11px_0x5c, 4, 12, 8};

// quarter-turns of the greater-than chevron, cropped to their five-by-three pixels
static const uint8_t image_data_arial_chevron_up[3] __attribute__((section(".flashdata.font"))) = {0xd8, 0xa8, 0x70};
static const tImage arial_chevron_up __attribute__((section(".flashdata.font"))) = {image_data_arial_chevron_up, 5, 3, 8};
static const uint8_t image_data_arial_chevron_down[3] __attribute__((section(".flashdata.font"))) = {0x70, 0xa8, 0xd8};
static const tImage arial_chevron_down __attribute__((section(".flashdata.font"))) = {image_data_arial_chevron_down, 5, 3, 8};

// keep the original glyph indices for displayPutLetter callers; append new symbols
static const tChar arial_11px_array[] __attribute__((section(".flashdata.font"))) = {
    {0x20, &arial_11px_0x20},
    {0x2d, &arial_11px_0x2d},
    {0x2e, &arial_11px_0x2e},
    {0x41, &arial_11px_0x41},
    {0x42, &arial_11px_0x42},
    {0x43, &arial_11px_0x43},
    {0x44, &arial_11px_0x44},
    {0x45, &arial_11px_0x45},
    {0x46, &arial_11px_0x46},
    {0x47, &arial_11px_0x47},
    {0x48, &arial_11px_0x48},
    {0x49, &arial_11px_0x49},
    {0x4a, &arial_11px_0x4a},
    {0x4b, &arial_11px_0x4b},
    {0x4c, &arial_11px_0x4c},
    {0x4d, &arial_11px_0x4d},
    {0x4e, &arial_11px_0x4e},
    {0x4f, &arial_11px_0x4f},
    {0x50, &arial_11px_0x50},
    {0x51, &arial_11px_0x51},
    {0x52, &arial_11px_0x52},
    {0x53, &arial_11px_0x53},
    {0x54, &arial_11px_0x54},
    {0x55, &arial_11px_0x55},
    {0x56, &arial_11px_0x56},
    {0x57, &arial_11px_0x57},
    {0x58, &arial_11px_0x58},
    {0x59, &arial_11px_0x59},
    {0x5a, &arial_11px_0x5a},
    {0x61, &arial_11px_0x61},
    {0x62, &arial_11px_0x62},
    {0x63, &arial_11px_0x63},
    {0x64, &arial_11px_0x64},
    {0x65, &arial_11px_0x65},
    {0x66, &arial_11px_0x66},
    {0x67, &arial_11px_0x67},
    {0x68, &arial_11px_0x68},
    {0x69, &arial_11px_0x69},
    {0x6a, &arial_11px_0x6a},
    {0x6b, &arial_11px_0x6b},
    {0x6c, &arial_11px_0x6c},
    {0x6d, &arial_11px_0x6d},
    {0x6e, &arial_11px_0x6e},
    {0x6f, &arial_11px_0x6f},
    {0x70, &arial_11px_0x70},
    {0x71, &arial_11px_0x71},
    {0x72, &arial_11px_0x72},
    {0x73, &arial_11px_0x73},
    {0x74, &arial_11px_0x74},
    {0x75, &arial_11px_0x75},
    {0x76, &arial_11px_0x76},
    {0x77, &arial_11px_0x77},
    {0x78, &arial_11px_0x78},
    {0x79, &arial_11px_0x79},
    {0x7a, &arial_11px_0x7a},
    {0x21, &arial_11px_0x21},
    {0x23, &arial_11px_0x23},
    {0x25, &arial_11px_0x25},
    {0x26, &arial_11px_0x26},
    {0x27, &arial_11px_0x27},
    {0x28, &arial_11px_0x28},
    {0x29, &arial_11px_0x29},
    {0x2a, &arial_11px_0x2a},
    {0x2b, &arial_11px_0x2b},
    {0x2c, &arial_11px_0x2c},
    {0x30, &arial_11px_0x30},
    {0x31, &arial_11px_0x31},
    {0x32, &arial_11px_0x32},
    {0x33, &arial_11px_0x33},
    {0x34, &arial_11px_0x34},
    {0x35, &arial_11px_0x35},
    {0x36, &arial_11px_0x36},
    {0x37, &arial_11px_0x37},
    {0x38, &arial_11px_0x38},
    {0x39, &arial_11px_0x39},
    {0x3a, &arial_11px_0x3a},
    {0x3b, &arial_11px_0x3b},
    {0x3d, &arial_11px_0x3d},
    {0x3e, &arial_11px_0x3e}, // '>'
    {0x3c, &arial_11px_0x3c}, // '<'
    {0x2f, &arial_11px_0x5c}, // forward slash
    {0x5c, &arial_11px_0x2f}, // backslash
    {0x1e, &arial_chevron_up},
    {0x1f, &arial_chevron_down}};

const tFont arial_11px __attribute__((section(".flashdata.font"))) = {sizeof(arial_11px_array) / sizeof(arial_11px_array[0]), arial_11px_array};
tFont Font = {sizeof(arial_11px_array) / sizeof(arial_11px_array[0]), arial_11px_array};

// 5px hex numerals, with a one-pixel advance gap
static const uint8_t hex_0[5] __attribute__((section(".flashdata.font"))) = {0x80, 0xb0, 0xb0, 0xb0, 0x80};
static const uint8_t hex_1[5] __attribute__((section(".flashdata.font"))) = {0xe8, 0xe0, 0xe8, 0xe8, 0xe8};
static const uint8_t hex_2[5] __attribute__((section(".flashdata.font"))) = {0x80, 0xb8, 0x80, 0xf0, 0x80};
static const uint8_t hex_3[5] __attribute__((section(".flashdata.font"))) = {0x80, 0xb8, 0x80, 0xb8, 0x80};
static const uint8_t hex_4[5] __attribute__((section(".flashdata.font"))) = {0xb0, 0xb0, 0x80, 0xb8, 0xb8};
static const uint8_t hex_5[5] __attribute__((section(".flashdata.font"))) = {0x80, 0xf0, 0x80, 0xb8, 0x80};
static const uint8_t hex_6[5] __attribute__((section(".flashdata.font"))) = {0x80, 0xf0, 0x80, 0xb0, 0x80};
static const uint8_t hex_7[5] __attribute__((section(".flashdata.font"))) = {0x80, 0xb8, 0xb8, 0xb8, 0xb8};
static const uint8_t hex_8[5] __attribute__((section(".flashdata.font"))) = {0x80, 0xb0, 0x80, 0xb0, 0x80};
static const uint8_t hex_9[5] __attribute__((section(".flashdata.font"))) = {0x80, 0xb0, 0x80, 0xb8, 0x80};
static const uint8_t hex_a[5] __attribute__((section(".flashdata.font"))) = {0x80, 0xb0, 0x80, 0xb0, 0xb0};
static const uint8_t hex_b[5] __attribute__((section(".flashdata.font"))) = {0xc0, 0xb0, 0xc0, 0xb0, 0xc0};
static const uint8_t hex_c[5] __attribute__((section(".flashdata.font"))) = {0x88, 0xf0, 0xf0, 0xf0, 0x88};
static const uint8_t hex_d[5] __attribute__((section(".flashdata.font"))) = {0xc0, 0xb0, 0xb0, 0xb0, 0xc0};
static const uint8_t hex_e[5] __attribute__((section(".flashdata.font"))) = {0x80, 0xf0, 0xc0, 0xf0, 0x80};
static const uint8_t hex_f[5] __attribute__((section(".flashdata.font"))) = {0x80, 0xf0, 0xc0, 0xf0, 0xf0};

static const tImage hex_images[16] __attribute__((section(".flashdata.font"))) = {
    {hex_0, 5, 5, 8},
    {hex_1, 5, 5, 8},
    {hex_2, 5, 5, 8},
    {hex_3, 5, 5, 8},
    {hex_4, 5, 5, 8},
    {hex_5, 5, 5, 8},
    {hex_6, 5, 5, 8},
    {hex_7, 5, 5, 8},
    {hex_8, 5, 5, 8},
    {hex_9, 5, 5, 8},
    {hex_a, 5, 5, 8},
    {hex_b, 5, 5, 8},
    {hex_c, 5, 5, 8},
    {hex_d, 5, 5, 8},
    {hex_e, 5, 5, 8},
    {hex_f, 5, 5, 8}};

static const tChar hex_chars[16] __attribute__((section(".flashdata.font"))) = {
    {'0', &hex_images[0]},
    {'1', &hex_images[1]},
    {'2', &hex_images[2]},
    {'3', &hex_images[3]},
    {'4', &hex_images[4]},
    {'5', &hex_images[5]},
    {'6', &hex_images[6]},
    {'7', &hex_images[7]},
    {'8', &hex_images[8]},
    {'9', &hex_images[9]},
    {'A', &hex_images[10]},
    {'B', &hex_images[11]},
    {'C', &hex_images[12]},
    {'D', &hex_images[13]},
    {'E', &hex_images[14]},
    {'F', &hex_images[15]}};

const tFont hex_5px __attribute__((section(".flashdata.font"))) = {16, hex_chars};

// Sadana Square page digits
// packed rows, MSB first, zero = foreground; keep these runtime glyphs in RAM

static const uint8_t image_data_sadana_0x31[16] = {
    0x00,
    0x00,
    0x00,
    0xe0,
    0xe0,
    0xe0,
    0xe0,
    0xe0,
    0xe0,
    0xe0,
    0xe0,
    0xe0,
    0xe0,
    0xe0,
    0xe0,
    0xe0};
static const tImage sadana_0x31 = {image_data_sadana_0x31, 6, 16, 8};

static const uint8_t image_data_sadana_0x32[32] = {
    0x00, 0x00,
    0x00, 0x00,
    0x00, 0x00,
    0xff, 0x00,
    0xff, 0x00,
    0xff, 0x00,
    0xff, 0x00,
    0x00, 0x00,
    0x00, 0x00,
    0x1f, 0xe0,
    0x1f, 0xe0,
    0x1f, 0xe0,
    0x1f, 0xe0,
    0x00, 0x00,
    0x00, 0x00,
    0x00, 0x00};
static const tImage sadana_0x32 = {image_data_sadana_0x32, 11, 16, 8};

static const uint8_t image_data_sadana_0x33[32] = {
    0x00, 0x00,
    0x00, 0x00,
    0x00, 0x00,
    0xff, 0x00,
    0xff, 0x00,
    0xff, 0x00,
    0xff, 0x00,
    0xe0, 0x20,
    0xe0, 0x20,
    0xff, 0x00,
    0xff, 0x00,
    0xff, 0x00,
    0xff, 0x00,
    0x00, 0x00,
    0x00, 0x00,
    0x00, 0x00};
static const tImage sadana_0x33 = {image_data_sadana_0x33, 11, 16, 8};

static const uint8_t image_data_sadana_0x34[32] = {
    0x1f, 0x00,
    0x1f, 0x00,
    0x1f, 0x00,
    0x1f, 0x00,
    0x1f, 0x00,
    0x1f, 0x00,
    0x1f, 0x00,
    0x00, 0x00,
    0x00, 0x00,
    0xff, 0x00,
    0xff, 0x00,
    0xff, 0x00,
    0xff, 0x00,
    0xff, 0x00,
    0xff, 0x00,
    0xff, 0x00};
static const tImage sadana_0x34 = {image_data_sadana_0x34, 11, 16, 8};

static const uint8_t image_data_sadana_0x35[32] = {
    0x00, 0x00,
    0x00, 0x00,
    0x00, 0x00,
    0x1f, 0xe0,
    0x1f, 0xe0,
    0x1f, 0xe0,
    0x1f, 0xe0,
    0x00, 0x20,
    0x00, 0x00,
    0xff, 0x00,
    0xff, 0x00,
    0xff, 0x00,
    0xff, 0x00,
    0x00, 0x00,
    0x00, 0x00,
    0x00, 0x20};
static const tImage sadana_0x35 = {image_data_sadana_0x35, 11, 16, 8};

static const uint8_t image_data_sadana_0x36[32] = {
    0x00, 0x00,
    0x00, 0x00,
    0x00, 0x00,
    0x1f, 0xe0,
    0x1f, 0xe0,
    0x1f, 0xe0,
    0x1f, 0xe0,
    0x00, 0x00,
    0x00, 0x00,
    0x1f, 0x00,
    0x1f, 0x00,
    0x1f, 0x00,
    0x1f, 0x00,
    0x00, 0x00,
    0x00, 0x00,
    0x00, 0x00};
static const tImage sadana_0x36 = {image_data_sadana_0x36, 11, 16, 8};

static const uint8_t image_data_sadana_0x37[32] = {
    0x00, 0x00,
    0x00, 0x00,
    0x00, 0x00,
    0xff, 0x00,
    0xfe, 0x20,
    0xfe, 0x20,
    0xfc, 0x20,
    0xfc, 0x60,
    0xfc, 0x60,
    0xf8, 0xe0,
    0xf8, 0xe0,
    0xf8, 0xe0,
    0xf1, 0xe0,
    0xf1, 0xe0,
    0xf1, 0xe0,
    0xe3, 0xe0};
static const tImage sadana_0x37 = {image_data_sadana_0x37, 11, 16, 8};

static const uint8_t image_data_sadana_0x38[32] = {
    0x00, 0x00,
    0x00, 0x00,
    0x00, 0x00,
    0x1f, 0x00,
    0x1f, 0x00,
    0x1f, 0x00,
    0x1f, 0x00,
    0x80, 0x20,
    0x80, 0x20,
    0x1f, 0x00,
    0x1f, 0x00,
    0x1f, 0x00,
    0x1f, 0x00,
    0x00, 0x00,
    0x00, 0x00,
    0x00, 0x00};
static const tImage sadana_0x38 = {image_data_sadana_0x38, 11, 16, 8};

static const tChar sadana_array[] = {
    {0x31, &sadana_0x31},
    {0x32, &sadana_0x32},
    {0x33, &sadana_0x33},
    {0x34, &sadana_0x34},
    {0x35, &sadana_0x35},
    {0x36, &sadana_0x36},
    {0x37, &sadana_0x37},
    {0x38, &sadana_0x38}};

const tFont sadana = {sizeof(sadana_array) / sizeof(sadana_array[0]), sadana_array};
