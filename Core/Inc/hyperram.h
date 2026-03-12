#ifndef HYPERRAM_H
#define HYPERRAM_H

#include "stm32h5xx_hal.h"

#define HYPERRAM_BASE_ADDR  0x90000000UL
#define HYPERRAM_SIZE_BYTES (8UL * 1024UL * 1024UL)

HAL_StatusTypeDef HyperRAM_Reset(void);
HAL_StatusTypeDef HyperRAM_Configure(void);
HAL_StatusTypeDef HyperRAM_ConfigureWithProfile(uint32_t profile);
HAL_StatusTypeDef HyperRAM_ReadDeviceID(uint16_t *id0, uint16_t *id1);
HAL_StatusTypeDef HyperRAM_Write16_Indirect(uint32_t offset, uint16_t value);
HAL_StatusTypeDef HyperRAM_Read16_Indirect(uint32_t offset, uint16_t *value);
HAL_StatusTypeDef HyperRAM_Write32_Indirect(uint32_t offset, uint32_t value);
HAL_StatusTypeDef HyperRAM_Read32_Indirect(uint32_t offset, uint32_t *value);
void HyperRAM_SetAddressSpaceSwap(uint32_t enabled);
HAL_StatusTypeDef HyperRAM_ReadReg16(uint32_t reg_word_addr, uint16_t *value);
HAL_StatusTypeDef HyperRAM_EnableMemoryMapped(void);

#endif
