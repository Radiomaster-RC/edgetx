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
 
#include "bootloader/boot.h"
#include "flash_driver.h"
#include "hal/flash_driver.h"
#include "stm32_adc.h"
#include "stm32_gpio.h"

#include "board.h"
#include "boards/generic_stm32/module_ports.h"
#include "boards/generic_stm32/rgb_leds.h"
#include "hal/adc_driver.h"
#include "hal/trainer_driver.h"
#include "hal/switch_driver.h"
#include "hal/abnormal_reboot.h"
#include "hal/watchdog_driver.h"
#include "hal/usb_driver.h"
#include "hal/gpio.h"
#include "hal/rotary_encoder.h"
#include "globals.h"
#include "sdcard.h"
#include "touch.h"
#include "debug.h"

#include "timers_driver.h"
#include "tp_gt911.h"
#include "bsp_io.h"
#include "extram_driver.h"
#include "extflash_driver.h"
#include "bsp_io.h"
#include "bitmapbuffer.h"
#include "colors.h"

#include <string.h>
#include <stdio.h>
#include <stdarg.h>
void MX_UART7_Init(void)
{

  /* USER CODE BEGIN UART7_Init 0 */

  /* USER CODE END UART7_Init 0 */

  LL_USART_InitTypeDef UART_InitStruct = {0};

  LL_GPIO_InitTypeDef GPIO_InitStruct = {0};
  LL_RCC_SetUSARTClockSource(LL_RCC_USART234578_CLKSOURCE_PCLK1);

  /* Peripheral clock enable */
  LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_UART7);

  LL_AHB4_GRP1_EnableClock(LL_AHB4_GRP1_PERIPH_GPIOM);
  /**UART7 GPIO Configuration
  PM9   ------> UART7_TX
  PM8   ------> UART7_RX
  */
  GPIO_InitStruct.Pin = LL_GPIO_PIN_9|LL_GPIO_PIN_8;
  GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
  GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
  GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
  GPIO_InitStruct.Alternate = LL_GPIO_AF_7;
  LL_GPIO_Init(GPIOM, &GPIO_InitStruct);

  /* USER CODE BEGIN UART7_Init 1 */

  /* USER CODE END UART7_Init 1 */
  UART_InitStruct.BaudRate = 115200;
  UART_InitStruct.DataWidth = LL_USART_DATAWIDTH_8B;
  UART_InitStruct.StopBits = LL_USART_STOPBITS_1;
  UART_InitStruct.Parity = LL_USART_PARITY_NONE;
  UART_InitStruct.TransferDirection = LL_USART_DIRECTION_TX_RX;
  UART_InitStruct.HardwareFlowControl = LL_USART_HWCONTROL_NONE;
  UART_InitStruct.OverSampling = LL_USART_OVERSAMPLING_16;
  // UART_InitStruct.PrescalerValue = LL_USART_PRESCALER_DIV1;

  LL_USART_Init(UART7, &UART_InitStruct);
  /* USER CODE BEGIN UART7_Init 2 */
  LL_USART_Enable(UART7); 
  /* USER CODE END UART7_Init 2 */

}

static void uart7_send_byte(uint8_t Data)
{

	while(!LL_USART_IsActiveFlag_TC(UART7))
        ; // wait;
    LL_USART_TransmitData8(UART7, Data);

}
void uart7_send_string(char *str)
{
    uint8_t i;
    for (i = 0; i < strlen(str); i++)
    {
        uart7_send_byte(*(str + i));
    }
}

void debug_tx7(char *fmt, ...)
{
    int len;
    char buf[200];

    va_list arguments;

    va_start(arguments, fmt);
    len = vsnprintf(buf, sizeof(buf) - 1, fmt, arguments);
    va_end(arguments);
    uart7_send_string(buf);
}

// common ADC driver
extern const etx_hal_adc_driver_t _adc_driver;

bool boardBLStartCondition()
{
#if defined(USB_GPIO_VBUS_OPEN_DRAIN)
  gpio_init(USB_GPIO_VBUS, GPIO_IN_PU, GPIO_PIN_SPEED_LOW);
  return gpio_read(USB_GPIO_VBUS) == 0;
#else
  gpio_init(USB_GPIO_VBUS, GPIO_IN, GPIO_PIN_SPEED_LOW);
  return gpio_read(USB_GPIO_VBUS);
#endif
}

void boardBLEarlyInit()
{
  timersInit();
//   bsp_io_init();
//   gpio_clear(UCHARGER_EN_GPIO);
}

void boardBLPreJump()
{
  timersInit();
  ExtFLASH_Init();
  ExtRAM_Init();

  // Stop 1ms timer
  MS_TIMER->CR1 &= ~TIM_CR1_CEN;
}

void boardBLInit()
{
  ExtFLASH_Init();
  ExtRAM_Init();

  // register external FLASH for DFU
  usbRegisterDFUMedia((void*)extflash_dfu_media);

  // register internal & external FLASH for UF2
  flashRegisterDriver(0x08000000, 2 * 1024 * 1024, &stm32_flash_driver);
  flashRegisterDriver(0x70000000, 32 * 1024 * 1024, &extflash_driver);
}

void boardInit()
{
  // enable interrupts
  __enable_irq();
  ledInit();
#if defined(DEBUG)
  serialSetMode(SP_AUX1, UART_MODE_DEBUG);                // indicate AUX1 is used
  serialInit(SP_AUX1, UART_MODE_DEBUG);                   // early AUX1 init
#endif
  MX_UART7_Init();
  bsp_io_init();
  boardInitModulePorts();
  pwrInit();
  delaysInit();
  timersInit();
  pwrOn();

  debug_tx7("into App!\n");

  ExtFLASH_InitRuntime();

  // register internal & external FLASH for UF2
  flashRegisterDriver(0x08000000, 2 * 1024 * 1024, &stm32_flash_driver);
  flashRegisterDriver(0x70000000, 32 * 1024 * 1024, &extflash_driver);

  usbInit();
  rgbLedInit();

  keysInit();
  switchInit();
  rotaryEncoderInit();
  audioInit();
  adcInit(&_adc_driver);
  hapticInit();

#if defined(RTCLOCK)
  rtcInit(); // RTC must be initialized before rambackupRestore() is called
#endif

  delay_ms(50); // GT911 is a bit slow on power ON
  touchPanelInit();
}

extern void rtcDisableBackupReg();

void boardOff()
{
  // lcdOff();

  while (pwrPressed()) {
    WDG_RESET();
  }

  SysTick->CTRL = 0; // turn off systick

#if defined(HAPTIC)
  // Shutdown the Haptic
  hapticDone();
#endif

  rtcDisableBackupReg();
  pwrOff();

  // We reach here only in forced power situations, such as hw-debugging with external power  
  // Enter STM32 stop mode / deep-sleep
  // Code snippet from ST Nucleo PWR_EnterStopMode example
#define PDMode             0x00000000U
#if defined(PWR_CR1_MRUDS) && defined(PWR_CR1_LPUDS) && defined(PWR_CR1_FPDS)
  MODIFY_REG(PWR->CR1, (PWR_CR1_PDDS | PWR_CR1_LPDS | PWR_CR1_FPDS | PWR_CR1_LPUDS | PWR_CR1_MRUDS), PDMode);
#elif defined(PWR_CR_MRLVDS) && defined(PWR_CR_LPLVDS) && defined(PWR_CR_FPDS)
  MODIFY_REG(PWR->CR1, (PWR_CR1_PDDS | PWR_CR1_LPDS | PWR_CR1_FPDS | PWR_CR1_LPLVDS | PWR_CR1_MRLVDS), PDMode);
#else
//  MODIFY_REG(PWR->CR1, (PWR_CR1_P_PDDS| PWR_CR1_LPDS), PDMode);
#endif /* PWR_CR_MRUDS && PWR_CR_LPUDS && PWR_CR_FPDS */

/* Set SLEEPDEEP bit of Cortex System Control Register */
  SET_BIT(SCB->SCR, ((uint32_t)SCB_SCR_SLEEPDEEP_Msk));
  
  // To avoid HardFault at return address, end in an endless loop
  while (1) {
  }
}

#if !defined(BOOT)
    #if !defined(HAPTIC)
    void per5ms() {}
    #endif
#endif

