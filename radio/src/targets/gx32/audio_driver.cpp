#include "lm49450_driver.h"

#include "stm32_dma.h"
#include "stm32_i2s.h"
#include "stm32_i2c_driver.h"

#include "stm32_hal_ll.h"
#include "timers_driver.h"

#include "audio.h"
#include "debug.h"

#define DEFAULT_DAC_VOL -15 // -7dB
#define DEFAULT_HP_VOL 20
#define DEFAULT_SPK_VOL 50



const stm32_i2s_t _i2s_dev = {
    .SPIx = AUDIO_SPI,
    .MCK = {GPIO_PIN(GPIOC, 6), GPIO_AF5},
    .WS = {GPIO_PIN(GPIOB, 4), GPIO_AF7},
    .CK = {GPIO_PIN(GPIOD, 3), GPIO_AF5},
    .SDO = {GPIO_PIN(GPIOC, 3), GPIO_AF5},
    .SDI = {GPIO_PIN(GPIOC, 2), GPIO_AF5},

    .DMA = I2S_DMA,
    .DMA_Stream = I2S_DMA_Stream,
    .DMA_PeriphRequest = I2S_DMA_Stream_Request,
};

// 16 bit, 2 channels
#define DMA_BUFFER_HALF_LEN AUDIO_BUFFER_SIZE

// 2 buffers
#define DMA_BUFFER_LEN (DMA_BUFFER_HALF_LEN * 2)

static uint32_t _dma_buffer[DMA_BUFFER_LEN] __DMA_NO_CACHE;

// GPDMA1 on H7RS uses the linked-list update mechanism to reload the
// source address at the end of each block.  Without this the DMA stops
// after the first 20 ms block and the I2S data line goes idle.
static uintptr_t _ll_addr_reset __DMA_NO_CACHE;

// The LM49450 I2S input is 16-bit two's-complement stereo.  EdgeTX audio
// buffers are mono; duplicate the sample into the left and right slots.
static inline uint32_t _stereo_sample(audio_data_t sample)
{
#if AUDIO_SAMPLE_FMT == AUDIO_SAMPLE_FMT_U16
  const int16_t s = (int16_t)((uint16_t)sample - 0x8000U);
#else
  const int16_t s = (int16_t)sample;
#endif
  return ((uint32_t)(uint16_t)s << 16) | (uint16_t)s;
}

static void enable_dma_irqs()
{
  LL_DMA_EnableIT_HT(I2S_DMA, I2S_DMA_Stream);
  LL_DMA_EnableIT_TC(I2S_DMA, I2S_DMA_Stream);

  NVIC_SetPriority(I2S_DMA_Stream_IRQn, 11);
  NVIC_EnableIRQ(I2S_DMA_Stream_IRQn);
}

int audioInit()
{

  memset(_dma_buffer, 0, sizeof(_dma_buffer));

  // The GX32 bootloader leaves SPI2/SPI3 on their default PLL1Q clock
  // source, but PLL1Q is not enabled.  Route I2S2 to CLKP (HSE, 48 MHz)
  // so audio works even when only the firmware is updated.
  LL_RCC_SetCLKPClockSource(LL_RCC_CLKP_CLKSOURCE_HSE);
  LL_RCC_SetSPIClockSource(LL_RCC_SPI23_CLKSOURCE_CLKP);

  TRACE( "I2S2 kernel clock: %lu Hz\r\n",
        (unsigned long)LL_RCC_GetSPIClockFreq(LL_RCC_SPI23_CLKSOURCE));

  if (stm32_i2s_init(&_i2s_dev)) {
    return -1;
  }

  enable_dma_irqs();

  if (lm49450_init() < 0) {
    TRACE( "LM49450 init failed");
    return -1;
  }

  return 0;
}

static volatile uint32_t _dma_buffer_offset = 0;

void audioConsumeCurrentBuffer()
{
  if (!stm32_i2s_is_xfer_started(&_i2s_dev)) {

    auto buffer = audioQueue.buffersFifo.getNextFilledBuffer();
    if (!buffer) return;

    _dma_buffer_offset = 0;

    unsigned idx = 0;
    for (; idx < buffer->size; idx++) {
      uint32_t offset = _dma_buffer_offset + idx;
      _dma_buffer[offset] = _stereo_sample(buffer->data[idx]);
    }
    for (; idx < DMA_BUFFER_HALF_LEN; idx++) {
      uint32_t offset = _dma_buffer_offset + idx;
      _dma_buffer[offset] = _stereo_sample(AUDIO_DATA_SILENCE);
    }
    audioQueue.buffersFifo.freeNextFilledBuffer();
    stm32_i2s_config_dma_stream(&_i2s_dev, _dma_buffer, DMA_BUFFER_LEN * 2);

#if defined(STM32H7RS)
    // Reload CSAR from _ll_addr_reset at the end of every block so the
    // DMA wraps back to the beginning of _dma_buffer instead of stopping.
    _ll_addr_reset = (uintptr_t)_dma_buffer;
    LL_DMA_SetLinkedListBaseAddr(_i2s_dev.DMA, _i2s_dev.DMA_Stream,
                                 (uintptr_t)&_ll_addr_reset & 0xFFFF0000);
    LL_DMA_ConfigLinkUpdate(_i2s_dev.DMA, _i2s_dev.DMA_Stream,
                            LL_DMA_UPDATE_CSAR,
                            (uintptr_t)&_ll_addr_reset & 0xFFFF);
#endif

    stm32_i2s_start_dma_stream(&_i2s_dev);
  }
}

static inline uint32_t _calc_offset(uint8_t tc)
{
  return tc * DMA_BUFFER_HALF_LEN;
}

static void audio_update_dma_buffer(uint8_t tc)
{
  _dma_buffer_offset = _calc_offset(tc);

  auto buffer = audioQueue.buffersFifo.getNextFilledBuffer();
  if (!buffer) {
    unsigned idx = 0;
    for (; idx < DMA_BUFFER_HALF_LEN; idx++) {
      uint32_t offset = _dma_buffer_offset + idx;
      _dma_buffer[offset] = _stereo_sample(AUDIO_DATA_SILENCE);
    }
  } else {
    unsigned idx = 0;
    for (; idx < buffer->size; idx++) {
      uint32_t offset = _dma_buffer_offset + idx;
      _dma_buffer[offset] = _stereo_sample(buffer->data[idx]);
    }
    for (; idx < DMA_BUFFER_HALF_LEN; idx++) {
      uint32_t offset = _dma_buffer_offset + idx;
      _dma_buffer[offset] = _stereo_sample(AUDIO_DATA_SILENCE);
    }
    audioQueue.buffersFifo.freeNextFilledBuffer();
  }
}

void audioSetVolume(uint8_t volume)
{
  lm49450_set_volume(volume);
}

extern "C" void I2S_DMA_Stream_IRQHandler()
{
  if (stm32_dma_check_ht_flag(I2S_DMA, I2S_DMA_Stream)) {
    audio_update_dma_buffer(0);
  }
  
  if (stm32_dma_check_tc_flag(I2S_DMA, I2S_DMA_Stream)) {
    audio_update_dma_buffer(1);
  }
}
