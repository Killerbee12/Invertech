#include "cmsis_os2.h"   
#include "com.h"// CMSIS RTOS header file
 
/*----------------------------------------------------------------------------
 *      Thread 1 'Thread_Name': Sample thread
 *---------------------------------------------------------------------------*/

osThreadId_t tid_ThPSlave;                        // thread id
 
void ThPSlave (void *argument);                   // thread function

void ejecutarComando(void);
Recibir_Master rec_com;
Medidas env_com;

int Init_ThPSlave (void) {
 
  tid_ThPSlave = osThreadNew(ThPSlave, NULL, NULL);
  if (tid_ThPSlave == NULL) {
    return(-1);
  }
 
  return(0);
}
 

void ThPSlave (void *argument) {
 
  while (1) {
		osStatus_t status = osMessageQueueGet(mid_MsgQueue_Recibir_Master, &rec_com, NULL, 0U);
    if(status == osOK){
      ejecutarComando(); // Insert thread code here...
    
		}
			osThreadYield();                            // suspend thread
  }
}
#include <stdio.h>

void inicializar_medidas(uint8_t ack);
void acciones_ack(uint8_t ack);

// Definición de macros
#define SLEEP_ACK      0x01
#define WAKE_UP_ACK    0x02
#define CONSUMO_ACK    0x03
#define PRESENCIAL_ACK 0x04
#define ALL_MEAS_ACK   0x05


// Estructura con el campo cmd
// Función que actúa según el valor de rec_com.cmd
void ejecutarComando(void) {
    switch (rec_com.cmd) {
        case SLEEP_ACK:
            printf("Ejecutando modo SLEEP\n");
				    acciones_ack(SLEEP_ACK);
            // Lógica para dormir el dispositivo
            break;

        case WAKE_UP_ACK:
            printf("Ejecutando WAKE_UP\n");
				    acciones_ack(WAKE_UP_ACK);
            // Lógica para despertar el dispositivo
            break;

        case CONSUMO_ACK:
            printf("Ejecutando CONSUMO\n");
				    acciones_ack(CONSUMO_ACK);
            // Lógica para medir o procesar consumo
            break;

        case PRESENCIAL_ACK:
            printf("Ejecutando PRESENCIAL\n");
				    acciones_ack(PRESENCIAL_ACK);
            // Lógica para modo presencial
            break;

        case ALL_MEAS_ACK:
            printf("Ejecutando ALL_MEAS\n");
            // Lógica para todas las mediciones
				    inicializar_medidas(ALL_MEAS_ACK);
            break;

        default:
            printf("Comando no reconocido: %d\n", rec_com.cmd);
            break;
    }
		osMessageQueuePut(mid_MsgQueue_Enviar_Master, &env_com, 0U, 0U);
		
}
void inicializar_medidas(uint8_t ack){
	
	Medidas env_com = {
    .lumninosidad = 320.5f,               // lux (valor de ejemplo, depende del sensor real)
    .humedad = 45.3f,                     // porcentaje (% r.H.)
    .temperatura = 24.7f,                 // grados Celsius (°C)
    .iaq = "IAQ: 78 (Good)",              // basado en el índice 0-500 del BME680
    .consumo = 200.0f,
		.accion_ack = ack,
		.cmd = ack                           // comando arbitrario (por ejemplo, código de acción)
 };

}
void acciones_ack(uint8_t ack){
	Medidas env_com = {
    .lumninosidad = 0.0f,               // lux (valor de ejemplo, depende del sensor real)
    .humedad = 0.0f,                     // porcentaje (% r.H.)
    .temperatura = 0.0f,                 // grados Celsius (°C)
    .iaq = "",              // basado en el índice 0-500 del BME680
    .consumo = 0.0f,
		.accion_ack = ack,
		.cmd = ack                           // comando arbitrario (por ejemplo, código de acción)
 };
}
void medida_consumo(uint8_t ack){
	Medidas env_com = {
    .lumninosidad = 0.0f,               // lux (valor de ejemplo, depende del sensor real)
    .humedad = 0.0f,                     // porcentaje (% r.H.)
    .temperatura = 0.0f,                 // grados Celsius (°C)
    .iaq = "",              // basado en el índice 0-500 del BME680
    .consumo = 500.0f,
		.accion_ack = ack,
		.cmd = ack                           // comando arbitrario (por ejemplo, código de acción)
 };
}
