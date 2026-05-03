#include "Timer_comando0x01.h"
                       
 
static void Timer2_Callback (void const *arg) {
  // add user code here
}
 
int Init_Timers_comando (void) {
  osStatus_t status;                            
  
  exec2 = 2U;
  tim_id2 = osTimerNew((osTimerFunc_t)&Timer2_Callback, osTimerPeriodic, &exec2, NULL);
  if (tim_id2 != NULL) {  
    status = osTimerStart(tim_id2, 1000U);            
    if (status != osOK) {
      return -1;
    }
  }
  return NULL;
}
