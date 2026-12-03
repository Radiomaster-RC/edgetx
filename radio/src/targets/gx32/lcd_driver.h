
#pragma once

#include "stm32_hal.h"
#include "lcd.h"

#include "stm32_hal_ll.h"

#define LCD_ERROR_NONE               0
#define LCD_ERROR_WRONG_PARAM       -1
#define LCD_ERROR_PERIPH_FAILURE    -2
#define LCD_ERROR_UNKNOWN_COMPONENT -3
#define LCD_ERROR_COMPONENT_FAILURE -4
#define LCD_ERROR_BUS_FAILURE       -5

#define LCD_PIXEL_FORMAT_ARGB8888        0x00000000U   /*!< ARGB8888 LTDC pixel format */
#define LCD_PIXEL_FORMAT_RGB888          0x00000001U   /*!< RGB888 LTDC pixel format   */
#define LCD_PIXEL_FORMAT_RGB565          0x00000002U   /*!< RGB565 LTDC pixel format   */
#define LCD_PIXEL_FORMAT_ARGB1555        0x00000003U   /*!< ARGB1555 LTDC pixel format */
#define LCD_PIXEL_FORMAT_ARGB4444        0x00000004U   /*!< ARGB4444 LTDC pixel format */
#define LCD_PIXEL_FORMAT_L8              0x00000005U   /*!< L8 LTDC pixel format       */
#define LCD_PIXEL_FORMAT_AL44            0x00000006U   /*!< AL44 LTDC pixel format     */
#define LCD_PIXEL_FORMAT_AL88            0x00000007U   /*!< AL88 LTDC pixel format     */

#define OTM8009A_FORMAT_RGB888    ((uint32_t)0x00) /* Pixel format chosen is RGB888 : 24 bpp */
#define OTM8009A_FORMAT_RBG565    ((uint32_t)0x02) /* Pixel format chosen is RGB565 : 16 bpp */

/**
  * @brief  RK050HR18 Timing
  */
#define  RK050HR18_HSYNC            ((uint16_t)4)   /* Horizontal synchronization */
#define  RK050HR18_HBP              ((uint16_t)16)   /* Horizontal back porch      */
#define  RK050HR18_HFP              ((uint16_t)16)   /* Horizontal front porch     */
#define  RK050HR18_VSYNC            ((uint16_t)4)   /* Vertical synchronization   */
#define  RK050HR18_VBP              ((uint16_t)8)   /* Vertical back porch        */
#define  RK050HR18_VFP              ((uint16_t)8)   /* Vertical front porch       */


/* Landscape orientation choice of LCD screen */
#define LCD_ORIENTATION_LANDSCAPE        0x01U

/* Display resolution */
#define LCD_DEFAULT_WIDTH                800
#define LCD_DEFAULT_HEIGHT               480

/* LCD display enable pin */
#define LCD_DISP_EN_PIN                       GPIO_PIN_4
#define LCD_DISP_EN_GPIO_PORT                 GPIOD
#define LCD_DISP_EN_GPIO_CLK_ENABLE()         __HAL_RCC_GPIOD_CLK_ENABLE()
#define LCD_DISP_EN_GPIO_CLK_DISABLE()        __HAL_RCC_GPIOD_CLK_DISABLE()


/* LCD Brightness default value */
#define LCD_BRIGHTNESS_DEFAULT_VALUE   50U

/*LCD LPTimer brightness control parameters */
typedef void (*lcdSpiInitFucPtr)(void);
typedef unsigned int  LcdReadIDFucPtr( void );

extern lcdSpiInitFucPtr lcdInitFunction;
extern lcdSpiInitFucPtr lcdOffFunction;
extern lcdSpiInitFucPtr lcdOnFunction;
