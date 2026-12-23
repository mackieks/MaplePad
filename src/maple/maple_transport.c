#include "maple_transport.h"

#include <stdbool.h>

#include "hardware/dma.h"
#include "hardware/clocks.h"
#include "hardware/pio.h"
#include "hardware/regs/pio.h"
#include "pico/stdlib.h"

#if PICO_RP2350
#include "maple_rx.pio.h"
#else
#include "maple_rx_rp2040.pio.h"
#endif
#include "maple_tx.pio.h"

#define MAPLE_TX_PIO pio0
#define MAPLE_TX_SM 0u
#if PICO_RP2350
#define MAPLE_RX_PIO pio1
#define MAPLE_RX_SM 0u
#else
#define MAPLE_RX_PIO pio0
#define MAPLE_RX_SM 1u
static bool rxProgramLoaded;

_Static_assert(sizeof(maple_rx_program_instructions) <= sizeof(maple_tx_program_instructions), "TX reservation must cover RX");
_Static_assert(sizeof(maple_tx_program_instructions) / sizeof(uint16_t) <= 32u, "Maple must fit one PIO instruction bank");

// both state machines must be stopped before replacing their shared program
static void mapleLoadProgram(const pio_program_t *program)
{
  for (uint i = 0; i < program->length; i++) {
    pio0->instr_mem[i] = program->instructions[i];
  }
}
#endif

// TX delays in maple_tx.pio use 62.5 ns instruction cycles. RX polls pin
// transitions and must run at the full system clock on either target
#define MAPLE_TX_INSTRUCTION_HZ 16000000.0f
#define MAPLE_RX_CLOCK_DIVIDER 1.0f
#define MAPLE_PARTIAL_FRAME_TIMEOUT_US 1000u
#define MAPLE_PAUSE_IDLE_US 2u
#define MAPLE_START_MASK 0xfcu
#define MAPLE_START_VALUE 0x84u

static uint firstMaplePin;
static uint rxProgramOffset;
static uint txProgramOffset;
static int txDmaChannel = -1;

static float mapleTxClockDivider(void)
{
  return (float)clock_get_hz(clk_sys) / MAPLE_TX_INSTRUCTION_HZ;
}

static bool mapleRxByteAvailable(void)
{
  return !pio_sm_is_rx_fifo_empty(MAPLE_RX_PIO, MAPLE_RX_SM);
}

static bool mapleRxCheckAndClearOverflow(void)
{
  const uint32_t mask = 1u << (PIO_FDEBUG_RXSTALL_LSB + MAPLE_RX_SM);

  if ((MAPLE_RX_PIO->fdebug & mask) == 0) {
    return false;
  }

  MAPLE_RX_PIO->fdebug = mask;
  return true;
}

void mapleTransportResetRx(void)
{
  pio_sm_set_enabled(MAPLE_RX_PIO, MAPLE_RX_SM, false);
#if PICO_RP2040
  if (!rxProgramLoaded) {
    pio_sm_set_enabled(MAPLE_TX_PIO, MAPLE_TX_SM, false);
    mapleLoadProgram(&maple_rx_program);
    rxProgramLoaded = true;
  }
#endif
  pio_sm_clear_fifos(MAPLE_RX_PIO, MAPLE_RX_SM);
  pio_sm_restart(MAPLE_RX_PIO, MAPLE_RX_SM);
  pio_sm_exec(MAPLE_RX_PIO, MAPLE_RX_SM, pio_encode_jmp(rxProgramOffset));
#if PICO_RP2350
  pio_sm_set_consecutive_pindirs(MAPLE_RX_PIO, MAPLE_RX_SM, firstMaplePin, 2, false);
#endif
  pio_sm_set_enabled(MAPLE_RX_PIO, MAPLE_RX_SM, true);
}

void mapleTransportPause(void)
{
  // called only between frames, after any TX DMA and terminal PIO stall
  pio_sm_set_enabled(MAPLE_RX_PIO, MAPLE_RX_SM, false);
  pio_sm_clear_fifos(MAPLE_RX_PIO, MAPLE_RX_SM);
  pio_sm_set_enabled(MAPLE_TX_PIO, MAPLE_TX_SM, false);
  pio_sm_set_consecutive_pindirs(MAPLE_TX_PIO, MAPLE_TX_SM, firstMaplePin, 2, false);
}

void mapleTransportInit(uint firstPin)
{
  firstMaplePin = firstPin;

  pio_sm_claim(MAPLE_TX_PIO, MAPLE_TX_SM);
  pio_sm_claim(MAPLE_RX_PIO, MAPLE_RX_SM);

#if PICO_RP2350
  txProgramOffset = pio_add_program(MAPLE_TX_PIO, &maple_tx_program);
  rxProgramOffset = pio_add_program(MAPLE_RX_PIO, &maple_rx_program);
#else
  // reserve the larger program once; both jump tables are assembled at zero
  pio_add_program_at_offset(MAPLE_TX_PIO, &maple_tx_program, 0u);
  txProgramOffset = 0u;
  rxProgramOffset = 0u;
  rxProgramLoaded = false;
#endif

  maple_tx_program_init(
      MAPLE_TX_PIO, MAPLE_TX_SM, txProgramOffset, firstPin, mapleTxClockDivider());
  maple_rx_program_init(
      MAPLE_RX_PIO, MAPLE_RX_SM, rxProgramOffset, firstPin, MAPLE_RX_CLOCK_DIVIDER);

  pio_sm_set_enabled(MAPLE_TX_PIO, MAPLE_TX_SM, false);
  pio_sm_set_consecutive_pindirs(MAPLE_TX_PIO, MAPLE_TX_SM, firstPin, 2, false);

  gpio_pull_up(firstPin);
  gpio_pull_up(firstPin + 1);
  gpio_set_drive_strength(firstPin, GPIO_DRIVE_STRENGTH_2MA); // crosstalk / emi mitigation for poorly-shielded cables
  gpio_set_drive_strength(firstPin + 1u, GPIO_DRIVE_STRENGTH_2MA);

  txDmaChannel = dma_claim_unused_channel(true);
  dma_channel_config config = dma_channel_get_default_config(txDmaChannel);
  channel_config_set_read_increment(&config, true);
  channel_config_set_write_increment(&config, false);
  channel_config_set_transfer_data_size(&config, DMA_SIZE_8);
  channel_config_set_dreq(&config, pio_get_dreq(MAPLE_TX_PIO, MAPLE_TX_SM, true));
  dma_channel_configure(txDmaChannel, &config, &MAPLE_TX_PIO->txf[MAPLE_TX_SM], NULL, 0, false);

  mapleTransportResetRx();
}

MapleTransportResult mapleTransportReceive(uint8_t *frame, size_t capacity, size_t *length,
                                           const bool *pauseRequested, uint32_t pauseAfterUs)
{
  if (frame == NULL || length == NULL || capacity < 5u) {
    return MAPLE_TRANSPORT_BAD_ARGUMENT;
  }

  *length = 0;
  uint8_t previous = 0;
  size_t expected = 0;
  bool receiving = false;
  bool pauseSeen = false;
  uint8_t previousPins = 0u;
  uint32_t lastProgress = time_us_32();
  uint32_t idleSince = lastProgress;

  for (;;) {
    if (mapleRxCheckAndClearOverflow()) {
      mapleTransportResetRx();
      return MAPLE_TRANSPORT_RX_OVERFLOW;
    }

    if (!mapleRxByteAvailable()) {
      if (receiving && (uint32_t)(time_us_32() - lastProgress) > MAPLE_PARTIAL_FRAME_TIMEOUT_US) {
        mapleTransportResetRx();
        return MAPLE_TRANSPORT_TIMEOUT;
      }

      if (!receiving && pauseRequested != NULL && __atomic_load_n(pauseRequested, __ATOMIC_ACQUIRE)) {
        const uint32_t now = time_us_32();
        const uint8_t pins = gpio_get(firstMaplePin) | (gpio_get(firstMaplePin + 1u) << 1u);

        if (!pauseSeen || pins != previousPins) {
          idleSince = now;
        }

        pauseSeen = true;
        previousPins = pins;

        // an empty FIFO can mean the first byte is still forming, or an unpowered
        // Dreamcast is holding a line low. Time out the latter without requiring a rising edge
        const uint32_t quietUs = pins == 3u ? MAPLE_PAUSE_IDLE_US : MAPLE_PARTIAL_FRAME_TIMEOUT_US;

        if ((uint32_t)(now - idleSince) >= quietUs && (pauseAfterUs == 0u || (int32_t)(now - pauseAfterUs) >= 0)) {
          return MAPLE_TRANSPORT_PAUSED;
        }
      }

      tight_loop_contents();
      continue;
    }

    const uint8_t sample = (uint8_t)pio_sm_get(MAPLE_RX_PIO, MAPLE_RX_SM);
    lastProgress = time_us_32();
    idleSince = lastProgress;

    if (!receiving) {
      if ((sample & MAPLE_START_MASK) != MAPLE_START_VALUE) {
        // drop partial ISR bits as well as queued samples before looking for
        // the next start pattern; keeping byte alignment can lock out RX
        mapleTransportResetRx();
        previous = 0;
        continue;
      }

      previous = sample;
      receiving = true;
      continue;
    }

    const uint8_t value = (uint8_t)(((previous & 0x03u) << 6) | ((sample & 0xfcu) >> 2));
    previous = sample;

    const size_t wireOffset = *length;

    if (wireOffset >= capacity) {
      mapleTransportResetRx();
      return MAPLE_TRANSPORT_BAD_LENGTH;
    }

    frame[wireOffset] = value;
    (*length)++;

    if (*length == 4u) {
      if (!mapleFrameExpectedLength(frame, capacity, &expected)) {
        mapleTransportResetRx();
        return MAPLE_TRANSPORT_BAD_LENGTH;
      }
    }

    if (expected != 0u && *length == expected) {
      pio_sm_set_enabled(MAPLE_RX_PIO, MAPLE_RX_SM, false);

      if (!mapleFrameChecksumValid(frame, expected)) {
        mapleTransportResetRx();
        return MAPLE_TRANSPORT_BAD_CHECKSUM;
      }

      return MAPLE_TRANSPORT_OK;
    }
  }
}

MapleTransportResult mapleTransportTransmit(const uint8_t *frame, size_t length)
{
  if (frame == NULL || length < 5u || length > MAPLE_FRAME_MAX_BYTES || ((length - 1u) & 3u) != 0u) {
    return MAPLE_TRANSPORT_BAD_ARGUMENT;
  }

  if (dma_channel_is_busy(txDmaChannel)) {
    mapleTransportResetRx();
    return MAPLE_TRANSPORT_TX_BUSY;
  }

  pio_sm_set_enabled(MAPLE_RX_PIO, MAPLE_RX_SM, false);
  pio_sm_clear_fifos(MAPLE_RX_PIO, MAPLE_RX_SM);

  pio_sm_set_enabled(MAPLE_TX_PIO, MAPLE_TX_SM, false);
  pio_sm_clear_fifos(MAPLE_TX_PIO, MAPLE_TX_SM);
#if PICO_RP2040
  mapleLoadProgram(&maple_tx_program);
  rxProgramLoaded = false;
#endif
  pio_sm_restart(MAPLE_TX_PIO, MAPLE_TX_SM);
  pio_sm_exec(MAPLE_TX_PIO, MAPLE_TX_SM, pio_encode_jmp(txProgramOffset));
  pio_sm_set_pins_with_mask(
      MAPLE_TX_PIO, MAPLE_TX_SM, 3u << firstMaplePin, 3u << firstMaplePin);
  pio_sm_set_pindirs_with_mask(
      MAPLE_TX_PIO, MAPLE_TX_SM, 3u << firstMaplePin, 3u << firstMaplePin);

  MAPLE_TX_PIO->fdebug = 1u << (PIO_FDEBUG_TXSTALL_LSB + MAPLE_TX_SM);
  pio_sm_put(MAPLE_TX_PIO, MAPLE_TX_SM, (uint32_t)frame[0] * 0x01010101u);
  dma_channel_set_read_addr(txDmaChannel, frame + 1u, false);
  dma_channel_set_trans_count(txDmaChannel, length - 1u, true);
  pio_sm_set_enabled(MAPLE_TX_PIO, MAPLE_TX_SM, true);
  dma_channel_wait_for_finish_blocking(txDmaChannel);

  const uint32_t stallMask = 1u << (PIO_FDEBUG_TXSTALL_LSB + MAPLE_TX_SM);

  // TXSTALL is sticky: discard any earlier stall, then confirm the terminal
  // blocking pull at the wrap target, not an OUT stalled during the payload
  MAPLE_TX_PIO->fdebug = stallMask;

  while ((MAPLE_TX_PIO->fdebug & stallMask) == 0 || !pio_sm_is_tx_fifo_empty(MAPLE_TX_PIO, MAPLE_TX_SM) || pio_sm_get_pc(MAPLE_TX_PIO, MAPLE_TX_SM) != txProgramOffset + maple_tx_wrap_target) {
    tight_loop_contents();
  }

  // the TX end pattern leaves A high and B low. Keep driving that state until
  // RX is armed; releasing B first exposes an idle bus before we can receive
  // the host's next request (WinCE can turn around in less than 1 us)
  pio_sm_set_enabled(MAPLE_TX_PIO, MAPLE_TX_SM, false);
  mapleTransportResetRx();

  // RX is now waiting for B high. Release output enables only: do not SET B
  // high. The pull-up brings B back to idle naturally with RX already running
  // GPIO mux ownership stays with TX PIO; RX observes the pads independently
  pio_sm_set_consecutive_pindirs(MAPLE_TX_PIO, MAPLE_TX_SM, firstMaplePin, 2, false);
  return MAPLE_TRANSPORT_OK;
}
