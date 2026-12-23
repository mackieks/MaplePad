#pragma once

#include "pico.h"

// the SDK board selects the processor/package; keep the physical wiring here
#if PICO_RP2350 && !PICO_RP2350A
#define BOARD_MAPLE_A 0
#define BOARD_MAPLE_B 1
#define BOARD_PAGE_BUTTON 32
#define BOARD_INPUT_ACT 34
#define BOARD_RUMBLE 26
#define BOARD_BUZZER 28 // GPIO 27 would share the rumble motor's PWM slice
#define BOARD_I2C i2c1  // GPIO 30/31 only reach I2C1
#define BOARD_RTC_SDA 30
#define BOARD_RTC_SCL 31
#define BOARD_OLED_I2C_SDA 30
#define BOARD_OLED_I2C_SCL 31
#define BOARD_MIC_SCK 22
#define BOARD_MIC_WS 23
#define BOARD_MIC_SD 24
#define BOARD_ADC_FIRST_GPIO 40
#define BOARD_ADC_LAST_GPIO 47
#define BOARD_ADC_STICK_X_INPUT 3
#define BOARD_ADC_STICK_Y_INPUT 2
#define BOARD_ADC_STICK_X2_INPUT 4
#define BOARD_ADC_STICK_Y2_INPUT 5
#define BOARD_ADC_TRIGGER_L_INPUT 0
#define BOARD_ADC_TRIGGER_R_INPUT 1
#define BOARD_BUTTON_A 6
#define BOARD_BUTTON_B 7
#define BOARD_BUTTON_X 8
#define BOARD_BUTTON_Y 9
#define BOARD_BUTTON_UP 13
#define BOARD_BUTTON_DOWN 14
#define BOARD_BUTTON_LEFT 15
#define BOARD_BUTTON_RIGHT 16
#define BOARD_BUTTON_START 21
#define BOARD_BUTTON_C 10
#define BOARD_BUTTON_Z 11
#define BOARD_BUTTON_D 12
#define BOARD_BUTTON_UP2 17
#define BOARD_BUTTON_DOWN2 18
#define BOARD_BUTTON_LEFT2 19
#define BOARD_BUTTON_RIGHT2 20
#define BOARD_TURBO_BUTTON 33

#elif PICO_RP2040 || PICO_RP2350A
// RP2040 and RP2350A share the same 30-GPIO wiring and four ADC channels
#define BOARD_MAPLE_A 0
#define BOARD_MAPLE_B 1
#define BOARD_PAGE_BUTTON 18
#define BOARD_INPUT_ACT 20
#define BOARD_RUMBLE 21
#define BOARD_BUZZER 22
#define BOARD_I2C i2c0
#define BOARD_RTC_SDA 24
#define BOARD_RTC_SCL 25
#define BOARD_OLED_I2C_SDA 24
#define BOARD_OLED_I2C_SCL 25
#define BOARD_MIC_SCK 15
#define BOARD_MIC_WS 16
#define BOARD_MIC_SD 17
#define BOARD_ADC_FIRST_GPIO 26
#define BOARD_ADC_LAST_GPIO 29
#define BOARD_ADC_STICK_X_INPUT 0
#define BOARD_ADC_STICK_Y_INPUT 1
#define BOARD_ADC_TRIGGER_L_INPUT 2
#define BOARD_ADC_TRIGGER_R_INPUT 3
#define BOARD_BUTTON_A 6
#define BOARD_BUTTON_B 7
#define BOARD_BUTTON_X 8
#define BOARD_BUTTON_Y 9
#define BOARD_BUTTON_UP 10
#define BOARD_BUTTON_DOWN 11
#define BOARD_BUTTON_LEFT 12
#define BOARD_BUTTON_RIGHT 13
#define BOARD_BUTTON_START 14
// controller setup selects these shared pins only for the matching identity
#define BOARD_BUTTON_C 28
#define BOARD_BUTTON_Z 29
#define BOARD_BUTTON_D 23
#define BOARD_BUTTON_UP2 26
#define BOARD_BUTTON_DOWN2 27
#define BOARD_BUTTON_LEFT2 28
#define BOARD_BUTTON_RIGHT2 29
#define BOARD_TURBO_BUTTON 19
#else
#error "MaplePad only supports RP2040 and RP2350"
#endif

_Static_assert(BOARD_MIC_WS == BOARD_MIC_SCK + 1, "I2S side-set requires adjacent SCK/WS GPIOs");

#define BOARD_OLED_SPI_SCK 2
#define BOARD_OLED_SPI_MOSI 3
#define BOARD_OLED_DC 5
#define BOARD_OLED_RESET 4

_Static_assert(BOARD_MAPLE_B == BOARD_MAPLE_A + 1, "Maple PIO requires adjacent A/B GPIOs");
