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

#ifndef _HAL_H_
#define _HAL_H_

#define CPU_FREQ                600000000

#define PERI1_FREQUENCY         150000000
#define PERI2_FREQUENCY         150000000
#define TIMER_MULT_APB1         2
#define TIMER_MULT_APB2         2
/* Timers Allocation:
 * TIM1 = Haptic1
 * TIM4 = Trainer
 * TIM6 = Audio
 * TIM7 = 2 MHz counter
 *
 * TIM13 = backlight
 * TIM14 = 5 ms counter
 */

/*GPDMA1
* Stream0:  ADC1 (sticks)
* Stream1:  ADC2 (battery / internal VBAT)
* Stream2:  AUDIO
* Stream3:  RGB
* Stream4:  INTERNAL_MODULE_DMA_TX_STREAM
* Stream5:  INTERNAL_MODULE_DMA_RX_STREAM
* Stream6:  SPORT_SERIAL_DMA_TX_STREAM
* Stream7:  SPORT_SERIAL_DMA_TX_STREAM
* Stream8:  EXTMODULE_USART_TX_DMA_STREAM
* Stream9:  EXTMODULE_USART_RX_DMA_STREAM
* Stream10:  EXTMODULE_TIMER_DMA_STREAM
* Stream11:  
* Stream12:
* Stream13:  
* Stream14:  
* Stream15:  
*/
/**
 * IRQ_Priority
 * 1
 * 2
 * 3
 * 4 LTDC_IRQ_PRIO
 * 5 EXTI12_IRQ_Priority 
 * 6 DMA_SCREEN_IRQ_PRIO
 * 7 ROTARY_ENCODER_TIMER_IRQn
 * 8 EXTI13_IRQ_Priority
 * 9 TOUCH EXTI3_IRQ_Priority
 */
// ADC

#define ADC_VREF_PREC2 330 

#define ADC_GPIO_PIN_STICK_LH       LL_GPIO_PIN_6 // PA.06
#define ADC_GPIO_PIN_STICK_LV       LL_GPIO_PIN_1 //PB.01
#define ADC_GPIO_PIN_STICK_RV       LL_GPIO_PIN_0 //PC.00
#define ADC_GPIO_PIN_STICK_RH       LL_GPIO_PIN_4 //PC.04        
#define ADC_GPIO_PIN_BATT           LL_GPIO_PIN_5 // PA.05          


#define ADC_GPIOA_PINS              (ADC_GPIO_PIN_STICK_LH | ADC_GPIO_PIN_BATT )
#define ADC_GPIOB_PINS              ADC_GPIO_PIN_STICK_LV 
#define ADC_GPIOC_PINS              (ADC_GPIO_PIN_STICK_RH | ADC_GPIO_PIN_STICK_RV)

// Fake gimbal channels
#define ADC_CHANNEL_STICK_LH        LL_ADC_CHANNEL_3 // ADC1_INP3  
#define ADC_CHANNEL_STICK_LV        LL_ADC_CHANNEL_5 // ADC1_INP5  
#define ADC_CHANNEL_STICK_RV        LL_ADC_CHANNEL_10 // ADC1_INP10  
#define ADC_CHANNEL_STICK_RH        LL_ADC_CHANNEL_4 // ADC1_INP4 
   
#define ADC_CHANNEL_BATT            LL_ADC_CHANNEL_18 // ADC2_INP18 (PA5)
#define ADC_CHANNEL_RTC_BAT         LL_ADC_CHANNEL_VBAT // ADC2 internal VBAT

/*
 * Slave MCU (STM32H562) analog controls, forwarded over USART1.
 *
 * The H7R7 has no pins for these inputs.  Alias them to ADC channels that
 * are already sampled by the main ADC so the generic STM32 ADC driver skips
 * them (duplicate channel), while EdgeTX still exposes them as FLEX inputs.
 * Their values are updated from the slave packets in slave_h5_common.cpp.
 */
#define ADC_GPIO_PIN_POT1           ADC_GPIO_PIN_STICK_LH
#define ADC_GPIO_PIN_POT2           ADC_GPIO_PIN_STICK_LV
#define ADC_GPIO_PIN_POT3           ADC_GPIO_PIN_STICK_RV
#define ADC_GPIO_PIN_POT4           ADC_GPIO_PIN_STICK_RH
#define ADC_GPIO_PIN_SLIDER1        ADC_GPIO_PIN_STICK_LH
#define ADC_GPIO_PIN_SLIDER2        ADC_GPIO_PIN_STICK_LV
#define ADC_GPIO_PIN_SLIDER3        ADC_GPIO_PIN_STICK_RV
#define ADC_GPIO_PIN_SLIDER4        ADC_GPIO_PIN_STICK_RH
#define ADC_GPIO_PIN_EXT1             ADC_GPIO_PIN_STICK_LH      
#define ADC_GPIO_PIN_EXT2             ADC_GPIO_PIN_STICK_LV
      
#define ADC_CHANNEL_POT1            LL_ADC_CHANNEL_3
#define ADC_CHANNEL_POT2            LL_ADC_CHANNEL_5
#define ADC_CHANNEL_POT3            LL_ADC_CHANNEL_10
#define ADC_CHANNEL_POT4            LL_ADC_CHANNEL_4
#define ADC_CHANNEL_SLIDER1         LL_ADC_CHANNEL_3
#define ADC_CHANNEL_SLIDER2         LL_ADC_CHANNEL_5
#define ADC_CHANNEL_SLIDER3         LL_ADC_CHANNEL_10
#define ADC_CHANNEL_SLIDER4         LL_ADC_CHANNEL_4
#define ADC_CHANNEL_EXT1            LL_ADC_CHANNEL_10
#define ADC_CHANNEL_EXT2            LL_ADC_CHANNEL_4

#define ADC_MAIN                    ADC1
#define ADC_DMA                     GPDMA1
#define ADC_DMA_CHANNEL             LL_GPDMA1_REQUEST_ADC1
#define ADC_DMA_STREAM              LL_DMA_CHANNEL_0
#define ADC_DMA_STREAM_IRQ          GPDMA1_Channel0_IRQn
#define ADC_DMA_STREAM_IRQHandler   GPDMA1_Channel0_IRQHandler

// Battery and internal VBAT are on ADC2 (PA5 = ADC2_INP18), not ADC1.
// Keep the stick channels on ADC1 and sample the battery with a separate ADC.
#define ADC_EXT                     ADC2
#define ADC_EXT_CHANNELS            { ADC_CHANNEL_BATT, ADC_CHANNEL_RTC_BAT }
#define ADC_EXT_DMA                 GPDMA1
#define ADC_EXT_DMA_CHANNEL         LL_GPDMA1_REQUEST_ADC2
#define ADC_EXT_DMA_STREAM          LL_DMA_CHANNEL_1
#define ADC_EXT_DMA_STREAM_IRQ      GPDMA1_Channel1_IRQn
#define ADC_EXT_DMA_STREAM_IRQHandler GPDMA1_Channel1_IRQHandler
#define ADC_EXT_SAMPTIME            LL_ADC_SAMPLINGTIME_92CYCLES_5

#define ADC_SAMPTIME                LL_ADC_SAMPLINGTIME_92CYCLES_5
#define ADC_DIRECTION {       	 \
    0,0,0,0,  /* gimbals */    \
    0,0,0,0,  /* P1..P4 */     \
    0,0,0,0,  /* SL1..SL4 */   \
    0,	     	/* vbat */       \
    0        	/* rtc_bat */    \
  }

// Power
#define PWR_SWITCH_GPIO             GPIO_PIN(GPIOD, 15)  // PD.15
#define PWR_ON_GPIO                 GPIO_PIN(GPIOD, 14)  // PD.14

// Chargers (USB and wireless)
#define UCHARGER_GPIO               GPIO_PIN(GPIOD, 13) // PD.13 input
#define UCHARGER_EN_GPIO            GPIO_PIN(GPIOM, 0)  // PM.00 output

// #if defined (WIRELESS_CHARGER)
//   #define WCHARGER_GPIO               GPIO_PIN(GPIOI, 9)  // PI.09 input
//   #define WCHARGER_CHARGE_END_GPIO    GPIO_PIN(GPIOI, 10) // PI.10 input
//   #define WCHARGER_EN_GPIO            GPIO_PIN(GPIOH, 4)  // PH.04 output
//   #define WCHARGER_I_CONTROL_GPIO     GPIO_PIN(GPIOH, 13) // PH.13 output
// #endif

// TODO! Check IOLL1 to PI.01 connectivity!

// S.Port update connector
// #define SPORT_MAX_BAUDRATE              400000
// #define SPORT_UPDATE_RCC_AHB1Periph     0
#define HAS_SPORT_UPDATE_CONNECTOR()    (false)

// Slave MCU (STM32H562) serial link, USART1 on PF.13 (TX) / PF.12 (RX)
#define SLAVE_UART                      USART1
#define SLAVE_UART_TX_GPIO              GPIO_PIN(GPIOF, 13)
#define SLAVE_UART_RX_GPIO              GPIO_PIN(GPIOF, 12)
#define SLAVE_UART_BAUDRATE             115200

// Serial Port (DEBUG)
// We will temporarily used the PPM and the HEARTBEAT PINS
// #define AUX_SERIAL_RCC_AHB1Periph       (RCC_AHB1Periph_GPIOC | RCC_AHB1Periph_GPIOE)
// #define AUX_SERIAL_RCC_APB1Periph       0
// #define AUX_SERIAL_RCC_APB2Periph       RCC_APB2Periph_USART6
// #define AUX_SERIAL_GPIO                 GPIOC
// #define AUX_SERIAL_GPIO_PIN_TX          GPIO_Pin_6  // PC.06
// #define AUX_SERIAL_GPIO_PIN_RX          GPIO_Pin_7  // PC.07
// #define AUX_SERIAL_GPIO_PinSource_TX    GPIO_PinSource6
// #define AUX_SERIAL_GPIO_PinSource_RX    GPIO_PinSource7
// #define AUX_SERIAL_GPIO_AF              GPIO_AF_USART6
// #define AUX_SERIAL_USART                USART6
// #define AUX_SERIAL_USART_IRQHandler     USART6_IRQHandler
// #define AUX_SERIAL_USART_IRQn           USART6_IRQn
// #define AUX_SERIAL_TX_INVERT_GPIO       GPIOE
// #define AUX_SERIAL_TX_INVERT_GPIO_PIN   GPIO_Pin_3  // PE.03
// #define AUX_SERIAL_RX_INVERT_GPIO       GPIOI
// #define AUX_SERIAL_RX_INVERT_GPIO_PIN   GPIO_Pin_15 // PI.15



// Software IRQ (Prio 5 -> FreeRTOS compatible)
// #define TELEMETRY_RX_FRAME_EXTI_LINE    LL_EXTI_LINE_4
// #define USE_EXTI4_IRQ
// #define EXTI4_IRQ_Priority 5

// USB
#define USB_GPIO_EN                   GPIO_PIN(GPIOM, 14) // PM.14
#define USB_GPIO_VBUS                 GPIO_PIN(GPIOE,  14) // PE.14
#if defined(USE_USB_HS)
  #define USB_GPIO_VBUS_OPEN_DRAIN
  #define USB_GPIO_DM                   GPIO_PIN(GPIOM, 5) // PM.05
  #define USB_GPIO_DP                   GPIO_PIN(GPIOM, 6) // PM.06
#else
  #define USB_GPIO_DM                   GPIO_PIN(GPIOM, 11) // PM.11
  #define USB_GPIO_DP                   GPIO_PIN(GPIOM, 12) // PM.12
#endif
#define USB_GPIO_AF                     GPIO_AF10

// LCD
#define LCD_RCC_AHB1Periph              LL_AHB1_GRP1_PERIPH_DMA2D
#define LCD_RCC_APB1Periph              0
#define LCD_RCC_APB2Periph              LL_APB2_GRP1_PERIPH_LTDC
#define LTDC_IRQ_PRIO                   4
#define DMA_SCREEN_IRQ_PRIO             6

// Backlight
#define BACKLIGHT_GPIO                  GPIO_PIN(GPIOF, 8) //tim13_ch1
#define BACKLIGHT_TIMER                 TIM13
#define BACKLIGHT_TIMER_CHANNEL			LL_TIM_CHANNEL_CH1
#define BACKLIGHT_GPIO_AF               GPIO_AF9
#define BACKLIGHT_TIMER_FREQ            (PERI1_FREQUENCY * TIMER_MULT_APB1)

// Storage
#define STORAGE_USE_SDIO

#define SD_SDIO                        SDMMC2
#define SD_SDIO_PIN_D0                 GPIO_PIN(GPIOB, 14)
#define SD_SDIO_AF_D0                  GPIO_AF9
#define SD_SDIO_PIN_D1                 GPIO_PIN(GPIOB, 15)
#define SD_SDIO_AF_D1                  GPIO_AF9
#define SD_SDIO_PIN_D2                 GPIO_PIN(GPIOG, 11)
#define SD_SDIO_AF_D2                  GPIO_AF10
#define SD_SDIO_PIN_D3                 GPIO_PIN(GPIOG, 12)
#define SD_SDIO_AF_D3                  GPIO_AF10
#define SD_SDIO_PIN_CLK                GPIO_PIN(GPIOC, 1)
#define SD_SDIO_AF_CLK                 GPIO_AF9
#define SD_SDIO_PIN_CMD                GPIO_PIN(GPIOD, 7)
#define SD_SDIO_AF_CMD                 GPIO_AF11
#define SD_SDIO_TRANSFER_CLK_DIV            4

#define SD2_PRESENT_GPIO                GPIO_PIN(GPIOF, 6) 
#define SD2_SDIO                        SDMMC1
#define SD2_SDIO_PIN_D0                 GPIO_PIN(GPIOC, 8)
#define SD2_SDIO_AF_D0                  GPIO_AF11
#define SD2_SDIO_PIN_D1                 GPIO_PIN(GPIOC, 9)
#define SD2_SDIO_AF_D1                  GPIO_AF11
#define SD2_SDIO_PIN_D2                 GPIO_PIN(GPIOC, 10)
#define SD2_SDIO_AF_D2                  GPIO_AF12
#define SD2_SDIO_PIN_D3                 GPIO_PIN(GPIOC, 11)
#define SD2_SDIO_AF_D3                  GPIO_AF11
#define SD2_SDIO_PIN_CLK                GPIO_PIN(GPIOC, 12)
#define SD2_SDIO_AF_CLK                 GPIO_AF11
#define SD2_SDIO_PIN_CMD                GPIO_PIN(GPIOD, 2)
#define SD2_SDIO_AF_CMD                 GPIO_AF11
#define SD2_SDIO_TRANSFER_CLK_DIV       4
// I2C Bus
#define I2C_B1                          I2C1
#define I2C_B1_SDA_GPIO                 GPIO_PIN(GPIOB, 9)  // PB.09
#define I2C_B1_SCL_GPIO                 GPIO_PIN(GPIOB, 8)  // PB.08
#define I2C_B1_GPIO_AF                  LL_GPIO_AF_4
#define I2C_B1_CLK_RATE                 400000

// I2C Bus
#define I2C_B2                          I2C2
#define I2C_B2_SDA_GPIO                 GPIO_PIN(GPIOF, 0)  // PF.00
#define I2C_B2_SCL_GPIO                 GPIO_PIN(GPIOF, 1)  // PF.01
#define I2C_B2_GPIO_AF                  LL_GPIO_AF_4
#define I2C_B2_CLK_RATE                 400000

// AUDIO
#define AUDIO_SPI                       SPI2
#define I2S_DMA                   	    GPDMA1
#define I2S_DMA_Stream            	    LL_DMA_CHANNEL_2
#define I2S_DMA_Stream_Request    	    LL_GPDMA1_REQUEST_SPI2_TX
#define I2S_DMA_Stream_IRQn       	    GPDMA1_Channel2_IRQn
#define I2S_DMA_Stream_IRQHandler 	    GPDMA1_Channel2_IRQHandler
#define AUDIO_I2C_BUS                   I2C_Bus_2

// Touch
#define TOUCH_I2C_BUS                   I2C_Bus_1
#define TOUCH_INT_GPIO                  GPIO_PIN(GPIOF, 3) // PF.03
#define TOUCH_RST_GPIO                  GPIO_PIN(GPIOF, 2)  // PF.02
// TOUCH_INT_EXTI IRQ
#if !defined(USE_EXTI3_IRQ)
  #define USE_EXTI3_IRQ
  #define EXTI3_IRQ_Priority          5
#endif
// Keys
#define KEYS_GPIO_REG_PAGEDN          GPIOG
#define KEYS_GPIO_PIN_PAGEDN          LL_GPIO_PIN_3  
#define KEYS_GPIO_REG_PAGEUP          GPION
#define KEYS_GPIO_PIN_PAGEUP          LL_GPIO_PIN_12  
#define KEYS_GPIO_REG_SYS             GPIOB
#define KEYS_GPIO_PIN_SYS             LL_GPIO_PIN_3  
#define KEYS_GPIO_REG_ENTER           GPION
#define KEYS_GPIO_PIN_ENTER           LL_GPIO_PIN_7 
#define KEYS_GPIO_REG_MDL             GPIOD
#define KEYS_GPIO_PIN_MDL             LL_GPIO_PIN_6 
#define KEYS_GPIO_REG_EXIT            GPIOE
#define KEYS_GPIO_PIN_EXIT            LL_GPIO_PIN_3 
#define KEYS_GPIO_REG_TELE            GPIOG
#define KEYS_GPIO_PIN_TELE            LL_GPIO_PIN_15  
// Trims
// All six trims are read from the H562 over USART1.  The empty GPIO macros
// are placeholders for the hardware definition generator so it reports six
// trims; key_driver.cpp overrides the generated GPIO trim reader.
#define TRIMS_GPIO_REG_LHL
#define TRIMS_GPIO_PIN_LHL

#define TRIMS_GPIO_REG_LHR
#define TRIMS_GPIO_PIN_LHR

#define TRIMS_GPIO_REG_LVD
#define TRIMS_GPIO_PIN_LVD

#define TRIMS_GPIO_REG_LVU
#define TRIMS_GPIO_PIN_LVU

#define TRIMS_GPIO_REG_RHL
#define TRIMS_GPIO_PIN_RHL

#define TRIMS_GPIO_REG_RHR
#define TRIMS_GPIO_PIN_RHR

#define TRIMS_GPIO_REG_RVD
#define TRIMS_GPIO_PIN_RVD

#define TRIMS_GPIO_REG_RVU
#define TRIMS_GPIO_PIN_RVU

#define TRIMS_GPIO_REG_LSD
#define TRIMS_GPIO_PIN_LSD

#define TRIMS_GPIO_REG_LSU
#define TRIMS_GPIO_PIN_LSU

#define TRIMS_GPIO_REG_RSD             
#define TRIMS_GPIO_PIN_RSD 

#define TRIMS_GPIO_REG_RSU              
#define TRIMS_GPIO_PIN_RSU 

// function switches
//SW1
#define SWITCHES_GPIO_REG_K
#define SWITCHES_GPIO_PIN_K           0
#define SWITCHES_K_CFS_IDX            0
#define FUNCTION_SWITCH_1             SK
//SW2
#define SWITCHES_GPIO_REG_L
#define SWITCHES_GPIO_PIN_L           1
#define SWITCHES_L_CFS_IDX            1
#define FUNCTION_SWITCH_2             SL
//SW3
#define SWITCHES_GPIO_REG_M
#define SWITCHES_GPIO_PIN_M           2
#define SWITCHES_M_CFS_IDX            2
#define FUNCTION_SWITCH_3             SM
//SW4
#define SWITCHES_GPIO_REG_N
#define SWITCHES_GPIO_PIN_N           3
#define SWITCHES_N_CFS_IDX            3
#define FUNCTION_SWITCH_4             SN
//SW5
#define SWITCHES_GPIO_REG_O
#define SWITCHES_GPIO_PIN_O           4
#define SWITCHES_O_CFS_IDX            4
#define FUNCTION_SWITCH_5             SO
//SW6
#define SWITCHES_GPIO_REG_P
#define SWITCHES_GPIO_PIN_P           5
#define SWITCHES_P_CFS_IDX            5
#define FUNCTION_SWITCH_6             SP

// // Extender Switches
#define SWITCHES_A_3POS
#define SWITCHES_B_3POS
#define SWITCHES_C_3POS
#define SWITCHES_D_3POS
#define SWITCHES_E_3POS
#define SWITCHES_F_3POS
#define SWITCHES_G_3POS
#define SWITCHES_H_3POS
#define SWITCHES_I_3POS
#define SWITCHES_J_3POS


#define HAPTIC_PWM
#define HAPTIC_GPIO                     GPIO_PIN(GPIOE, 11) // TIM1_CH2
#define HAPTIC_GPIO_TIMER               TIM1
#define HAPTIC_TIMER_CHANNEL			      LL_TIM_CHANNEL_CH2
#define HAPTIC_GPIO_AF                  GPIO_AF1
#define HAPTIC_TIMER_OUTPUT_ENABLE      TIM_CCER_CC2E | TIM_CCER_CC2NE;
#define HAPTIC_TIMER_MODE               TIM_CCMR2_OC2M_1 | TIM_CCMR2_OC2M_2 | TIM_CCMR2_OC2PE
#define HAPTIC_TIMER_COMPARE_VALUE      HAPTIC_GPIO_TIMER->CCR2

#define HAPTIC_R_GPIO                     GPIO_PIN(GPIOC, 2) // TIM1_CH1
#define HAPTIC_R_GPIO_TIMER               TIM1
#define HAPTIC_R_TIMER_CHANNEL			        LL_TIM_CHANNEL_CH1
#define HAPTIC_R_GPIO_AF                 GPIO_AF1

#define HAPTIC_L_GPIO                     GPIO_PIN(GPIOE, 13) // TIM1_CH3
#define HAPTIC_L_GPIO_TIMER               TIM1
#define HAPTIC_L_TIMER_CHANNEL			        LL_TIM_CHANNEL_CH3
#define HAPTIC_L_GPIO_AF                   GPIO_AF1
// LED Strip
#define LED_STRIP_LENGTH                  36  // 6POS + 2 rings of 10
#define BLING_LED_STRIP_START             6
#define BLING_LED_STRIP_LENGTH            30
#define CFS_LED_STRIP_START               0
#define CFS_LED_STRIP_LENGTH              6
#define CFS_LEDS_PER_SWITCH               1
#define LED_STRIP_GPIO                    GPIO_PIN(GPIOB, 6)  // PB.06 / TIM4_CH1
#define LED_STRIP_GPIO_AF                 LL_GPIO_AF_2        
#define LED_STRIP_TIMER                   TIM4
#define LED_STRIP_TIMER_FREQ              (PERI1_FREQUENCY * TIMER_MULT_APB1)
#define LED_STRIP_TIMER_CHANNEL           LL_TIM_CHANNEL_CH1
#define LED_STRIP_TIMER_DMA               GPDMA1
// The WS2812 driver writes CCR1 on each TIM4 update event.
#define LED_STRIP_TIMER_DMA_CHANNEL       LL_GPDMA1_REQUEST_TIM4_UP
#define LED_STRIP_TIMER_DMA_STREAM        LL_DMA_CHANNEL_3
#define LED_STRIP_TIMER_DMA_IRQn          GPDMA1_Channel3_IRQn
#define LED_STRIP_TIMER_DMA_IRQHandler    GPDMA1_Channel3_IRQHandler
#define LED_STRIP_REFRESH_PERIOD          50 //ms


#define STATUS_LEDS
#define GPIO_LED_GPIO_ON                  gpio_set
#define GPIO_LED_GPIO_OFF                 gpio_clear
#define LED_RED_GPIO                      GPIO_PIN(GPIOM, 2)  
#define LED_GREEN_GPIO                    GPIO_PIN(GPIOM, 1)  
#define LED_BLUE_GPIO                     GPIO_PIN(GPIOM, 3)  


#define INTMODULE_PWR_GPIO                GPIO_PIN(GPIOM, 13) 
#define INTMODULE_BOOTCMD_GPIO            GPIO_PIN(GPIOE, 4)  
#define INTMODULE_BOOTCMD_DEFAULT         0
#define INTMODULE_TX_GPIO                 GPIO_PIN(GPIOD, 5)
#define INTMODULE_RX_GPIO                 GPIO_PIN(GPIOA,  3)
#define INTMODULE_USART                   USART2
#define INTMODULE_GPIO_AF                 LL_GPIO_AF_7
#define INTMODULE_USART_IRQn              USART2_IRQn
#define INTMODULE_USART_IRQHandler        USART2_IRQHandler
#define INTMODULE_DMA                     GPDMA1
#define INTMODULE_DMA_STREAM              LL_DMA_CHANNEL_4
#define INTMODULE_DMA_STREAM_IRQ          GPDMA1_Channel4_IRQn
#define INTMODULE_DMA_FLAG_TC             DMA_FLAG_TCIF1
#define INTMODULE_DMA_CHANNEL             LL_GPDMA1_REQUEST_USART2_TX
#define INTMODULE_RX_DMA                  GPDMA1
#define INTMODULE_RX_DMA_STREAM           LL_DMA_CHANNEL_5
#define INTMODULE_RX_DMA_CHANNEL          LL_GPDMA1_REQUEST_USART2_RX
#define INTMODULE_RX_DMA_Stream_IRQn      GPDMA1_Channel5_IRQn
#define INTMODULE_RX_DMA_Stream_IRQHandler GPDMA1_Channel5_IRQHandler

// External Module
#define EXTMODULE
#define EXTMODULE_PULSES
#define EXTMODULE_PWR_GPIO              GPIO_PIN(GPIOE, 15) 
#define EXTMODULE_TX_GPIO               GPIO_PIN(GPIOD, 1) 
#define EXTMODULE_RX_GPIO               GPIO_PIN(GPIOD, 0)
#define EXTMODULE_TX_GPIO_AF            LL_GPIO_AF_8 
#define EXTMODULE_TIMER                 TIM5
#define EXTMODULE_TIMER_32BITS
#define EXTMODULE_TIMER_Channel         LL_TIM_CHANNEL_CH3
#define EXTMODULE_TIMER_IRQn            TIM5_IRQn
#define EXTMODULE_TIMER_IRQHandler      TIM5_IRQHandler
#define EXTMODULE_TIMER_FREQ            (PERI2_FREQUENCY * TIMER_MULT_APB2)
#define EXTMODULE_TIMER_TX_GPIO_AF      LL_GPIO_AF_2

//USART
#define EXTMODULE_USART                    UART4
#define EXTMODULE_USART_TX_DMA             GPDMA1
#define EXTMODULE_USART_TX_DMA_CHANNEL     LL_GPDMA1_REQUEST_UART4_TX
#define EXTMODULE_USART_TX_DMA_STREAM      LL_DMA_CHANNEL_8
#define EXTMODULE_USART_RX_DMA_CHANNEL     LL_GPDMA1_REQUEST_UART4_RX
#define EXTMODULE_USART_RX_DMA_STREAM      LL_DMA_CHANNEL_9
#define EXTMODULE_USART_IRQHandler         UART4_IRQHandler
#define EXTMODULE_USART_IRQn               UART4_IRQn

//TIMER
#define EXTMODULE_TIMER_DMA_CHANNEL        LL_GPDMA1_REQUEST_TIM5_UP
#define EXTMODULE_TIMER_DMA                GPDMA1
#define EXTMODULE_TIMER_DMA_STREAM         LL_DMA_CHANNEL_10
#define EXTMODULE_TIMER_DMA_STREAM_IRQn    GPDMA1_Channel10_IRQn
#define EXTMODULE_TIMER_DMA_IRQHandler     GPDMA1_Channel10_IRQHandler

// S.Port update connector
#define HAS_SPORT_UPDATE_CONNECTOR()    (false)

// Telemetry
#define TELEMETRY_SET_INPUT             0
#define TELEMETRY_TX_GPIO               GPIO_PIN(GPIOB, 7)
#define TELEMETRY_RX_GPIO               GPIO_UNDEF
#define TELEMETRY_USART                 UART5
#define TELEMETRY_USART_IRQn            UART5_IRQn
#define TELEMETRY_DMA                   GPDMA1
#define TELEMETRY_DMA_Stream_TX         LL_DMA_CHANNEL_6
#define TELEMETRY_DMA_Channel_TX        LL_GPDMA1_REQUEST_UART5_TX
#define TELEMETRY_DMA_TX_Stream_IRQ     GPDMA1_Channel6_IRQn
#define TELEMETRY_DMA_TX_IRQHandler     GPDMA1_Channel6_IRQHandler
#define TELEMETRY_DMA_Stream_RX         LL_DMA_CHANNEL_7
#define TELEMETRY_DMA_Channel_RX        LL_GPDMA1_REQUEST_UART5_RX
#define TELEMETRY_USART_IRQHandler      UART5_IRQHandler

// Software IRQ (Prio 5 -> FreeRTOS compatible)
#define TELEMETRY_USE_CUSTOM_EXTI
// STM32H7RS only exposes EXTI IRQs 0..15 (plus line 77 for DTS), not the
// H7 ETH_WKUP line 86.  Use an otherwise unused software EXTI line as the
// telemetry frame interrupt source.
#define CUSTOM_EXTI_IRQ_NAME EXTI15_IRQ
#define EXTI15_IRQ_Priority 5
#define CUSTOM_EXTI_IRQ_LINE 15
#define TELEMETRY_RX_FRAME_EXTI_LINE CUSTOM_EXTI_IRQ_LINE

// IMU
#define IMU_I2C_BUS                     I2C_Bus_1
#define IMU_I2C_ADDRESS                 0x6A
#define IMU_INT_GPIO	                GPIO_PIN(GPIOF, 4) 
// IMU_INT_EXTI IRQ
#if !defined(USE_EXTI4_IRQ)
  #define USE_EXTI4_IRQ
  #define EXTI4_IRQ_Priority       6
#endif

// Trainer Port
#define TRAINER_RCC_AHB1Periph          (LL_AHB1_GRP1_PERIPH_GPIOE)

#define TRAINER_IN_GPIO                 GPIO_PIN(GPIOE, 6) // PE.06
#define TRAINER_IN_TIMER_Channel        LL_TIM_CHANNEL_CH2

#define TRAINER_OUT_GPIO                GPIO_PIN(GPIOE, 5) // PE.05
#define TRAINER_OUT_TIMER_Channel       LL_TIM_CHANNEL_CH1

#define TRAINER_TIMER                   TIM15
#define TRAINER_TIMER_IRQn              TIM15_IRQn
#define TRAINER_TIMER_IRQHandler        TIM15_IRQHandler
#define TRAINER_GPIO_AF                 LL_GPIO_AF_4
#define TRAINER_TIMER_FREQ              (PERI2_FREQUENCY * TIMER_MULT_APB2)

// PC13 is in the RTC/backup domain on H7RS.  Configuring it as a GPIO
// disturbs the RTC/VBAT ADC path on GX32.  Trainer jack detection is
// therefore not used; trainer modes remain selectable via the model menu.
// #define TRAINER_DETECT_GPIO          GPIO_PIN(GPIOC, 13)
// #define TRAINER_DETECT_GPIO_MODE     GPIO_IN

//ROTARY emulation for trims as buttons
#define ROTARY_ENCODER_NAVIGATION
// Rotary Encoder
#define ROTARY_ENCODER_GPIO           GPIOE
#define ROTARY_ENCODER_GPIO_PIN_A       LL_GPIO_PIN_8
#define ROTARY_ENCODER_GPIO_PIN_B       LL_GPIO_PIN_10
#define ROTARY_ENCODER_POSITION()  (((ROTARY_ENCODER_GPIO->IDR >> 8) & 0x01) | \
                                      ((ROTARY_ENCODER_GPIO->IDR >> 9) & 0x02))
#define ROTARY_ENCODER_EXTI_LINE1       LL_EXTI_LINE_8
#define ROTARY_ENCODER_EXTI_LINE2       LL_EXTI_LINE_10

#if !defined(USE_EXTI8_IRQ)
  #define USE_EXTI8_IRQ
  #define EXTI8_IRQ_Priority   5
#endif
#if !defined(USE_EXTI10_IRQ)
  #define USE_EXTI10_IRQ
  #define EXTI10_IRQ_Priority    5
#endif
#define ROTARY_ENCODER_EXTI_PORT        LL_SBS_EXTI_PORTE
#define ROTARY_ENCODER_EXTI_SYS_LINE1   LL_SBS_EXTI_LINE8
#define ROTARY_ENCODER_EXTI_SYS_LINE2   LL_SBS_EXTI_LINE10
#define ROTARY_ENCODER_TIMER            TIM17
#define ROTARY_ENCODER_TIMER_IRQn       TIM17_IRQn
#define ROTARY_ENCODER_TIMER_IRQHandler TIM17_IRQHandler 

// Millisecond timer
#define MS_TIMER                        TIM14
#define MS_TIMER_IRQn                   TIM14_IRQn
#define MS_TIMER_IRQHandler             TIM14_IRQHandler

// Mixer scheduler timer
#define MIXER_SCHEDULER_TIMER                TIM12
#define MIXER_SCHEDULER_TIMER_FREQ           (PERI1_FREQUENCY * TIMER_MULT_APB1)
#define MIXER_SCHEDULER_TIMER_IRQn           TIM12_IRQn
#define MIXER_SCHEDULER_TIMER_IRQHandler     TIM12_IRQHandler

#define LCD_W                           800
#define LCD_H                           480

#define LCD_PHYS_W                      800
#define LCD_PHYS_H                      480

#define LCD_DEPTH                       16

#endif // _HAL_H_
