#include "cmsis_os2.h"                          // CMSIS RTOS header file
#include "Principal_Master.h"
#include <time.h>
#include "RTC.h"
 
/*----------------------------------------------------------------------------
 *      Thread 1 'Thread_Name': Sample thread
 *---------------------------------------------------------------------------*/
 
osThreadId_t tid_Thread;                        // thread id
//osMessageQueueId_t mid_Recibir_Master;
osMessageQueueId_t mid_Enviar_Master;

extern MEDIDAS_t meas_global;
void medir_sensores(void);

uint8_t h = 0, m = 0, s = 0;
extern uint8_t h, m, s;

 
void Thread (void *argument);                   // thread function
 
int Init_Thread (void) {
 
  tid_Thread = osThreadNew(Thread, NULL, NULL);
  if (tid_Thread == NULL) {
    return(-1);
  }
	
	//mid_Recibir_Master = osMessageQueueNew(10, sizeof(comando), NULL);
	mid_Enviar_Master  = osMessageQueueNew(10, sizeof(meas_global), NULL);
 
  return(0);
}
 
void Thread (void *argument) {
	// Inicializador de numeros aleatorios
	static int init = 0;
    if (!init) {
        srand(time(NULL));
        init = 1;
    }
 
  while (1) {
		osThreadFlagsWait(0xFF, osFlagsWaitAny, osWaitForever);
		
		switch(comando){
			case SLEEP:
				osThreadFlagsSet(TID_PRINC_MASTER, 0xFF);
				
			break;
			
			case MEAS:
				osThreadFlagsSet(TID_PRINC_MASTER, 0xFF);
				medir_sensores();
		    osMessageQueuePut(mid_Enviar_Master, &meas_global, NULL, 10000);
			break;
			
			case INIT_PRESENCIAL:
				osThreadFlagsSet(TID_PRINC_MASTER, 0xFF);
			break;
			
			case INIT_WEB:
				osThreadFlagsSet(TID_PRINC_MASTER, 0xFF);
			break;
		}
    osThreadYield();                            // suspend thread
  }
}

void medir_sensores(void){
	// Inicializar el generador de números aleatorios una sola vez
  
  float temp = (rand() % 400) / 10.0f + 10.0f;     // 10.0°C a 50.0°C
  float hum = (rand() % 800) / 10.0f + 20.0f;      // 20.0% a 100.0%
  float agua = (rand() % 500) / 10.0f;             // 0.0 a 50.0
  float lumi = (rand() % 10000) / 10.0f;           // 0.0 a 1000.0
  uint8_t aire = rand() % 100;                    // 0 a 99

  // La hora no está en la estructura ni se envía por la cola. Son variables globales
  h = stimestructure.Hours;
  m = stimestructure.Minutes;
  s = stimestructure.Seconds;

  meas_global.temperatura = temp;               // 0.0 - 3.2 V
  meas_global.humidity  = hum;               // 20.0 - 100.0 %
  meas_global.quantity  = agua;          // 0.0 - 100.0
  meas_global.lum  = lumi;                      // 0 - 10,000 lux (estimado)
  meas_global.air_quality  = aire;                                 // 0 - 500
  meas_global.consumo  = (float)rand() / RAND_MAX * 3.2f;            // 0.0 - 3.2 V

}