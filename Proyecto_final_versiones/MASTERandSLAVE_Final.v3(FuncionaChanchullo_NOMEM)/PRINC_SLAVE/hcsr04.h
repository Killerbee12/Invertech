#ifndef __HCSR04_H
#define __HCSR04_H

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_hal.h"
#include "cmsis_os2.h"                          // CMSIS RTOS header file
#include "hcsr04.h"
#include "leds.h"
#include "stdio.h"
#include "slave.h"

/* Exported types ------------------------------------------------------------*/
/* Exported constants --------------------------------------------------------*/
/* Exported macro ------------------------------------------------------------*/
/* Exported functions ------------------------------------------------------- */

int Init_HCSR04 (void);

#endif /* __HCSR04_H */