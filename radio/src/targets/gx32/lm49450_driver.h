/*
 * Copyright (C) EdgeTX
 *
 * License GPLv2: http://www.gnu.org/licenses/gpl-2.0.html
 */

#pragma once

#include <stdint.h>

// Register map for external access if needed
#define LM49450_REG_MODE_CONTROL      0x00
#define LM49450_REG_CLOCK_CONTROL     0x01
#define LM49450_REG_CHARGE_PUMP_CLK   0x02
#define LM49450_REG_I2S_MODE          0x03
#define LM49450_REG_I2S_CLOCK         0x04
#define LM49450_REG_HP_3D_CONTROL     0x05
#define LM49450_REG_LS_3D_CONTROL     0x06
#define LM49450_REG_HP_VOLUME         0x07
#define LM49450_REG_LS_VOLUME         0x08

#ifdef __cplusplus
extern "C" {
#endif

// Returns 0 on success, -1 if the device cannot be reached/configured.
int lm49450_init(void);

// volume is 0..VOLUME_LEVEL_MAX. 0 mutes the codec.
void lm49450_set_volume(uint8_t volume);

#ifdef __cplusplus
}
#endif
