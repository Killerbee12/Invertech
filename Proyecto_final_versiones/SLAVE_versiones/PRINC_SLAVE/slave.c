#include "slave.h"
 
/*----------------------------------------------------------------------------
 *      Thread 1 'Thread_Name': Sample thread
 *---------------------------------------------------------------------------*/

/* Threads */
osThreadId_t tid_slave;                        // thread id

/* Queue Objects*/

MSGQUEUE_OBJ_MEAS tx_medidas = {
  .Voltaje_RTD = 0,
  .humidity = 0.0,
  .luminosity = 0.0,
  .air_quality = 0,
  .aquaLevel = 0.0,
  .Voltaje_CONSUMPTION = 0
};

osMessageQueueId_t mid_Slave_Com_MsgQueue;
extern osMessageQueueId_t mid_Slave_Com_MsgQueue;

/* Functions prototypes */
int Init_Slave_Com_Queue (void);
void ThSlave (void *argument);                   // thread function
void InitializeSensors (void);

/* Variables */
float waterLevel = 0.0;
float luminosity = 0.0;
uint32_t RTD_Voltaje = 0;
uint32_t CONSUMPTION_Voltaje = 0;

/* Structure */
typedef enum {
  INITIALIZE,
  LOW_POWER,
  WAKE_UP,
  ALL_MEAS,
  SAVE_MEAS,
  SLEEP
}StatesPrincipal_t;

StatesPrincipal_t currentState = LOW_POWER; //Por defecto

int Init_Slave (void) {
 
  tid_slave = osThreadNew(ThSlave, NULL, NULL);
  if (tid_slave == NULL) {
    return(-1);
  }
  
  Init_Slave_Com_Queue();
  
  return(0);
}

int Init_Slave_Com_Queue (void){
  
  mid_Slave_Com_MsgQueue = osMessageQueueNew(SLAVE_COM_MSG_QUEUE, sizeof(MSGQUEUE_OBJ_MEAS), NULL);
  if(mid_Slave_Com_MsgQueue == NULL){
    return -1;
  }
  
  return (0);
  
}
 
void ThSlave (void *argument) {
  
  InitializeSensors ();
 
  while (1) {
    // Insert thread code here...
    
    /* Crear una función que se llame wait for command y dependiendo del comando se vaya a un estado u otro */
    
//    switch (currentState){
//      
//      //Here we will initialize the COM Thread
//      case INITIALIZE:
//      break;
//      
//      case LOW_POWER:
//      break;
//      
//      case WAKE_UP:
//      break;
//      
//      case ALL_MEAS:
//      break;
//      
//      case SAVE_MEAS:
//      break;
//      
//      case SLEEP:
//      break;
//    }
    osMessageQueuePut(mid_Slave_Com_MsgQueue, &tx_medidas, NULL, 10000);
    
    //osThreadYield();                            // suspend thread
  }
}

void InitializeSensors (void){
  Init_HCSR04 ();
  Init_ThBH1750();
  Init_ThADCs();
  Init_Thbme680();
  Init_ThCom ();
//  Init_Thread_Sensor();
}


