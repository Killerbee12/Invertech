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
	
		// MACROS FORMAR TRAMA
	#define TEMPERATURA  0x01
	#define HUMEDAD      0x02
	#define LUMINOSIDAD  0x04
	#define CONSUMO      0x08
	#define ACCION_ACK   0x05
	#define IAQ          0x20
	#define ALL_MEAS     0x06
  
  // Identificativo hilo principal
  extern osThreadId_t tid_Thread;
 
 extern osMessageQueueId_t mid_MsgQueue_Enviar_Master;        // Identificador de la cola de salida de comunicacion del PC con el sistema
 extern osMessageQueueId_t mid_MsgQueue_Recibir_Master;
 
 int Init_Queues(void);
 
 typedef struct{
	 uint8_t accion_ack;
	 float   lumninosidad;
   double  humedad;
	 float   temperatura;
	 float   consumo;
	 char    iaq[30];
   uint8_t cmd;
 }Medidas;
 
  typedef struct{
   uint8_t cmd;
 }Recibir_Master;
 
 int Init_Thcom(void);
 int Init_ThPSlave (void);
 //void ThCom_PC (void *argument);
 
 void Init_USART(void);
 void myUSART_callback(uint32_t event);
 void formar_trama(void);
 void enviar_principal(void);
 void recibir_trama (void);
 //uint8_t recibir_trama(void);

 
 int recibir_trama_char(void);
 void iniciando_comunicacion(void);
 
 // principal
 void modo_programacion(void);

#endif /* __COM_H */