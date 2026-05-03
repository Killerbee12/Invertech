#include "cmsis_os2.h"                          // CMSIS RTOS header file
#include "com.h"
 
 #include <stdint.h>

#define SLEEP       0x01
#define WAKE_UP     0x02
#define CONSUMO     0x03
#define PRESENCIAL  0x04
#define ALL_MEAS    0x05

typedef enum {
    ESTADO_WEB,
    ESTADO_PRESENCIAL
} Estado;

void automata_comunicacion(Estado estado_actual);

/*----------------------------------------------------------------------------
 *      Thread 1 'Thread_Name': Sample thread
 *---------------------------------------------------------------------------*/
 
osThreadId_t tid_Thread;                        // thread id
 
void Thread (void *argument);                   // thread function

// Struct de datos del COM_PC
Enviar_Slave env_com;
Recibir_Slave rec_com;

// Variables para el reloj
uint8_t segundos = 0;
uint8_t minutos = 0;
uint8_t horas = 0;

// Variable luminosidad
float lum;
 
 // TIENE LA FUNCIÓN DEL PROGRAMA PRINCIPAL
int Init_Thread (void) {
 
  tid_Thread = osThreadNew(Thread, NULL, NULL);
  if (tid_Thread == NULL) {
    return(-1);
  }
 
  return(0);
}
 
void Thread (void *argument) {
 
  while (1) {
    automata_comunicacion(ESTADO_PRESENCIAL);
    osThreadYield();                            // suspend thread
  }
}

void automata_comunicacion(Estado estado_actual) {
    switch (estado_actual) {
        case ESTADO_PRESENCIAL:
            env_com.cmd = PRESENCIAL;
            // Se puede añadir lógica adicional si se requiere mandar ambos comandos
            // de forma consecutiva o combinada. Aquí se muestra un ejemplo simple:
            // env_com->cmd podría ser un array si se quieren mandar múltiples comandos.
            // Alternativamente, se podrían mandar en dos ciclos consecutivos.
            // Aquí sólo se muestra el último asignado:
				    osMessageQueuePut(mid_MsgQueue_Enviar_Slave, &env_com, 0U, 0U);
				    osDelay(5000);
            env_com.cmd = ALL_MEAS;
				    osMessageQueuePut(mid_MsgQueue_Enviar_Slave, &env_com, 0U, 0U);
				    osDelay(5000);
            break;
        case ESTADO_WEB:
            // Se pueden enviar múltiples comandos en función de algún criterio o lista
            // Aquí asignamos un ejemplo, por ejemplo CONSUMO
            env_com.cmd = SLEEP;    // Ejemplo: cambia por WAKE_UP, CONSUMO, etc. según se necesite
            break;
        default:
            // Estado no reconocido, se puede definir un valor por defecto
            env_com.cmd = 0;
            break;
    }
		
		
}
