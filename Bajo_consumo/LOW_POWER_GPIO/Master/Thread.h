#ifndef __THREAD_H
#define __THREAD_H

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_hal.h"
#include "cmsis_os2.h"                          // CMSIS RTOS header file

/* Exported types ------------------------------------------------------------*/
/* Exported constants --------------------------------------------------------*/
/* Exported macro ------------------------------------------------------------*/
/* Exported functions ------------------------------------------------------- */
  /* Exported thread functions,  
  Example: extern void app_main (void *arg); */
  int Init_Thread (void);

#endif /* __THREAD_H */