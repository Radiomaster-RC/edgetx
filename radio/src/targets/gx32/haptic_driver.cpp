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

#include "hal/gpio.h"
#include "stm32_gpio.h"
#include "stm32_timer.h"
#include "stm32_pulse_driver.h"

#include "board.h"

// TIM1 is clocked from APB2.  Use the real timer clock so the prescaler
// calculation is correct (the old 200 MHz value gave the wrong PWM
// frequency on H7RS, where the timer clock is 300 MHz).
#define HAPTIC_TIMER_FREQ (PERI2_FREQUENCY * TIMER_MULT_APB2)

static const stm32_pulse_timer_t _haptic_timer = {
  .GPIO = (gpio_t)HAPTIC_GPIO,
  .GPIO_Alternate = HAPTIC_GPIO_AF,
  .TIMx = HAPTIC_GPIO_TIMER,
  .TIM_Freq = HAPTIC_TIMER_FREQ,
  .TIM_Channel = HAPTIC_TIMER_CHANNEL,
  .TIM_IRQn = (IRQn_Type)-1,
  .DMAx = nullptr,
  .DMA_Stream = 0,
  .DMA_Channel = 0,
  .DMA_IRQn = (IRQn_Type)-1,
  .DMA_TC_CallbackPtr = nullptr,
};

static const stm32_pulse_timer_t _haptic_l_timer = {
  .GPIO = (gpio_t)HAPTIC_L_GPIO,
  .GPIO_Alternate = HAPTIC_L_GPIO_AF,
  .TIMx = HAPTIC_L_GPIO_TIMER,
  .TIM_Freq = HAPTIC_TIMER_FREQ,
  .TIM_Channel = HAPTIC_L_TIMER_CHANNEL,
  .TIM_IRQn = (IRQn_Type)-1,
  .DMAx = nullptr,
  .DMA_Stream = 0,
  .DMA_Channel = 0,
  .DMA_IRQn = (IRQn_Type)-1,
  .DMA_TC_CallbackPtr = nullptr,
};

static const stm32_pulse_timer_t _haptic_r_timer = {
  .GPIO = (gpio_t)HAPTIC_R_GPIO,
  .GPIO_Alternate = HAPTIC_R_GPIO_AF,
  .TIMx = HAPTIC_R_GPIO_TIMER,
  .TIM_Freq = HAPTIC_TIMER_FREQ,
  .TIM_Channel = HAPTIC_R_TIMER_CHANNEL,
  .TIM_IRQn = (IRQn_Type)-1,
  .DMAx = nullptr,
  .DMA_Stream = 0,
  .DMA_Channel = 0,
  .DMA_IRQn = (IRQn_Type)-1,
  .DMA_TC_CallbackPtr = nullptr,
};


void hapticInit(void)
{
  // All three motor outputs share TIM1 (CH1/CH2/CH3).  Initialise the timer
  // time base only once, then configure the three compare channels.  Calling
  // stm32_pulse_init() three times re-initialises TIM1 each time, which can
  // leave the previously configured channels in an inconsistent state.
  stm32_pulse_init(&_haptic_timer, 1000000);

  gpio_init_af((gpio_t)HAPTIC_R_GPIO, HAPTIC_R_GPIO_AF,
               GPIO_PIN_SPEED_MEDIUM);
  gpio_init_af((gpio_t)HAPTIC_L_GPIO, HAPTIC_L_GPIO_AF,
               GPIO_PIN_SPEED_MEDIUM);

  stm32_pulse_config_output(&_haptic_timer, true, LL_TIM_OCMODE_PWM1, 0);
  stm32_pulse_config_output(&_haptic_r_timer, true, LL_TIM_OCMODE_PWM1, 0);
  stm32_pulse_config_output(&_haptic_l_timer, true, LL_TIM_OCMODE_PWM1, 0);

  LL_TIM_SetAutoReload(_haptic_timer.TIMx, 100);
  LL_TIM_EnableCounter(_haptic_timer.TIMx);
}

void hapticOn(uint32_t pwmPercent)
{
  if (pwmPercent > 100) pwmPercent = 100;
  stm32_pulse_set_cmp_val(&_haptic_timer, pwmPercent);
  stm32_pulse_set_cmp_val(&_haptic_l_timer, pwmPercent);
  stm32_pulse_set_cmp_val(&_haptic_r_timer, pwmPercent);
}

void hapticOff(void) { hapticOn(0); }
void hapticDone(void) { hapticOff(); }
