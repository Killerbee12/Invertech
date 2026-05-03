#ifndef COMMUNICATION_SPI_H
#define COMMUNICATION_SPI_H

#include "stm32f4xx_hal.h"
#include "Driver_SPI.h"
#include "cmsis_os2.h"                  // ::CMSIS:RTOS2

/* Definición de flags para comunicación SPI */
#define SPI_TRANSFER_DONE   0x00000001U  // Bit 0 para transferencia completada
#define SPI_ERROR_TIMEOUT   0x00000002U  // Bit 1 para timeout
#define SPI_ERROR_DATA      0x00000004U  // Bit 2 para error en datos

extern SPI_HandleTypeDef hspi2; 

void SPI2_Init(void);
HAL_StatusTypeDef SPI2_SendCommand(uint8_t command, uint8_t* response, uint16_t size);

#endif
