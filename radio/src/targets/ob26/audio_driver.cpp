/*
 * Copyright (C) EdgeTX
 *
 * Based on code named
 *   opentx - https://github.com/opentx/opentx
 *   th9x - http://code.google.com/p/th9x
 *   er9x - http://code.google.com/p/er9x
 *   gruvin9x - http://code.google.com/p/gruvin9x
 *
 * License GPLv2: http://www.gnu.org/licenses/gpl-2.0.html
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include "audio.h"

#include "hal.h"
#include "stm32_dma.h"
#include "stm32_i2s.h"
#include "stm32_hal_ll.h"

#include <string.h>

// MAX98357A I2S amplifier on I2S2 (SPI2), fed by DMA1 stream 4.
//
//   PB12 (I2S2_WS)  -> LRC
//   PB13 (I2S2_CK)  -> BCLK
//   PB15 (I2S2_SDO) -> DIN
//
// The amplifier derives its clock from BCLK, so there is no MCLK pin. EdgeTX
// produces mono 16-bit samples. The same sample goes to the left and right
// slots, so the amplifier's default (L+R)/2 mix gives full level.
//
// Volume is applied in software by EdgeTX (SOFTWARE_VOLUME), so
// audioSetVolume() has nothing to do.

static const stm32_i2s_t _i2s_dev = {
    .SPIx = AUDIO_SPI,
    .MCK = {GPIO_UNDEF, GPIO_AF5},
    .WS = {AUDIO_I2S_WS_GPIO, GPIO_AF5},
    .CK = {AUDIO_I2S_CK_GPIO, GPIO_AF5},
    .SDO = {AUDIO_I2S_SDO_GPIO, GPIO_AF5},
    .SDI = {GPIO_UNDEF, GPIO_AF5},

    .DMA = I2S_DMA,
    .DMA_Stream = I2S_DMA_Stream,
    .DMA_PeriphRequest = I2S_DMA_Stream_Request,
};

// One 32-bit word per sample: left in the low half, right in the high half.
#define DMA_BUFFER_HALF_LEN AUDIO_BUFFER_SIZE

// Two halves, refilled alternately from the half- and full-transfer interrupts.
#define DMA_BUFFER_LEN (DMA_BUFFER_HALF_LEN * 2)

static uint32_t _dma_buffer[DMA_BUFFER_LEN] __DMA_NO_CACHE;

static void enable_dma_irqs()
{
  LL_DMA_EnableIT_HT(I2S_DMA, I2S_DMA_Stream);
  LL_DMA_EnableIT_TC(I2S_DMA, I2S_DMA_Stream);

  NVIC_SetPriority(I2S_DMA_Stream_IRQn, 7);
  NVIC_EnableIRQ(I2S_DMA_Stream_IRQn);
}

int audioInit()
{
  memset(_dma_buffer, 0, sizeof(_dma_buffer));

  if (stm32_i2s_init(&_i2s_dev)) {
    return -1;
  }

  enable_dma_irqs();
  return 0;
}

// Fixed headroom for the MAX98357A, which has +9 dB of gain at the kit's default
// GAIN setting. Full-scale samples into a 3 W speaker are very loud and clip.
// Each step is -6 dB. EdgeTX's software volume is applied before this.
#define OB26_AUDIO_ATTENUATION_SHIFT 1

static inline uint32_t stereo(audio_data_t sample)
{
  uint32_t s = (uint16_t)(sample >> OB26_AUDIO_ATTENUATION_SHIFT);
  return s | (s << 16);
}

// Copy the next filled EdgeTX buffer into one half of the DMA buffer, or
// silence if there is none.
static void fill_half(uint32_t offset)
{
  auto buffer = audioQueue.buffersFifo.getNextFilledBuffer();

  unsigned idx = 0;
  if (buffer) {
    for (; idx < buffer->size && idx < DMA_BUFFER_HALF_LEN; idx++) {
      _dma_buffer[offset + idx] = stereo(buffer->data[idx]);
    }
  }
  for (; idx < DMA_BUFFER_HALF_LEN; idx++) {
    _dma_buffer[offset + idx] = stereo(AUDIO_DATA_SILENCE);
  }

  if (buffer) audioQueue.buffersFifo.freeNextFilledBuffer();
}

// Called from the audio task. Starts the circular DMA stream when the first
// sound is queued. After that the interrupt keeps it fed (with silence when
// nothing is playing).
void audioConsumeCurrentBuffer()
{
  if (stm32_i2s_is_xfer_started(&_i2s_dev)) return;

  if (!audioQueue.buffersFifo.getNextFilledBuffer()) return;

  fill_half(0);
  for (unsigned i = DMA_BUFFER_HALF_LEN; i < DMA_BUFFER_LEN; i++) {
    _dma_buffer[i] = stereo(AUDIO_DATA_SILENCE);
  }

  stm32_i2s_config_dma_stream(&_i2s_dev, _dma_buffer, DMA_BUFFER_LEN * 2);
  stm32_i2s_start_dma_stream(&_i2s_dev);
}

bool audioHeadphoneDetect() { return false; }

void audioSetVolume(uint8_t volume) { (void)volume; }

extern "C" void I2S_DMA_Stream_IRQHandler(void)
{
  // half transfer: the first half was sent, refill it
  if (stm32_dma_check_ht_flag(I2S_DMA, I2S_DMA_Stream)) {
    fill_half(0);
  }

  // transfer complete: the second half was sent, refill it
  if (stm32_dma_check_tc_flag(I2S_DMA, I2S_DMA_Stream)) {
    fill_half(DMA_BUFFER_HALF_LEN);
  }
}
