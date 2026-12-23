#include "i2s.h"
#include "mic.h"
#include "board.h"
#include "hardware/clocks.h"
#include "hardware/dma.h"
#include "hardware/irq.h"
#include "hardware/pio.h"
#include "hardware/sync.h"
#include "i2s.pio.h"

#if PICO_RP2040
#define MIC_PIO pio1 // Maple RX/TX share PIO0
#else
#define MIC_PIO pio2 // Maple RX/TX occupy PIO0 and PIO1
#endif
#define MIC_SM 0u
#define I2S_DMA_RING_BITS 5u

typedef struct I2sReceiveBuffer {
  uint32_t *samples;
  int channel;
  uint consumed;
} I2sReceiveBuffer;

static I2sReceiveBuffer receiveBuffers[2];

// each DMA write pointer wraps within its own 32-byte staging block. Neither
// an IRQ delay nor a completion race can advance it into the driver state
static uint32_t receiveSamples[2][I2S_DMA_SAMPLES]
    __attribute__((aligned(1u << I2S_DMA_RING_BITS)));
_Static_assert(sizeof(receiveSamples[0]) == (1u << I2S_DMA_RING_BITS),
               "DMA write ring must match one staging block");
static bool initialized;
static bool running;
static bool captureLowRate;
static uint programOffset;
static uint nextBuffer;

static void i2sDmaIrq(void);
static void i2sDrainBuffers(bool includePartial);

void i2sInit(void)
{
  if (initialized) {
    return;
  }

  // core 1 owns this IRQ and the capture resources
  pio_sm_claim(MIC_PIO, MIC_SM);
  pio_set_gpio_base(MIC_PIO, 0u);
  programOffset = pio_add_program(MIC_PIO, &mic_i2s_program);
  pio_gpio_init(MIC_PIO, BOARD_MIC_SCK);
  pio_gpio_init(MIC_PIO, BOARD_MIC_WS);
  pio_gpio_init(MIC_PIO, BOARD_MIC_SD);
  gpio_set_drive_strength(BOARD_MIC_SCK, GPIO_DRIVE_STRENGTH_2MA);
  gpio_set_drive_strength(BOARD_MIC_WS, GPIO_DRIVE_STRENGTH_2MA);
  gpio_pull_down(BOARD_MIC_SD);

  for (uint i = 0u; i < 2u; ++i) {
    receiveBuffers[i].samples = receiveSamples[i];
    receiveBuffers[i].channel = dma_claim_unused_channel(true);
  }

  irq_set_exclusive_handler(DMA_IRQ_0, i2sDmaIrq);
  irq_set_enabled(DMA_IRQ_0, true);
  initialized = true;
}

void i2sStart(bool lowRate)
{
  // protocol resets can restore defaults without interrupting the audio source
  if (running && captureLowRate == lowRate) {
    return;
  }

  // stop both DMA partners before changing their clocks and transfer setup
  i2sStop();
  const float rate = lowRate ? 8085.4f : 11025.57f;
  pio_sm_config config = mic_i2s_program_get_default_config(programOffset);
  sm_config_set_sideset_pins(&config, BOARD_MIC_SCK);
  sm_config_set_in_pins(&config, BOARD_MIC_SD);
  sm_config_set_in_shift(&config, false, true, 32u);
  sm_config_set_fifo_join(&config, PIO_FIFO_JOIN_RX);
  sm_config_set_clkdiv(&config, (float)clock_get_hz(clk_sys) / (rate * mic_i2s_CYCLES_PER_FRAME));
  pio_sm_set_consecutive_pindirs(MIC_PIO, MIC_SM, BOARD_MIC_SCK, 2u, true);
  pio_sm_set_consecutive_pindirs(MIC_PIO, MIC_SM, BOARD_MIC_SD, 1u, false);
  pio_sm_init(MIC_PIO, MIC_SM, programOffset, &config);
  pio_sm_exec(MIC_PIO, MIC_SM, pio_encode_set(pio_x, mic_i2s_LOOP_COUNT));
  nextBuffer = 0u;

  for (uint i = 0u; i < 2u; ++i) {
    I2sReceiveBuffer *buffer = &receiveBuffers[i];
    buffer->consumed = 0u;
    dma_channel_config dma = dma_channel_get_default_config(buffer->channel);
    channel_config_set_transfer_data_size(&dma, DMA_SIZE_32);
    channel_config_set_read_increment(&dma, false);
    channel_config_set_write_increment(&dma, true);
    channel_config_set_ring(&dma, true, I2S_DMA_RING_BITS);
    channel_config_set_dreq(&dma, pio_get_dreq(MIC_PIO, MIC_SM, false));
    channel_config_set_chain_to(&dma, receiveBuffers[i ^ 1u].channel);
    dma_channel_configure(
        buffer->channel, &dma, buffer->samples, &MIC_PIO->rxf[MIC_SM], I2S_DMA_SAMPLES, false);
    dma_channel_set_irq0_enabled(buffer->channel, true);
  }

  // arm DMA before starting the clocks so the first sample has somewhere to go
  captureLowRate = lowRate;
  running = true;
  dma_start_channel_mask(1u << receiveBuffers[0].channel);
  pio_sm_set_enabled(MIC_PIO, MIC_SM, true);
}

void i2sStop(void)
{
  if (!initialized) {
    return;
  }

  running = false;
  pio_sm_set_enabled(MIC_PIO, MIC_SM, false);

  for (uint i = 0u; i < 2u; ++i) {
    dma_channel_set_irq0_enabled(receiveBuffers[i].channel, false);
  }

  // disable both before aborting: an abort must not chain into its partner
  for (uint i = 0u; i < 2u; ++i) {
    hw_clear_bits(
        &dma_channel_hw_addr(receiveBuffers[i].channel)->ctrl_trig, DMA_CH0_CTRL_TRIG_EN_BITS);
  }

  for (uint i = 0u; i < 2u; ++i) {
    dma_channel_abort(receiveBuffers[i].channel);
    dma_channel_acknowledge_irq0(receiveBuffers[i].channel);
  }

  pio_sm_clear_fifos(MIC_PIO, MIC_SM);
  pio_sm_set_pins_with_mask(MIC_PIO, MIC_SM, 0u, (1u << BOARD_MIC_SCK) | (1u << BOARD_MIC_WS));
}

static void i2sDmaIrq(void)
{
  // catch-up must not extend the Maple interruption beyond eight samples
  i2sDrainBuffers(false);
}

// core 1 calls this with interrupts disabled after receiving a Maple request
// partial blocks are included so host reads aren't quantized to DMA completions
void i2sDrain(void)
{
  // a complete Maple request is already in RAM, so include both DMA buffers
  i2sDrainBuffers(true);
}

static void i2sDrainBuffers(bool includePartial)
{
  if (!running) {
    return;
  }

  for (uint pass = 0u; pass < 2u; ++pass) {
    I2sReceiveBuffer *buffer = &receiveBuffers[nextBuffer];
    const bool complete = dma_channel_get_irq0_status(buffer->channel);

    if (complete) {
      dma_channel_acknowledge_irq0(buffer->channel);

      if (dma_channel_is_busy(buffer->channel)) {
        // both blocks finished before we serviced this IRQ. The older block
        // is being reused: keep the completed partner and the live remainder
        buffer->consumed = 0u;
        micDiscardStagingAudio();
        nextBuffer ^= 1u;
        continue;
      }
    } else if (!includePartial) {
      break;
    }

    const uint available =
        complete ? I2S_DMA_SAMPLES
                 : I2S_DMA_SAMPLES - dma_channel_hw_addr(buffer->channel)->transfer_count;

    // make the DMA's sample writes visible before reading the samples it counted
    __dmb();

    const uint count = available - buffer->consumed;

    if (count) {
      micStoreI2sSamples(&buffer->samples[buffer->consumed], count);
      buffer->consumed += count;
    }

    if (!complete) {
      break;
    }

    buffer->consumed = 0u;
    nextBuffer ^= 1u;

    if (!includePartial) {
      break;
    }
  }
}
