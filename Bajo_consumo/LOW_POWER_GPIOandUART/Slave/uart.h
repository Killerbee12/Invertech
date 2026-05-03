#ifndef __UART_H
#define __UART_H

#include "stm32f4xx_hal.h"
#include "Driver_USART.h"
#include "cmsis_os2.h"                  
#include "stdio.h"
#include "lowmode.h"
#include <stdlib.h>  
#include <string.h> 

void UART_Init(void);
void UartRx  (void *arg);
void UartTx  (void *arg);	

int32_t UART_ListenCommand(uint8_t* command_buffer);
int32_t UART_SendData(uint8_t* temp_buffer);

extern ARM_DRIVER_USART Driver_USART3;
static ARM_DRIVER_USART *UARTdrv = &Driver_USART3;

extern osThreadId_t TID_UartTx;
extern osThreadId_t TID_UartRx;
extern void Init_Led(void);
void UART_DeInit(void);


#endif 