#ifndef __UART_H
#define __UART_H

#include "stm32f4xx_hal.h"
#include "Driver_USART.h"
#include "cmsis_os2.h"
#include "string.h"
#include "stdio.h"



void UART_Init(void);
int32_t UART_SendCommand(uint8_t command);
int32_t UART_ReceiveData(uint8_t* data);
void asciiToString(uint8_t* asciiBytes, char* outputString, size_t length);
void UartTx  (void *arg);
void UartRx  (void *arg);	


extern osThreadId_t TID_UartTx;
extern osThreadId_t TID_UartRx;

#endif 