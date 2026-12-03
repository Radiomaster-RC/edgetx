/*
 * Copyright (C) EdgeTX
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

#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * GX32 slave (STM32H562) -> main (STM32H7R7) protocol.
 *
 * 30 byte frame, sent every 10 ms at 115200 8N1:
 *
 *   [0]      0xAB                       header
 *   [1]      0x55                       header
 *   [2..3]   trims, uint16 little endian
 *   [4]      function switches, bit 0 = K1 ... bit 5 = K6
 *   [5..8]   SA..SJ, uint32 little endian, 2 bits per switch
 *   [9..28]  ADC values, 10 x uint16 little endian
 *   [29]     CRC8 of bytes [0..28], polynomial 0x07, init 0x00
 */

#define SLAVE_H5_HEADER_0             0xAB
#define SLAVE_H5_HEADER_1             0x55
#define SLAVE_H5_PACKET_SIZE          30
#define SLAVE_H5_PAYLOAD_SIZE         29
#define SLAVE_H5_ADC_COUNT            10
#define SLAVE_H5_SWITCH_COUNT         10
#define SLAVE_H5_FUNSWITCH_COUNT      6

/* Trim bits, as sent by the slave. */
enum {
  SLAVE_TRIM_T1_L = 0,
  SLAVE_TRIM_T1_R,
  SLAVE_TRIM_T2_U,
  SLAVE_TRIM_T2_D,
  SLAVE_TRIM_T3_U,
  SLAVE_TRIM_T3_D,
  SLAVE_TRIM_T4_L,
  SLAVE_TRIM_T4_R,
  SLAVE_TRIM_T5_U,
  SLAVE_TRIM_T5_D,
  SLAVE_TRIM_T6_U,
  SLAVE_TRIM_T6_D,
};

/* ADC channel order in the packet. */
enum {
  SLAVE_ADC_SLIDER_1 = 0,
  SLAVE_ADC_SLIDER_2,
  SLAVE_ADC_SLIDER_3,
  SLAVE_ADC_SLIDER_4,
  SLAVE_ADC_POT_1,
  SLAVE_ADC_POT_2,
  SLAVE_ADC_POT_3,
  SLAVE_ADC_POT_4,
  SLAVE_ADC_STICK_POT_L,
  SLAVE_ADC_STICK_POT_R
};

/* Switch order in the packed 32 bit field. */
enum {
  SLAVE_SW_A = 0,
  SLAVE_SW_B,
  SLAVE_SW_C,
  SLAVE_SW_D,
  SLAVE_SW_E,
  SLAVE_SW_F,
  SLAVE_SW_G,
  SLAVE_SW_H,
  SLAVE_SW_I,
  SLAVE_SW_J,
};

typedef struct {
  uint16_t trims;
  uint8_t  funswitches;
  uint32_t switches;
  uint16_t adc[SLAVE_H5_ADC_COUNT];

  uint32_t packets;
  uint32_t errors;
  uint8_t  valid;
} slave_h5_data_t;

/* Initialise USART1 and the receive parser. */
void slaveH5Init(void);

/* Parser entry points (also usable from a DMA completion callback). */
void slaveH5ProcessByte(uint8_t data);
void slaveH5ProcessBuffer(const uint8_t* data, uint16_t len);

/* Drain bytes from the USART1 ring buffer.  Called by slaveH5GetData(), so
 * consumers normally do not need to call this directly. */
void slaveH5Poll(void);

/* Snapshot of the last valid packet. Returns false until the first valid
 * packet has been received. */
bool slaveH5GetData(slave_h5_data_t* out);

uint8_t slaveH5Crc8(const uint8_t* data, uint16_t len);

#ifdef __cplusplus
}
#endif
