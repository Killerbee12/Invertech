#include "cmsis_os2.h"                          // CMSIS RTOS header file
#include "string.h"
#include "stdio.h"
#include "stm32f4xx_hal.h"
#include <stdbool.h>

osTimerId_t tim_id1;                            
static uint32_t exec1;                          

//extern uint8_t rx_index;
//extern bool frame_started;
extern osThreadId_t TID_PRINC_MASTER;
extern osThreadId_t TID_UartTx;

int auxbrr=0;
int Init_Timers (void);

static void Timer1_Callback (void const *arg) {
  
//  frame_started = false;
//	rx_index = 0;
  osThreadFlagsSet(TID_PRINC_MASTER, 0x01);
  osThreadFlagsSet(TID_UartTx, 0x02);
  auxbrr++;
}

int Init_Timers (void) {
  osStatus_t status;                            

  exec1 = 1U;
  tim_id1 = osTimerNew((osTimerFunc_t)&Timer1_Callback, osTimerOnce, &exec1, NULL);

  return NULL;
}
