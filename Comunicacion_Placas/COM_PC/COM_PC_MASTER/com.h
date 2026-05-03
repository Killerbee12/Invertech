#ifndef __COM_H
#define __COM_H

 #include "cmsis_os2.h"                          // CMSIS RTOS header file
 #include "Driver_USART.h"
 #include <stdio.h>
 #include <string.h>
 #include "stm32f4xx_hal.h"
 
  #define S_MASK_SEND 0x01
  #define S_MASK_RECEIVE 0x02
  #define COMPLETE 0x03
  #define SOH 0xFF
  #define EOT 0xFE
	  
  // Identificativo hilo principal
  extern osThreadId_t tid_Thread;
 
 extern osMessageQueueId_t mid_MsgQueue_Enviar_Slave;        // Identificador de la cola de salida de comunicacion del PC con el sistema
 extern osMessageQueueId_t mid_MsgQueue_Recibir_Slave; 
 int Init_Queues(void);
 
 typedef struct{
   uint8_t cmd;
 }Enviar_Slave;
 
  typedef struct{
	 float   temp;
	 double  hum;
   float   lum;
	 float   consumo;
	 char    iaq[30];
   uint8_t acc_ack;
 }Recibir_Slave;
 
 int Init_Thcom(void);
 int Init_Thread (void);
 //void ThCom_PC (void *argument);
 
 void enviar_trama(void);
 void iniciando_comunicacion(void);
 
 void Init_USART(void);
 void myUSART_callback(uint32_t event);
 void formar_trama(void);
 void enviar_principal(void);
 void recibir_trama (void);
 //uint8_t recibir_trama(void);
 void hora_ASCII (void);
 void lum_ASCII (void);
 
 // principal
 void modo_programacion(void);

#endif /* __COM_H */