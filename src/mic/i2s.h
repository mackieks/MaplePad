#pragma once

#include <stdbool.h>

#define I2S_DMA_SAMPLES 8u

// core 1 only; claim PIO/DMA and install its DMA IRQ before starting capture
void i2sInit(void);
void i2sStart(bool lowRate);
void i2sStop(void);
// core 1 with interrupts disabled: include the partial block on host reads
void i2sDrain(void);
