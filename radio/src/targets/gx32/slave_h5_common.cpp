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

#include "slave_h5_common.h"

#include "board.h"
#include "hal.h"
#include "stm32_gpio.h"
#include "stm32_hal_ll.h"
#include "stm32_serial_driver.h"

#include "hal/adc_driver.h"

#include <string.h>

// -----------------------------------------------------------------------------
// Received data
// -----------------------------------------------------------------------------

static slave_h5_data_t _slave_data;

static uint8_t _frame[SLAVE_H5_PACKET_SIZE];
static uint8_t _frame_len;
static bool _in_frame;

static inline uint16_t _le16(const uint8_t* data)
{
  return (uint16_t)data[0] | ((uint16_t)data[1] << 8);
}

static inline uint32_t _le32(const uint8_t* data)
{
  return (uint32_t)data[0] | ((uint32_t)data[1] << 8) |
         ((uint32_t)data[2] << 16) | ((uint32_t)data[3] << 24);
}

uint8_t slaveH5Crc8(const uint8_t* data, uint16_t len)
{
  uint8_t crc = 0x00;

  for (uint16_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (uint8_t j = 0; j < 8; j++) {
      if (crc & 0x80) {
        crc = (uint8_t)((crc << 1) ^ 0x07);
      } else {
        crc <<= 1;
      }
    }
  }

  return crc;
}

static void _store_packet(const uint8_t* data)
{
  uint32_t primask = __get_PRIMASK();
  __disable_irq();

  _slave_data.trims = _le16(&data[2]);
  _slave_data.funswitches = data[4];
  _slave_data.switches = _le32(&data[5]);

  for (uint8_t i = 0; i < SLAVE_H5_ADC_COUNT; i++) {
    _slave_data.adc[i] = _le16(&data[9 + i * 2]);
  }

  _slave_data.packets++;
  _slave_data.valid = 1;

  __set_PRIMASK(primask);
}

bool slaveH5GetData(slave_h5_data_t* out)
{
  if (!out) return false;

  // The serial driver fills its RX ring buffer from the USART1 IRQ.  Drain it
  // here so the public API works without a dedicated task.
  slaveH5Poll();

  uint32_t primask = __get_PRIMASK();
  __disable_irq();
  *out = _slave_data;
  __set_PRIMASK(primask);

  return out->valid != 0;
}

// -----------------------------------------------------------------------------
// Frame parser
// -----------------------------------------------------------------------------

static void _resync_from_frame(void)
{
  // The frame was corrupt.  Look for a new header inside the bytes we have
  // already collected, so that a single lost byte does not cost two packets.
  for (uint8_t i = 1; i + 1 < SLAVE_H5_PACKET_SIZE; i++) {
    if (_frame[i] == SLAVE_H5_HEADER_0 && _frame[i + 1] == SLAVE_H5_HEADER_1) {
      _frame_len = SLAVE_H5_PACKET_SIZE - i;
      memmove(_frame, &_frame[i], _frame_len);
      _in_frame = true;
      return;
    }
  }

  _frame_len = 0;
  _in_frame = false;
}

void slaveH5ProcessByte(uint8_t data)
{
  if (!_in_frame) {
    if (data == SLAVE_H5_HEADER_0) {
      _frame[0] = data;
      _frame_len = 1;
      _in_frame = true;
    }
    return;
  }

  if (_frame_len == 1) {
    if (data == SLAVE_H5_HEADER_1) {
      _frame[1] = data;
      _frame_len = 2;
    } else if (data != SLAVE_H5_HEADER_0) {
      _frame_len = 0;
      _in_frame = false;
      _slave_data.errors++;
    }
    return;
  }

  _frame[_frame_len++] = data;

  if (_frame_len < SLAVE_H5_PACKET_SIZE) return;

  _in_frame = false;
  _frame_len = 0;

  if (slaveH5Crc8(_frame, SLAVE_H5_PAYLOAD_SIZE) ==
      _frame[SLAVE_H5_PAYLOAD_SIZE]) {
    _store_packet(_frame);
  } else {
    _slave_data.errors++;
    _resync_from_frame();
  }
}

void slaveH5ProcessBuffer(const uint8_t* data, uint16_t len)
{
  if (!data) return;

  while (len--) {
    slaveH5ProcessByte(*data++);
  }
}

// -----------------------------------------------------------------------------
// USART1 driver (uses the generic EdgeTX STM32 serial driver)
// -----------------------------------------------------------------------------

static const stm32_usart_t _slave_usart = {
  .USARTx = SLAVE_UART,
  .txGPIO = SLAVE_UART_TX_GPIO,
  .rxGPIO = SLAVE_UART_RX_GPIO,
  .IRQn = USART1_IRQn,
  .IRQ_Prio = 5,
  .txDMA = nullptr,
  .txDMA_Stream = 0,
  .txDMA_Channel = 0,
  .rxDMA = nullptr,
  .rxDMA_Stream = 0,
  .rxDMA_Channel = 0,
  .set_input = nullptr,
  .txDMA_IRQn = (IRQn_Type)-1,
  .txDMA_IRQ_Prio = 0,
};

DEFINE_STM32_SERIAL_PORT(Slave, _slave_usart, 512, 32);

static void* _slave_serial_ctx = nullptr;

void slaveH5Poll(void)
{
  if (!_slave_serial_ctx) return;

  // Serial getByte() updates the shared read index.  Guard it against other
  // tasks draining the same ring buffer and against the USART RX interrupt.
  uint32_t primask = __get_PRIMASK();
  __disable_irq();

  uint8_t data;
  while (STM32SerialDriver.getByte(_slave_serial_ctx, &data) > 0) {
    slaveH5ProcessByte(data);
  }

  __set_PRIMASK(primask);
}

void slaveH5Init(void)
{
  // bsp_io_init() is called both from boardInit() and from boardInitSwitches().
  // The STM32 serial driver refuses a second init of an already-used USART
  // and returns nullptr, which would permanently disable slaveH5Poll().
  if (_slave_serial_ctx) return;

  memset(&_slave_data, 0, sizeof(_slave_data));
  _frame_len = 0;
  _in_frame = false;

  static const etx_serial_init params = {
    .baudrate = SLAVE_UART_BAUDRATE,
    .encoding = ETX_Encoding_8N1,
    .direction = ETX_Dir_RX,
    .polarity = ETX_Pol_Normal,
  };

  _slave_serial_ctx =
      STM32SerialDriver.init(REF_STM32_SERIAL_PORT(Slave), &params);
}

// -----------------------------------------------------------------------------
// EdgeTX input bridge
// -----------------------------------------------------------------------------

// Called by the generic ADC driver after the local ADC conversion completed.
void boardUpdateAnalogInputs(void)
{
  static bool defaults_set = false;

  const uint8_t offset = adcGetInputOffset(ADC_INPUT_FLEX);
  slave_h5_data_t data;

  if (!slaveH5GetData(&data)) {
    if (!defaults_set) {
      for (uint8_t i = 0; i < 8; i++) {
        setAnalogValue(offset + i, ADC_MAX_VALUE / 2);
      }
      defaults_set = true;
    }
    return;
  }

  defaults_set = true;

    // SL1..SL4
  for (uint8_t i = 0; i < 4; i++) {
    setAnalogValue(offset + i, data.adc[SLAVE_ADC_SLIDER_1 + i]);
  }

  // P1..P4
  for (uint8_t i = 0; i < 4; i++) {
    setAnalogValue(offset  + 4 + i, data.adc[SLAVE_ADC_POT_1 + i]);
  }

    for (uint8_t i = 0; i < 2; i++) {
    setAnalogValue(offset + 8 + i, data.adc[SLAVE_ADC_STICK_POT_L + i]);
  }
}
