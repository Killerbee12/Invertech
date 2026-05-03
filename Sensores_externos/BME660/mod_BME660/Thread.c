#include "cmsis_os2.h"                          // CMSIS RTOS header file
//#include "temp.h"
 
/*----------------------------------------------------------------------------
 *      Thread 1 'Thread_Name': Sample thread
 *---------------------------------------------------------------------------*/
 
osThreadId_t tid_Thread;                        // thread id
 
void Thread (void *argument);                   // thread function

//MSGQUEUE_OBJ_t_temp r_temp;
 
int Init_Thread (void) {
 
  tid_Thread = osThreadNew(Thread, NULL, NULL);
  if (tid_Thread == NULL) {
    return(-1);
  }
 
  return(0);
}
 
void Thread (void *argument) {
 
  while (1) {
    //osMessageQueueGet(mid_MsgQueue_temp, &r_temp, 0U, 0U);
    osThreadYield();                            // suspend thread
  }
}
