/*
 * Copyright (C) EdgeTX
 *
 * License GPLv2: http://www.gnu.org/licenses/gpl-2.0.html
 */

#include "lm49450_driver.h"

#include "board.h"
#include "stm32_i2c_driver.h"
#include "hal/i2c_driver.h"
#include "delays_driver.h"
#include "debug.h"

#include "hal/audio_driver.h"

// 7-bit I2C address (1111101b).  The EdgeTX I2C helpers take the 7-bit
// address, not the shifted 8-bit write address.
#define LM49450_ADDR                  0x7D

// Mode Control Register (0x00)
#define LM49450_ENABLE_BIT            (1 << 0)
#define LM49450_MUTE_BIT              (1 << 2)
#define LM49450_SPREAD_SPECTRUM_BIT   (1 << 3)
#define LM49450_DAC_MODE_128          (1 << 5)  // B6:B5 = 01 -> OSR 128

// Clock Control Register (0x01)
// B7 = DAC dither permanently off, B5:B0 = 0 -> bypass RDIV.
// With HSE = 48 MHz the STM32 I2S divider produces MCLK = 8.000 MHz.
#define LM49450_RDIV_BYPASS           0x80

// I2S Mode Register (0x03)
#define LM49450_I2S_MODE_NORMAL       0x00
#define LM49450_I2S_16BIT             0x00

// I2S Clock Register (0x04): I2S and WS are inputs (STM32 is the master)
#define LM49450_I2S_CLOCK_SLAVE       0x00

// 0 dB points from the datasheet volume tables
#define LM49450_HP_0DB                23
#define LM49450_LS_0DB                28

// The STM32H7RS I2S source is HSE 48 MHz.  With I2S MCLK output enabled the
// divider is 48 MHz / 6 = 8.000 MHz.  STM32 WS is MCLK/256, so the matching
// LM49450 mode is DAC_MODE 01 (256*fs), not mode 00 (250*fs).  CP_DIV 49 keeps
// the charge-pump clock close to its nominal 327 kHz.
#define LM49450_CP_DIV                49

static uint8_t _mode_ctrl =
    LM49450_ENABLE_BIT | LM49450_DAC_MODE_128 | LM49450_SPREAD_SPECTRUM_BIT;

static int lm49450_write_reg(uint8_t reg, uint8_t value)
{
  uint8_t data = value;
  return i2c_write(AUDIO_I2C_BUS, LM49450_ADDR, reg, 1, &data, 1) < 0 ? -1 : 0;
}

static int lm49450_read_reg(uint8_t reg, uint8_t* value)
{
  return i2c_read(AUDIO_I2C_BUS, LM49450_ADDR, reg, 1, value, 1) < 0 ? -1 : 0;
}

static void lm49450_set_mute(bool mute)
{
  uint8_t mode = _mode_ctrl;
  if (mute) {
    mode |= LM49450_MUTE_BIT;
  } else {
    mode &= ~LM49450_MUTE_BIT;
  }

  if (lm49450_write_reg(LM49450_REG_MODE_CONTROL, mode) == 0) {
    _mode_ctrl = mode;
  }
}

/**
 * @brief Initialize LM49450 audio subsystem
 *
 * The STM32 I2S2 peripheral runs from a 48 MHz source and provides
 * MCLK = 8.000 MHz.  The LM49450 is kept in I2S slave mode, with
 * DAC_MODE 01 (OSR 128), so the MCLK divider is bypassed.
 */
int lm49450_init(void)
{
  TRACE( "LM49450 init start...\r\n");

  if (i2c_init(AUDIO_I2C_BUS) < 0) {
    TRACE( "LM49450 I2C bus init failed\r\n");
    return -1;
  }

  if (i2c_dev_ready(AUDIO_I2C_BUS, LM49450_ADDR) < 0) {
    TRACE( "LM49450 not found at I2C address 0x%02X\r\n", LM49450_ADDR);
    return -1;
  }

  // Enable the device muted while the clock and I2S interface are configured.
  _mode_ctrl = LM49450_ENABLE_BIT | LM49450_MUTE_BIT |
               LM49450_DAC_MODE_128 | LM49450_SPREAD_SPECTRUM_BIT;
  if (lm49450_write_reg(LM49450_REG_MODE_CONTROL, _mode_ctrl) < 0) {
    TRACE( "LM49450 mode write failed\r\n");
    return -1;
  }
  delay_ms(5);

  // MCLK = 256*fs for DAC mode 01: bypass the MCLK divider.
  if (lm49450_write_reg(LM49450_REG_CLOCK_CONTROL, LM49450_RDIV_BYPASS) < 0)
    return -1;

  // Charge pump clock for the ground-referenced headphone amplifier.
  if (lm49450_write_reg(LM49450_REG_CHARGE_PUMP_CLK, LM49450_CP_DIV) < 0)
    return -1;

  // Normal I2S, 16-bit data; STM32 drives BCLK and WS.
  if (lm49450_write_reg(LM49450_REG_I2S_MODE,
                        LM49450_I2S_MODE_NORMAL | LM49450_I2S_16BIT) < 0)
    return -1;

  if (lm49450_write_reg(LM49450_REG_I2S_CLOCK,
                        LM49450_I2S_CLOCK_SLAVE) < 0)
    return -1;

  // No 3D effect by default.
  if (lm49450_write_reg(LM49450_REG_HP_3D_CONTROL, 0x00) < 0) return -1;
  if (lm49450_write_reg(LM49450_REG_LS_3D_CONTROL, 0x00) < 0) return -1;

  // Set both paths to their 0 dB point.  lm49450_set_volume() applies the
  // user volume afterwards.
  if (lm49450_write_reg(LM49450_REG_HP_VOLUME, LM49450_HP_0DB) < 0)
    return -1;
  if (lm49450_write_reg(LM49450_REG_LS_VOLUME, LM49450_LS_0DB) < 0)
    return -1;

  // Unmute the codec.
  _mode_ctrl = LM49450_ENABLE_BIT | LM49450_DAC_MODE_128 |
               LM49450_SPREAD_SPECTRUM_BIT;
  if (lm49450_write_reg(LM49450_REG_MODE_CONTROL, _mode_ctrl) < 0)
    return -1;

  uint8_t mode = 0;
  if (lm49450_read_reg(LM49450_REG_MODE_CONTROL, &mode) == 0) {
    TRACE( "LM49450 mode register: 0x%02X\r\n", mode);
  }

  TRACE( "LM49450 init complete\r\n");
  return 0;
}

void lm49450_set_volume(uint8_t volume)
{
  if (volume > VOLUME_LEVEL_MAX) volume = VOLUME_LEVEL_MAX;

  if (volume == 0) {
    lm49450_set_mute(true);
    return;
  }

  // Map the EdgeTX 0..VOLUME_LEVEL_MAX range onto the LM49450 32-step
  // volume tables, using their 0 dB points as the maximum.
  uint8_t hp = (uint8_t)((uint16_t)volume * LM49450_HP_0DB /
                         VOLUME_LEVEL_MAX);
  uint8_t ls = (uint8_t)((uint16_t)volume * LM49450_LS_0DB /
                         VOLUME_LEVEL_MAX);

  // Avoid a click while the gain registers change.
  lm49450_set_mute(true);
  lm49450_write_reg(LM49450_REG_HP_VOLUME, hp);
  lm49450_write_reg(LM49450_REG_LS_VOLUME, ls);
  lm49450_set_mute(false);
}
