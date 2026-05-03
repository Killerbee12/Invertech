/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __COM_H
#define __COM_H

/* Includes ------------------------------------------------------------------*/
	
	#include "stm32f4xx_hal.h"
	#include "cmsis_os2.h"                  // ::CMSIS:RTOS2
  #include "slave.h"
  #include "Driver_USART.h"
  #include "stdio.h"
  #include <stdlib.h>  
  #include <string.h> 

/* Exported types ------------------------------------------------------------*/

  typedef struct{
    uint8_t cmd;
  } MSGQUEUE_OBJ_COMS;

/* Exported constants --------------------------------------------------------*/
/* Exported macro ------------------------------------------------------------*/
  
   #define COM_SLAVE_MSG_QUEUE 10
  
/* Exported functions ------------------------------------------------------- */
	
	int Init_ThCom (void);
  void UART_Init(void);
  int32_t UART_ListenCommand(uint8_t* command_buffer);
  int32_t UART_SendData(uint8_t* temp_buffer);

#endif /* __COM_H */