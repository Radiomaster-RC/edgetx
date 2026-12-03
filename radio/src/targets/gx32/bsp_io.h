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

#include "hal/switch_driver.h"

typedef struct bsp_io_expander_s {
    uint32_t mask;
    uint32_t state;
}bsp_io_expander;

extern bsp_io_expander _io_fs_switches;
extern uint8_t isSwitch3Pos(uint8_t idx);

int bsp_io_init();
uint32_t bsp_io_read_switches();
uint32_t bsp_io_read_fs_switches();
uint32_t bsp_get_fs_switches();
uint32_t bsp_get_switches(void);
uint16_t bsp_input_get();
struct stm32_switch_t;