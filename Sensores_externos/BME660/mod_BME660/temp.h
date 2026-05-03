#ifndef __TEMP_H
#define __TEMP_H

  #include "cmsis_os2.h"
  #include "stm32f4xx_hal.h"
  #include <stdlib.h>
  #include <string.h> 
  
  #define TEMP_REC 0X01
  
  int Init_Thtemp(void);
  
  // HILO TEST
  int Init_Thread (void);
  
  // ESTRUCTURA DE LOS OBJETOS DE LAS COLAS
  typedef struct {                                // object data type
     float temp;
  } MSGQUEUE_OBJ_t_temp;
  
  // ID THREADS
  extern osThreadId_t tid_Thtemp;
  extern osMessageQueueId_t mid_MsgQueue_temp;
  extern osTimerId_t tim_P_1s;

  // DECLARACION DE FUNCIONES
  void I2C_SignalEvent (uint32_t event);
  void Init_I2C_MASTER(void);
  unsigned short read16(uint8_t reg);
  float BH1750_lum(void);
  
#endif