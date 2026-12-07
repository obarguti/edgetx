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

/*

OB26 on FK743M2-IIT6 (STM32H743IIT6)

DMA1
Stream4:  I2S_DMA_Stream (audio, SPI2 TX)

DMA2
Stream0:  ADC_EXT_DMA_STREAM (do not move)
Stream1:  TELEMETRY_DMA_Stream_TX
Stream2:  TELEMETRY_DMA_Stream_RX
Stream4:  ADC_DMA_STREAM (do not move)

TIM12:  MIXER_SCHEDULER_TIMER
TIM14:  MS_TIMER
TIM7:   STATUS_LED_PWM_TIMER

SPI2:   AUDIO_SPI (I2S2 to the MAX98357A: PB12 WS, PB13 CK, PB15 SDO)
USART1: TELEMETRY_USART (external module S.Port, PA9 half-duplex)

Pins used by the core board (do not reuse):
  FMC SDRAM:  PD0 PD1 PD8-PD10 PD14 PD15  PE0 PE1 PE7-PE15  PF0-PF5 PF11-PF15
              PG0 PG1 PG2 PG4 PG5 PG8 PG15  PH2 PH3 PH5
  QSPI flash: PB2 PB6 PD11 PD12 PD13 PE2
  SDMMC1:     PC8-PC12 PD2
  USB FS:     PA11 PA12
  SWD:        PA13 PA14
  User LED:   PH7
 */

#ifndef _HAL_H_
#define _HAL_H_

#include "hal_settings.h"

#define ADC_VREF_PREC2                  330

// Flex inputs in ob26.json order: 0 S1, 1 S2, 2 S3, 3 LS, 4 RS.
// Main view slots { BL, BC, BR, left, right, left2, right2 }: the three pots
// share the bottom row, one slider on each side (no second slider per side).
#define MAIN_VIEW_FLEX_SLOTS  { 0, 1, 2, 3, 4, -1, -1 }

// I2C1 on J30: external DS3231 RTC (the PCB has no pull-ups, the module does)
#define I2C_B1                          I2C1
#define I2C_B1_SCL_GPIO                 GPIO_PIN(GPIOB, 8)
#define I2C_B1_SDA_GPIO                 GPIO_PIN(GPIOB, 9)
#define I2C_B1_GPIO_AF                  LL_GPIO_AF_4
#define I2C_B1_CLK_RATE                 100000

// User LED on the core board (PH7)
#define LED_USER_GPIO                   GPIO_PIN(GPIOH, 7)


// Audio: MAX98357A I2S amplifier on I2S2 (SPI2). No MCLK is needed.
#define AUDIO_SPI                       SPI2
#define AUDIO_I2S_WS_GPIO               GPIO_PIN(GPIOB, 12)
#define AUDIO_I2S_CK_GPIO               GPIO_PIN(GPIOB, 13)
#define AUDIO_I2S_SDO_GPIO              GPIO_PIN(GPIOB, 15)
#define I2S_DMA                         DMA1
#define I2S_DMA_Stream                  LL_DMA_STREAM_4
#define I2S_DMA_Stream_Request          LL_DMAMUX1_REQ_SPI2_TX
#define I2S_DMA_Stream_IRQn             DMA1_Stream4_IRQn
#define I2S_DMA_Stream_IRQHandler       DMA1_Stream4_IRQHandler

// SD card (SDMMC1)
#define SD_SDIO                         SDMMC1
#define SD_SDIO_CLK_DIV(fq)             (HAL_RCCEx_GetPeriphCLKFreq(RCC_PERIPHCLK_SDMMC) / (2 * fq))
#define SD_SDIO_TRANSFER_CLK_DIV        SD_SDIO_CLK_DIV(24000000)    // Hz
#define STORAGE_USE_SDIO

// External module bay (J11): S.Port pin only, half-duplex on USART1 TX (PA9).
// CRSF/ELRS modules use this pin. The module is powered from +5V, always on.
#define TELEMETRY_SET_INPUT                 0
#define TELEMETRY_TX_GPIO                   GPIO_PIN(GPIOA, 9)
#define TELEMETRY_RX_GPIO                   GPIO_UNDEF
#define TELEMETRY_USART                     USART1
#define TELEMETRY_USART_IRQn                USART1_IRQn
#define TELEMETRY_USART_IRQHandler          USART1_IRQHandler
#define TELEMETRY_DMA                       DMA2
#define TELEMETRY_DMA_Stream_TX             LL_DMA_STREAM_1
#define TELEMETRY_DMA_Channel_TX            LL_DMAMUX1_REQ_USART1_TX
#define TELEMETRY_DMA_TX_Stream_IRQ         DMA2_Stream1_IRQn
#define TELEMETRY_DMA_TX_IRQHandler         DMA2_Stream1_IRQHandler
#define TELEMETRY_DMA_Stream_RX             LL_DMA_STREAM_2
#define TELEMETRY_DMA_Channel_RX            LL_DMAMUX1_REQ_USART1_RX

// Software IRQ (priority 5, FreeRTOS compatible) used to hand CRSF frames over
#define TELEMETRY_USE_CUSTOM_EXTI
#define CUSTOM_EXTI_IRQ_NAME                ETH_WKUP_IRQ
#define ETH_WKUP_IRQ_Priority               5
#define CUSTOM_EXTI_IRQ_LINE                86
#define TELEMETRY_RX_FRAME_EXTI_LINE        CUSTOM_EXTI_IRQ_LINE

#endif // _HAL_H_
