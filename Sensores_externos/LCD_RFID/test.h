#ifndef __THREAD_H
#define __THREAD_H

#include "stm32f4xx_hal.h"
#include "cmsis_os2.h"
#include "lcd.h"
#include "stdbool.h"
#include "rfid.h"

/* Thread flags */
//#define ENTER_INV 0x01
//#define EXIT_INV  0x02

int Init_Thread (void);

#endif /* __THREAD_H */