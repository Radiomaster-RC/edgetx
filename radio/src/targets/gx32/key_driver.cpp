#include "hal/key_driver.h"

#include "bsp_io.h"
#include "stm32_hal_ll.h"
#include "stm32_gpio_driver.h"
#include "stm32_i2c_driver.h"

#include "hal.h"
#include "delays_driver.h"
#include "keys.h"
#include "bsp_io.h"
#include "stm32_keys.inc"

#include "hal/switch_driver.h"

#include "board.h"
#include "slave_h5_common.h"


static const uint8_t _trim_map[] = {
    SLAVE_TRIM_T4_R,  // TR4R
    SLAVE_TRIM_T4_L,  // TR4L
    SLAVE_TRIM_T3_D,  // TR3D
    SLAVE_TRIM_T3_U,  // TR3U
    SLAVE_TRIM_T2_D,  // TR2D
    SLAVE_TRIM_T2_U,  // TR2U
    SLAVE_TRIM_T1_L,  // TR1L
    SLAVE_TRIM_T1_R,  // TR1R
    SLAVE_TRIM_T5_D,  // TR5D
    SLAVE_TRIM_T5_U,  // TR5U
    SLAVE_TRIM_T6_D,  // TR6D
    SLAVE_TRIM_T6_U,  // TR6U
};

uint32_t readTrims()
{
  slave_h5_data_t data;

  if (!slaveH5GetData(&data)) return 0;

  uint32_t result = 0;
  for (uint8_t i = 0; i < sizeof(_trim_map); i++) {
    if (data.trims & (1u << _trim_map[i])) {
      result |= 1u << i;
    }
  }

  return result;
}

