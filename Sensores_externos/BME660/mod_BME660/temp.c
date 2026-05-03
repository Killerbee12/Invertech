#include "Driver_I2C.h"
#include "temp.h"
//#include "principal.h"

/*----------------------------------------------------------------------------
 *      Thread 1 'Thread_Name': Sample thread
 *---------------------------------------------------------------------------*/
 
  #define MSGQUEUE_OBJECTS 2                     // number of Message Queue Objects
  #define S_TRANSFER_DONE 0x01
  #define MTREG 0X11
 
MSGQUEUE_OBJ_t_temp t_temp;    // Transmitir temperatura
 
// DECLARACION DE CONSTANTES
#define ADDR_SLAVE_LUM 0x23                    // Estan conectados A2, A1, A0 al GND

osThreadId_t tid_Thtemp;                        // thread id
osMessageQueueId_t mid_MsgQueue_temp;           // MessageQueue id
osTimerId_t tim_P_1s;                           // Timer id

void Thtemp (void *argument);                   // thread function
static void Tim_P_1s_Callback (void const *arg); // timer callback function

// I2C DRIVER INSTANCE
extern ARM_DRIVER_I2C            Driver_I2C1;
static ARM_DRIVER_I2C *Tempdrv = &Driver_I2C1;
  
static volatile uint32_t I2C_Event;
float Temp = 0;
float valor_temp = 0;
static uint32_t exec1;                          // argument for the timer call back function
int cnt = 0;

int Init_Thtemp (void) {
  osStatus_t status;                            // function return status
 
  tid_Thtemp = osThreadNew(Thtemp, NULL, NULL);
  if (tid_Thtemp == NULL) {
    return(-1);
  }
  
  mid_MsgQueue_temp = osMessageQueueNew(MSGQUEUE_OBJECTS, sizeof(MSGQUEUE_OBJ_t_temp), NULL);
  if (mid_MsgQueue_temp == NULL) {
    ; // Message Queue object not created, handle failure
  }
 
  // Create periodic timer
  //exec2 = NULL;
  tim_P_1s = osTimerNew((osTimerFunc_t)&Tim_P_1s_Callback, osTimerPeriodic, &exec1, NULL);
  if (tim_P_1s != NULL) {  // Periodic timer created
    // start timer with periodic 1000ms interval
    //status = osTimerStart(tim_desp_100ms, 1000U);            
    if (status != osOK) {
      return -1;
    }
  }
  return NULL;
}
static void Tim_P_1s_Callback (void const *arg) {
  // add user code here
  osThreadFlagsSet(tid_Thtemp, 2);
  
}
void Thtemp (void *argument) {
  osStatus_t status_tim;
  
  Init_I2C_MASTER();
  status_tim = osTimerStart(tim_P_1s, 1000U);
 
  while (1) {
    
		// MEDIDAS CADA SEGUNDO
    Temp = BH1750_lum();
    t_temp.temp = Temp;
    osMessageQueuePut(mid_MsgQueue_temp, &t_temp, 0U, 0U);
    osThreadYield();                            // suspend thread
  }
}

/* I2C Signal Event function callback */
void I2C_SignalEvent (uint32_t event) {
 
  /* Save received events */
  I2C_Event = event;
 
  if (event & ARM_I2C_EVENT_TRANSFER_DONE) {
    /* Transfer or receive is finished */
    osThreadFlagsSet(tid_Thtemp, S_TRANSFER_DONE);
    
  }
}
  // INICIALIZACION I2C MASTER -> tid_Thtemp
void Init_I2C_MASTER(void){
  
  Tempdrv->Initialize(I2C_SignalEvent);
  Tempdrv->PowerControl(ARM_POWER_FULL);
  Tempdrv->Control(ARM_I2C_BUS_SPEED, ARM_I2C_BUS_SPEED_FAST);
  Tempdrv->Control(ARM_I2C_BUS_CLEAR, NULL);

}
unsigned short read16(uint8_t reg){
  uint8_t buff[2];
  
  // Comprobar con el analizador que sucede cuando ponemos true o false
  Tempdrv->MasterTransmit(ADDR_SLAVE_LUM, &reg, 1, true);  // Transmitimos 
  osThreadFlagsWait(S_TRANSFER_DONE, osFlagsWaitAny, osWaitForever);
  Tempdrv->MasterReceive(ADDR_SLAVE_LUM, buff, 2, false);
  osThreadFlagsWait(S_TRANSFER_DONE, osFlagsWaitAny, osWaitForever);
  
  return (buff[0] << 8) | buff[1];
}
float BH1750_lum(void){
  //Signed return value
    short value;

    //Read the 11-bit raw temperature value
    value = read16(MTREG);

    //Sign extend negative numbers
//    if (value & (1 << 10))
//        value |= 0xFC00;

    //Return the luminosidad in lux
    valor_temp = value / 1.2;
    return valor_temp;
}