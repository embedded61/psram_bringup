#include "hyperram.h"
#include "logger.h"
#include "main.h"
#include "octospi.h"

extern XSPI_HandleTypeDef hospi1;

typedef struct
{
  uint32_t address_width;
  uint32_t dqs_mode;
  const char *label;
} HyperRAM_IdReadProfile_t;

static uint32_t g_hyperram_profile = 2U;
static uint32_t g_hyperram_dqs_mode = HAL_XSPI_DQS_ENABLE;
static uint32_t g_hyperram_addr_width = HAL_XSPI_ADDRESS_24_BITS;
static uint32_t g_hyperram_force_indirect_dqs_off = 0U;
static uint32_t g_hyperram_swap_addrspace = 0U;

static uint32_t HyperRAM_AddressSpaceMemory(void)
{
  return (g_hyperram_swap_addrspace != 0U) ? HAL_XSPI_REGISTER_ADDRESS_SPACE : HAL_XSPI_MEMORY_ADDRESS_SPACE;
}

static uint32_t HyperRAM_AddressSpaceRegister(void)
{
  return (g_hyperram_swap_addrspace != 0U) ? HAL_XSPI_MEMORY_ADDRESS_SPACE : HAL_XSPI_REGISTER_ADDRESS_SPACE;
}

static void HyperRAM_BusRecover(void)
{
  (void)HAL_XSPI_Abort(&hospi1);

  for (uint32_t i = 0U; i < 32U; i++)
  {
    __IO uint32_t dummy = hospi1.Instance->DR;
    (void)dummy;
  }
}

static HAL_StatusTypeDef HyperRAM_ValidateRange(uint32_t offset, uint32_t len)
{
  if (len == 0U)
  {
    return HAL_OK;
  }

  if (offset >= HYPERRAM_SIZE_BYTES)
  {
    return HAL_ERROR;
  }

  if (len > (HYPERRAM_SIZE_BYTES - offset))
  {
    return HAL_ERROR;
  }

  return HAL_OK;
}

HAL_StatusTypeDef HyperRAM_Reset(void)
{
  (void)HAL_XSPI_Abort(&hospi1);

  __HAL_RCC_OSPI1_FORCE_RESET();
  HAL_Delay(10);
  __HAL_RCC_OSPI1_RELEASE_RESET();
  HAL_Delay(10);

  for (uint32_t i = 0U; i < 32U; i++)
  {
    __IO uint32_t dummy = hospi1.Instance->DR;
    (void)dummy;
  }

  return HAL_OK;
}

void HyperRAM_SetAddressSpaceSwap(uint32_t enabled)
{
  g_hyperram_swap_addrspace = (enabled != 0U) ? 1U : 0U;
}

HAL_StatusTypeDef HyperRAM_ConfigureWithProfile(uint32_t profile)
{
  XSPI_HyperbusCfgTypeDef cfg = {0};
  uint32_t trwr = 4U;
  uint32_t tacc = 6U;
  uint32_t wzl = HAL_XSPI_LATENCY_ON_WRITE;
  uint32_t lm = HAL_XSPI_VARIABLE_LATENCY;
  uint32_t dqs = HAL_XSPI_DQS_ENABLE;

  HAL_Delay(50);
  (void)HAL_XSPI_Abort(&hospi1);

  if (profile == 1U)
  {
    trwr = 6U;
    tacc = 6U;
    wzl = HAL_XSPI_NO_LATENCY_ON_WRITE;
    lm = HAL_XSPI_FIXED_LATENCY;
  }
  else if (profile == 2U)
  {
    trwr = 8U;
    tacc = 7U;
    wzl = HAL_XSPI_LATENCY_ON_WRITE;
    lm = HAL_XSPI_FIXED_LATENCY;
    dqs = HAL_XSPI_DQS_DISABLE;
  }
  else if (profile == 3U)
  {
    trwr = 8U;
    tacc = 7U;
    wzl = HAL_XSPI_LATENCY_ON_WRITE;
    lm = HAL_XSPI_VARIABLE_LATENCY;
    dqs = HAL_XSPI_DQS_DISABLE;
  }

  cfg.RWRecoveryTimeCycle = trwr;
  cfg.AccessTimeCycle = tacc;
  cfg.WriteZeroLatency = wzl;
  cfg.LatencyMode = lm;

  LOG_INFO("HYPERRAM",
           "Apply cfg profile=%lu TRWR=%lu TACC=%lu WZL=%s DQS=%s LM=%s",
           (unsigned long)profile,
           (unsigned long)trwr,
           (unsigned long)tacc,
           (wzl == HAL_XSPI_NO_LATENCY_ON_WRITE) ? "NO" : "YES",
           (dqs == HAL_XSPI_DQS_ENABLE) ? "ON" : "OFF",
           (lm == HAL_XSPI_FIXED_LATENCY) ? "FIXED" : "VARIABLE");

  g_hyperram_profile = profile;
  g_hyperram_dqs_mode = dqs;
  g_hyperram_force_indirect_dqs_off = (dqs == HAL_XSPI_DQS_DISABLE) ? 1U : 0U;

  return HAL_XSPI_HyperbusCfg(&hospi1, &cfg, HAL_XSPI_TIMEOUT_DEFAULT_VALUE);
}

HAL_StatusTypeDef HyperRAM_Configure(void)
{
  return HyperRAM_ConfigureWithProfile(g_hyperram_profile);
}

static HAL_StatusTypeDef HyperRAM_ReadDeviceID_WithProfile(uint32_t address_width,
                                                           uint32_t dqs_mode,
                                                           uint16_t *id0,
                                                           uint16_t *id1)
{
  XSPI_HyperbusCmdTypeDef cmd = {0};
  uint8_t data[2] = {0};

  if ((id0 == NULL) || (id1 == NULL))
  {
    return HAL_ERROR;
  }

  *id0 = 0U;
  *id1 = 0U;

  HyperRAM_BusRecover();

  cmd.AddressSpace = HyperRAM_AddressSpaceRegister();
  cmd.AddressWidth = address_width;
  cmd.DataLength = 2U;
  cmd.DQSMode = dqs_mode;

  cmd.Address = 0x00000000U;
  if (HAL_XSPI_HyperbusCmd(&hospi1, &cmd, HAL_XSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    HyperRAM_BusRecover();
    return HAL_ERROR;
  }

  if (HAL_XSPI_Receive(&hospi1, data, HAL_XSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    HyperRAM_BusRecover();
    return HAL_ERROR;
  }
  *id0 = (uint16_t)(((uint16_t)data[1] << 8U) | (uint16_t)data[0]);

  cmd.Address = 0x00000002U;
  if (HAL_XSPI_HyperbusCmd(&hospi1, &cmd, HAL_XSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    HyperRAM_BusRecover();
    return HAL_ERROR;
  }

  if (HAL_XSPI_Receive(&hospi1, data, HAL_XSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    HyperRAM_BusRecover();
    return HAL_ERROR;
  }
  *id1 = (uint16_t)(((uint16_t)data[1] << 8U) | (uint16_t)data[0]);

  (void)HAL_XSPI_Abort(&hospi1);
  return HAL_OK;
}

HAL_StatusTypeDef HyperRAM_ReadDeviceID(uint16_t *id0, uint16_t *id1)
{
  static const HyperRAM_IdReadProfile_t profiles[] = {
      {HAL_XSPI_ADDRESS_32_BITS, HAL_XSPI_DQS_ENABLE, "AW32 DQS ON"},
      {HAL_XSPI_ADDRESS_32_BITS, HAL_XSPI_DQS_DISABLE, "AW32 DQS OFF"},
      {HAL_XSPI_ADDRESS_24_BITS, HAL_XSPI_DQS_ENABLE, "AW24 DQS ON"},
      {HAL_XSPI_ADDRESS_24_BITS, HAL_XSPI_DQS_DISABLE, "AW24 DQS OFF"},
  };

  if ((id0 == NULL) || (id1 == NULL))
  {
    return HAL_ERROR;
  }

  *id0 = 0U;
  *id1 = 0U;

  for (uint32_t i = 0U; i < (sizeof(profiles) / sizeof(profiles[0])); i++)
  {
    uint16_t temp_id0 = 0U;
    uint16_t temp_id1 = 0U;

    LOG_INFO("HYPERRAM", "Trying ID read with %s", profiles[i].label);

    if (HyperRAM_ReadDeviceID_WithProfile(profiles[i].address_width,
                                          profiles[i].dqs_mode,
                                          &temp_id0,
                                          &temp_id1) == HAL_OK)
    {
      *id0 = temp_id0;
      *id1 = temp_id1;
      LOG_INFO("HYPERRAM", "ID read succeeded with %s", profiles[i].label);
      return HAL_OK;
    }
  }

  return HAL_ERROR;
}

HAL_StatusTypeDef HyperRAM_ReadReg16(uint32_t reg_word_addr, uint16_t *value)
{
  XSPI_HyperbusCmdTypeDef cmd = {0};
  uint8_t data[2] = {0};

  if (value == NULL)
  {
    return HAL_ERROR;
  }

  cmd.AddressSpace = HyperRAM_AddressSpaceRegister();
  cmd.Address = (reg_word_addr << 1U);
  cmd.AddressWidth = HAL_XSPI_ADDRESS_32_BITS;
  cmd.DataLength = 2U;
  cmd.DQSMode = HAL_XSPI_DQS_ENABLE;

  if (HAL_XSPI_HyperbusCmd(&hospi1, &cmd, HAL_XSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    HyperRAM_BusRecover();
    return HAL_ERROR;
  }

  if (HAL_XSPI_Receive(&hospi1, data, HAL_XSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    HyperRAM_BusRecover();
    return HAL_ERROR;
  }

  *value = (uint16_t)(((uint16_t)data[1] << 8U) | (uint16_t)data[0]);
  return HAL_OK;
}

HAL_StatusTypeDef HyperRAM_EnableMemoryMapped(void)
{
  XSPI_HyperbusCmdTypeDef cmd = {0};
  XSPI_MemoryMappedTypeDef cfg = {0};

  HyperRAM_BusRecover();

  cmd.AddressSpace = HAL_XSPI_MEMORY_ADDRESS_SPACE;
  cmd.AddressWidth = g_hyperram_addr_width;
  cmd.DQSMode = g_hyperram_dqs_mode;
  cmd.DataLength = 2U;

  if (HAL_XSPI_HyperbusCmd(&hospi1, &cmd, HAL_XSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    HyperRAM_BusRecover();
    return HAL_ERROR;
  }

  cfg.TimeOutActivation = HAL_XSPI_TIMEOUT_COUNTER_DISABLE;

  return HAL_XSPI_MemoryMapped(&hospi1, &cfg);
}

HAL_StatusTypeDef HyperRAM_Write16_Indirect(uint32_t offset, uint16_t value)
{
  XSPI_HyperbusCmdTypeDef cmd = {0};
  uint8_t data[2];

  if ((offset & 0x1U) != 0U)
  {
    return HAL_ERROR;
  }

  if (HyperRAM_ValidateRange(offset, sizeof(uint16_t)) != HAL_OK)
  {
    return HAL_ERROR;
  }

  cmd.AddressSpace = HyperRAM_AddressSpaceMemory();
  cmd.Address = offset;
  cmd.AddressWidth = g_hyperram_addr_width;
  cmd.DataLength = 2U;
  cmd.DQSMode = (g_hyperram_force_indirect_dqs_off != 0U) ? HAL_XSPI_DQS_DISABLE : g_hyperram_dqs_mode;

  if (HAL_XSPI_HyperbusCmd(&hospi1, &cmd, HAL_XSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    HyperRAM_BusRecover();
    return HAL_ERROR;
  }

  data[0] = (uint8_t)(value & 0xFFU);
  data[1] = (uint8_t)((value >> 8U) & 0xFFU);

  if (HAL_XSPI_Transmit(&hospi1, data, HAL_XSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    HyperRAM_BusRecover();
    return HAL_ERROR;
  }

  return HAL_OK;
}

HAL_StatusTypeDef HyperRAM_Read16_Indirect(uint32_t offset, uint16_t *value)
{
  XSPI_HyperbusCmdTypeDef cmd = {0};
  uint8_t data[2];

  if (value == NULL)
  {
    return HAL_ERROR;
  }

  if ((offset & 0x1U) != 0U)
  {
    return HAL_ERROR;
  }

  if (HyperRAM_ValidateRange(offset, sizeof(uint16_t)) != HAL_OK)
  {
    return HAL_ERROR;
  }

  cmd.AddressSpace = HyperRAM_AddressSpaceMemory();
  cmd.Address = offset;
  cmd.AddressWidth = g_hyperram_addr_width;
  cmd.DataLength = 2U;
  cmd.DQSMode = (g_hyperram_force_indirect_dqs_off != 0U) ? HAL_XSPI_DQS_DISABLE : g_hyperram_dqs_mode;

  if (HAL_XSPI_HyperbusCmd(&hospi1, &cmd, HAL_XSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    HyperRAM_BusRecover();
    return HAL_ERROR;
  }

  if (HAL_XSPI_Receive(&hospi1, data, HAL_XSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    HyperRAM_BusRecover();
    return HAL_ERROR;
  }

  *value = (uint16_t)(((uint16_t)data[1] << 8U) | (uint16_t)data[0]);
  return HAL_OK;
}

HAL_StatusTypeDef HyperRAM_Write32_Indirect(uint32_t offset, uint32_t value)
{
  uint16_t lo;
  uint16_t hi;

  if ((offset & 0x3U) != 0U)
  {
    return HAL_ERROR;
  }

  if (HyperRAM_ValidateRange(offset, sizeof(uint32_t)) != HAL_OK)
  {
    return HAL_ERROR;
  }

  lo = (uint16_t)(value & 0xFFFFU);
  hi = (uint16_t)((value >> 16U) & 0xFFFFU);

  if (HyperRAM_Write16_Indirect(offset, lo) != HAL_OK)
  {
    return HAL_ERROR;
  }

  return HyperRAM_Write16_Indirect(offset + 2U, hi);
}

HAL_StatusTypeDef HyperRAM_Read32_Indirect(uint32_t offset, uint32_t *value)
{
  uint16_t lo = 0U;
  uint16_t hi = 0U;

  if (value == NULL)
  {
    return HAL_ERROR;
  }

  if ((offset & 0x3U) != 0U)
  {
    return HAL_ERROR;
  }

  if (HyperRAM_ValidateRange(offset, sizeof(uint32_t)) != HAL_OK)
  {
    return HAL_ERROR;
  }

  if (HyperRAM_Read16_Indirect(offset, &lo) != HAL_OK)
  {
    return HAL_ERROR;
  }

  if (HyperRAM_Read16_Indirect(offset + 2U, &hi) != HAL_OK)
  {
    return HAL_ERROR;
  }

  *value = ((uint32_t)hi << 16U) | (uint32_t)lo;
  return HAL_OK;
}
