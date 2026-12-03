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

#include "bsp_io.h"

#include "stm32_ws2812.h"
#include "stm32_switch_driver.h"
#include "stm32_i2c_driver.h"
#include "hal/switch_driver.h"
#include "timers_driver.h"
#include "delays_driver.h"
#include "hal.h"
#include "board.h"
#include "slave_h5_common.h"
#include "debug.h"

extern const stm32_switch_t* boardGetSwitchDef(uint8_t idx);


int bsp_io_init()
{

  slaveH5Init();
  return 0;
}

uint32_t bsp_io_read_switches()
{
  return bsp_get_switches();
}

uint32_t bsp_io_read_fs_switches()
{
  return bsp_get_fs_switches();
}

uint32_t bsp_get_fs_switches()
{
  slave_h5_data_t data;
  if (!slaveH5GetData(&data)) return 0;
  return data.funswitches;
}

uint32_t bsp_get_switches(void)
{
  slave_h5_data_t data;
  if (!slaveH5GetData(&data)) return 0;
  return data.switches;
}

void boardInitSwitches()
{
  bsp_io_init();
}

static SwitchHwPos _decode_switch(uint8_t value, SwitchHwType type)
{
  if (type == SWITCH_HW_3POS) {
    switch (value & 0x03) {
      case 0:
        return SWITCH_HW_DOWN;
      case 1:
        return SWITCH_HW_MID;
      case 2:
        return SWITCH_HW_UP;
      default:
        // 3 is what the current H562 firmware produces for the MIN position
        // because of the (uint8_t - 1) underflow in get_switches().
        return SWITCH_HW_DOWN;
    }
  }

  // 2 position switch: MIN -> DOWN, MAX -> UP
  return ((value & 0x03) == 2) ? SWITCH_HW_UP : SWITCH_HW_DOWN;
}

static SwitchHwPos _get_switch_pos(uint8_t idx, const slave_h5_data_t* data)
{
  const stm32_switch_t* def = boardGetSwitchDef(idx);
  uint8_t value = (uint8_t)((data->switches >> (idx * 2)) & 0x03);

  return _decode_switch(value, def->type);
}

static SwitchHwPos _get_fs_switch_pos(uint8_t idx, const slave_h5_data_t* data)
{
  // Use the board's custom-switch index (SW1 -> 0, SW6 -> 5) instead of
  // assuming a fixed global switch index.  The global index depends on how
  // many regular switches the target has.
  uint8_t fsIdx = switchGetCustomSwitchIdx(idx);
  if (fsIdx >= SLAVE_H5_FUNSWITCH_COUNT) {
    return SWITCH_HW_UP;
  }

  uint8_t value = (uint8_t)((data->funswitches >> fsIdx) & 0x01);

  // The slave sets the bit when the button is pressed.
  return value ? SWITCH_HW_DOWN : SWITCH_HW_UP;
}

SwitchHwPos boardSwitchGetPosition(uint8_t idx)
{
  slave_h5_data_t data;

  if (!slaveH5GetData(&data)) return SWITCH_HW_UP;

  if (switchIsCustomSwitch(idx))
    return _get_fs_switch_pos(idx, &data);

  if (idx < switchGetMaxSwitches())
    return _get_switch_pos(idx, &data);

  return SWITCH_HW_UP;
}
