#ifndef __PRINCIPAL_MASTER_H
#define __PRINCIPAL_MASTER_H

/** INCLUEDES **/
	#include "stm32f4xx_hal.h"
	#include <stdlib.h>
	#include <string.h> 
	#include <stdio.h>
	#include <stdbool.h>
	#include "cmsis_os2.h"
  #include "AT24C256.h"
  
	
	
	/** MACROS PARA EL COMANDO **/
	#define SLEEP            0x01
	#define WAKE_UP          0x02
	#define INIT_PRESENCIAL  0x03
	#define INIT_WEB         0x04
	#define MEAS             0x05

extern uint8_t comando;

// ESSTRUCTURA DE LA COLA QUE SIMULA EL SLAVE -- COM_MASTER EN ESTE CASO
typedef struct{
	float lum;
	float quantity;
	float humidity;
	int air_quality;
	float consumo;
	float temperatura;
} MEDIDAS_t;

int Init_Thread (void);
//extern osMessageQueueId_t mid_Recibir_Master;
extern osMessageQueueId_t mid_Enviar_Master;
extern osThreadId_t tid_Thread;

extern osThreadId_t TID_PRINC_MASTER;

// FUNCIONES PRINCIPAL MASTER
//void all_Measure(float* temperatura, float* humedad, float* luminosidad, int* iaq, float* consumo, float* quantity);
void all_Measure(MEDIDAS_t* medidas);
void automata_PrincipalMaster(void);
void despertar_Slave(void);

#endif