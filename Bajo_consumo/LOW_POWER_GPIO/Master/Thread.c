#include "Thread.h"
 
/*----------------------------------------------------------------------------
 *      Thread 1 'Thread_Name': Sample thread
 *---------------------------------------------------------------------------*/
 
osThreadId_t tid_Thread;                        // thread id
 
void Thread (void *argument);                   // thread function
void Init_GPIO_SleepMode (void);
void Pulse_SleepMode (void);
 
int Init_Thread (void) {
  
  tid_Thread = osThreadNew(Thread, NULL, NULL);
  if (tid_Thread == NULL) {
    return(-1);
  }
  
  return(0);
}
 
void Thread (void *argument) {
 
  Init_GPIO_SleepMode ();
  
  while (1) {
    // Insert thread code here...
    osDelay(20000U);
    Pulse_SleepMode ();
    //osThreadYield();                            // suspend thread
  }
}

void Init_GPIO_SleepMode (void){
  
  GPIO_InitTypeDef GPIO_InitStruct;
  
  /*Enable clock to GPIO-B*/
  __HAL_RCC_GPIOB_CLK_ENABLE();
  
  GPIO_InitStruct.Pin = GPIO_PIN_1;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
  
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_RESET);
  
}

void Pulse_SleepMode (void){
  
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_SET);
  osDelay(5000U);
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_RESET);
}
