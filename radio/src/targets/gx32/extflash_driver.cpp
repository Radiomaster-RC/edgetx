#include "extflash_driver.h"
#include "stm32_xspi_nor_w35t51nwtbie.h"
#include "stm32h7rsxx_hal_xspi.h"
#include "board.h"

#define XSPI_NOR_PAGE_SIZE 256
#define XSPI_NOR_SECTOR_SIZE (64 * 1024)


static XSPI_HandleTypeDef hxspi_nor;

static const stm32_xspi_nor_t xspi_dev = {
  .flash_size = 32 * 1024 * 1024,
  .page_size = XSPI_NOR_PAGE_SIZE,
  .data_mode = XSPI_OCTO_MODE,
  .data_rate = XSPI_DTR_TRANSFER,
  .hxspi = &hxspi_nor, 
};

/**
 * @brief  Initializes the XSPI MSP.
 * @retval None
 */
static void XSPI_NOR_MspInit()
{

RCC_OscInitTypeDef RCC_OscInitStruct = {0};
HAL_PWREx_ConfigSupply(PWR_DIRECT_SMPS_SUPPLY);
  /* Enable the SBS Clock */
  __HAL_RCC_SBS_CLK_ENABLE();

  /* Enable the XSPIM_P2 interface */
  HAL_PWREx_EnableXSPIM2();

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_CSI;
  RCC_OscInitStruct.CSIState = RCC_CSI_ON;
  HAL_RCC_OscConfig(&RCC_OscInitStruct);

  /* Configure the compensation cell */
  HAL_SBS_ConfigCompensationCell(SBS_IO_XSPI2_CELL, SBS_IO_CELL_CODE, 0U, 0U);
  /* Enable compensation cell */
  HAL_SBS_EnableCompensationCell(SBS_IO_XSPI2_CELL);
  /* wait ready before enabled IO */
  while(HAL_SBS_GetCompensationCellReadyStatus(SBS_IO_XSPI2_CELL_READY) != 1U);

  /* SBS: Enable HSLV on XSPI2 */
  HAL_SBS_EnableIOSpeedOptimize(SBS_IO_XSPI2_HSLV);

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the peripherals clock
  */
    PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_XSPI2;
    PeriphClkInit.Xspi2ClockSelection = RCC_XSPI2CLKSOURCE_PLL2T;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
    {
    //   Error_Handler();
    }

    /* XSPI2 clock enable */
      __HAL_RCC_XSPIM_CLK_ENABLE();
    __HAL_RCC_XSPI2_CLK_ENABLE();

    __HAL_RCC_GPION_CLK_ENABLE();
    /**XSPI2 GPIO Configuration
    PN1     ------> XSPIM_P2_NCS1
    PN3     ------> XSPIM_P2_IO1
    PN0     ------> XSPIM_P2_DQS0
    PN11     ------> XSPIM_P2_IO7
    PN10     ------> XSPIM_P2_IO6
    PN9     ------> XSPIM_P2_IO5
    PN2     ------> XSPIM_P2_IO0
    PN6     ------> XSPIM_P2_CLK
    PN8     ------> XSPIM_P2_IO4
    PN4     ------> XSPIM_P2_IO2
    PN5     ------> XSPIM_P2_IO3
    */
    GPIO_InitStruct.Pin = GPIO_PIN_1|GPIO_PIN_3|GPIO_PIN_0|GPIO_PIN_11
                          |GPIO_PIN_10|GPIO_PIN_9|GPIO_PIN_2|GPIO_PIN_6
                          |GPIO_PIN_8|GPIO_PIN_4|GPIO_PIN_5;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF9_XSPIM_P2;
    HAL_GPIO_Init(GPION, &GPIO_InitStruct);
}

static void ExtFLASH_InitHALStruct()
{
  hxspi_nor.Instance = XSPI2;
  hxspi_nor.Init.FifoThresholdByte = 4;
  hxspi_nor.Init.MemoryMode = HAL_XSPI_SINGLE_MEM;
  hxspi_nor.Init.MemoryType = HAL_XSPI_MEMTYPE_MICRON;
  hxspi_nor.Init.MemorySize = HAL_XSPI_SIZE_32GB;
  hxspi_nor.Init.ChipSelectHighTimeCycle = 2;
  hxspi_nor.Init.FreeRunningClock = HAL_XSPI_FREERUNCLK_DISABLE;
  hxspi_nor.Init.ClockMode = HAL_XSPI_CLOCK_MODE_0;
  hxspi_nor.Init.WrapSize = HAL_XSPI_WRAP_NOT_SUPPORTED;
  hxspi_nor.Init.ClockPrescaler = 0;
  hxspi_nor.Init.SampleShifting = HAL_XSPI_SAMPLE_SHIFT_NONE;
  hxspi_nor.Init.DelayHoldQuarterCycle = HAL_XSPI_DHQC_ENABLE;
  hxspi_nor.Init.ChipSelectBoundary = HAL_XSPI_BONDARYOF_NONE;
  hxspi_nor.Init.MaxTran = 0;
  hxspi_nor.Init.Refresh = 0;
  hxspi_nor.Init.MemorySelect = HAL_XSPI_CSSEL_NCS1;
}

void MX_XSPI2_Init(void)
{
  XSPIM_CfgTypeDef sXspiManagerCfg = {0};
    ExtFLASH_InitHALStruct();

  HAL_XSPI_Init(&hxspi_nor);

  sXspiManagerCfg.nCSOverride = HAL_XSPI_CSSEL_OVR_NCS1;
  sXspiManagerCfg.IOPort = HAL_XSPIM_IOPORT_2;
  HAL_XSPIM_Config(&hxspi_nor, &sXspiManagerCfg, HAL_XSPI_TIMEOUT_DEFAULT_VALUE);


}


int32_t EXTMEM_Flash_Probe(void)
{
    uint8_t device_id[3];
    int retr = 0;

    if (W35T51NWTBIE_OK != W35T51NWTBIE_ReadID(&hxspi_nor, W35T51NWTBIE_SPI_MODE, W35T51NWTBIE_STR_TRANSFER, device_id,
                                               W35T51NWTBIE_3BYTES_SIZE))
    {
        return -1;
    }
    else
    {
        // EXTMEM_LOG("Read Flash ID success:0x%.2x 0x%.2x 0x%.2x\r\n", device_id[0], device_id[1], device_id[2]);

        /* stage 1. enter octal mode and set flash register max speed and other configs */
        retr = W35T51NWTBIE_EnterOctal_DTR_Mode(&hxspi_nor);
        if (retr != W35T51NWTBIE_OK)
        {
            return -1;
        }

        if (HAL_XSPI_DeInit(&hxspi_nor) != HAL_OK)
        {
            return -1;
        }

        /* stage 2. reinit and use new configs to achieve maxim speed */
        // EXTMEM_LOG("Reconfigure Flash clock\r\n");
        MX_XSPI2_Init();

        if (W35T51NWTBIE_OK != W35T51NWTBIE_ReadID(&hxspi_nor, W35T51NWTBIE_OPI_MODE, W35T51NWTBIE_DTR_TRANSFER, device_id,
                                                   W35T51NWTBIE_4BYTES_SIZE))
        {
            return -1;
        }

            // EXTMEM_LOG("Flash Re-Enter Octal DTR and Read ID success:%.2x %.2x %.2x\r\n", device_id[0], device_id[1],
                //    device_id[2]);
            return 0;
    }
}



/**
 * @brief  Initializes the XSPI interface.
 * @retval BSP status
 */
int32_t ExtFLASH_Init()
{
  // init pins
  XSPI_NOR_MspInit();
    MX_XSPI2_Init();
  // init HAL hxspi_nur
  if (EXTMEM_Flash_Probe() != 0) {
    return BSP_ERROR_PERIPH_FAILURE;
  }



  if (stm32_xspi_nor_memory_mapped(&xspi_dev) != 0) {
    return BSP_ERROR_PERIPH_FAILURE;
  }

  /* Return BSP status */
  return BSP_ERROR_NONE;
}

void ExtFLASH_InitRuntime()
{
  // init HAL hxspi_nur
  ExtFLASH_InitHALStruct();
  hxspi_nor.State = HAL_XSPI_STATE_BUSY_MEM_MAPPED;
  hxspi_nor.Timeout = 5000;
}

//
// ETX HAL flash interface
//

static uint32_t extflash_get_size_kb()
{
  return xspi_dev.flash_size / 1024;
}

static uint32_t extflash_get_sector(uint32_t address)
{
  address -= XSPI2_BASE;
  return address / XSPI_NOR_SECTOR_SIZE;
}

static uint32_t extflash_sector_start(uint32_t address)
{
  address -= XSPI2_BASE;
  return address & ~(XSPI_NOR_SECTOR_SIZE - 1);
}

static uint32_t extflash_get_sector_size(uint32_t sector)
{
  (void)sector;
  return XSPI_NOR_SECTOR_SIZE;
}

static int extflash_erase_sector(uint32_t address)
{
  address = extflash_sector_start(address);

  // The bootloader starts in memory-mapped mode.  Erase/program commands
  // need the XSPI controller back in command mode; restore memory mapping
  // afterwards because CURRENT.UF2 is read directly from the mapped flash.
  if (hxspi_nor.State == HAL_XSPI_STATE_BUSY_MEM_MAPPED) {
    if (HAL_XSPI_Abort(&hxspi_nor) != HAL_OK) return -1;
  }

  if (stm32_xspi_nor_erase_sector(&xspi_dev, address) != 0) {
    return -1;
  }

  return stm32_xspi_nor_memory_mapped(&xspi_dev) == 0 ? 0 : -1;
}

static int extflash_program(uint32_t address, void* data, uint32_t len)
{
  address -= XSPI2_BASE;

  if (hxspi_nor.State == HAL_XSPI_STATE_BUSY_MEM_MAPPED) {
    if (HAL_XSPI_Abort(&hxspi_nor) != HAL_OK) return -1;
  }

  while (len > 0) {
    uint32_t size = (len > XSPI_NOR_PAGE_SIZE) ? XSPI_NOR_PAGE_SIZE : len;
    if (stm32_xspi_nor_program(&xspi_dev, address, data, size) != 0) {
      return -1;
    }
    len -= size;
    address += size;
    data = (uint8_t*)data + size;
  }

  return stm32_xspi_nor_memory_mapped(&xspi_dev) == 0 ? 0 : -1;
}

static int extflash_read(uint32_t address, void* data, uint32_t len)
{
  address -= XSPI2_BASE;
  if (stm32_xspi_nor_read(&xspi_dev, address, data, len) != 0) {
    return -1;
  }

  return 0;
}

const etx_flash_driver_t extflash_driver = {
  .get_size_kb = extflash_get_size_kb,
  .get_sector = extflash_get_sector,
  .get_sector_size = extflash_get_sector_size,
  .erase_sector = extflash_erase_sector,
  .program = extflash_program,
  .read = extflash_read,
};

#if defined(BOOT)
//
// USB DFU interface
//
#include "usbd_dfu.h"

#define MEDIA_DESC_STR "@External Flash   /0x70000000/1024*032Kg"

static uint16_t extflash_dfu_init()
{
  return USBD_OK;
}

static uint16_t extflash_dfu_deinit()
{
  return USBD_OK;
}

static uint16_t extflash_dfu_erase(uint32_t address)
{
  if (extflash_erase_sector(address) < 0) {
    return USBD_FAIL;
  }
  return USBD_OK;
}

static uint16_t extflash_dfu_write(uint8_t* src, uint8_t* dest, uint32_t len)
{
  if (extflash_program((intptr_t)dest, (void*)src, len) < 0) {
    return USBD_FAIL;
  }
  return USBD_OK;
}

static uint8_t* extflash_dfu_read(uint8_t* src, uint8_t* dest, uint32_t len)
{
  if (extflash_read((intptr_t)src, (void*)dest, len) < 0) {
    return nullptr;
  }
  return dest;
}

static uint16_t extflash_dfu_get_status(uint32_t address, uint8_t cmd, uint8_t *buffer)
{
  switch (cmd) {
    case DFU_MEDIA_PROGRAM:
      buffer[1] = 1;
      buffer[2] = 0;
      buffer[3] = 0;
      break;

    case DFU_MEDIA_ERASE:
    default:
      buffer[1] = 20;
      buffer[2] = 0;
      buffer[3] = 0;
      break;
  }

  return USBD_OK;
}

const USBD_DFU_MediaTypeDef _extflash_dfu_media = {
  .pStrDesc = (uint8_t*)MEDIA_DESC_STR,
  .Init = extflash_dfu_init,
  .DeInit = extflash_dfu_deinit,
  .Erase = extflash_dfu_erase,
  .Write = extflash_dfu_write,
  .Read = extflash_dfu_read,
  .GetStatus = extflash_dfu_get_status,
};

const void* extflash_dfu_media = &_extflash_dfu_media;

#endif // BOOT
