#include "cmsis_os2.h"                          // CMSIS RTOS header file
#include "com.h"
 
/*----------------------------------------------------------------------------
 *      Thread 1 'Thread_Name': Sample thread
 *---------------------------------------------------------------------------*/
 
osThreadId_t tid_Thread;                        // thread id
 
void Thread (void *argument);                   // thread function

// Struct de datos del COM_PC
//Datos_Enviados env_com;
//Datos_Recibidos rec_com;

// Variables para el reloj
uint8_t segundos = 0;
uint8_t minutos = 0;
uint8_t horas = 0;

// Variable luminosidad
float lum;
 
 // TIENE LA FUNCIÓN DEL PROGRAMA PRINCIPAL
int Init_Thread (void) {
 
  tid_Thread = osThreadNew(Thread, NULL, NULL);
  if (tid_Thread == NULL) {
    return(-1);
  }
 
  return(0);
}
 
void Thread (void *argument) {
 
  while (1) {
    //modo_programacion(); // Insert thread code here...
    osThreadYield();                            // suspend thread
  }
}

//void modo_programacion(void){
//  
//  // APAGAR TODOS LOS LEDS activos a nivel bajo
//  //HAL_GPIO_WritePin(GPIOD, GPIO_PIN_13, GPIO_PIN_SET);  // ROJO 
//  //HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, GPIO_PIN_SET);  // VERDE
//  //HAL_GPIO_WritePin(GPIOD, GPIO_PIN_11, GPIO_PIN_SET);  // AZUL
//  
//  //inf_colas(4);
//  
//  
//  osStatus_t status_com;
//  
//  // Enviamos una respuesta al comando PUESTA EN HORA [0x20]
//  env_com.cmd = 0xDF;
//  env_com.len = 0x0C;
//  env_com.horas = 15;
//  env_com.minutos = 20;
//  env_com.segundos = 15;
//  env_com.lumninosidad = 0;
//  env_com.lumninosidad_ref = 0;
//  env_com.ct_pwm = 0;
////  
////  osMessageQueuePut(mid_MsgQueue_PRINC_COM, &env_com, 0U, 0U);
////  
////  osDelay(3000);
////  
////  // Enviamos una respuesta al comando ESTABLECER LUMINOSIDAD [0x25]
////  env_com.cmd = 0xDA;
////  env_com.len = 0x09;
////  env_com.horas = 0;
////  env_com.minutos = 0;
////  env_com.segundos = 0;
////  env_com.lumninosidad = 35000;
////  env_com.lumninosidad_ref = 0;
////  env_com.ct_pwm = 0;
////  RxPrinc.measure = "0x01 0xDF 0x0C 15:20:15 0xFE";
////  
////  osMessageQueuePut(mid_MsgQueue_PRINC_COM, &env_com, 0U, 0U);
////  
////  osDelay(3000);
////  
////  // Enviamos una respuesta al comando MEDIDA [0x55]
////  env_com.cmd = 0xAF;
////  env_com.len = 0x2F;
////  env_com.horas = 15;
////  env_com.minutos = 20;
////  env_com.segundos = 15;
////  env_com.lumninosidad = 35000;
////  env_com.lumninosidad_ref = 20000;
////  env_com.ct_pwm = 80;
////  
////  osMessageQueuePut(mid_MsgQueue_PRINC_COM, &env_com, 0U, 0U);
////  
////  osDelay(3000);
////  
////  // Enviamos una respuesta al comando BORRAR MEDIDA [0x9F]
////  env_com.cmd = 0x9F;
////  env_com.len = 0x04;
////  env_com.horas = 0;
////  env_com.minutos = 0;
////  env_com.segundos = 0;
////  env_com.lumninosidad = 0;
////  env_com.lumninosidad_ref = 0;
////  env_com.ct_pwm = 0;
////  
////  osMessageQueuePut(mid_MsgQueue_PRINC_COM, &env_com, 0U, 0U);
////  
////  osDelay(3000);
//  
//  //osThreadFlagsWait(S_MASK_RECEIVE, osFlagsWaitAny, osWaitForever);
//  status_com = osMessageQueueGet(mid_MsgQueue_COM_PRINC, &rec_com, NULL, 0U);
//  
//  if(status_com == osOK){
//  
//  switch(rec_com.cmd){
//      case 0x20:
//        // ENVIARLO AL TERATERM COMO RESPUESTA
//        env_com.cmd = 0xDF;
//        env_com.horas = rec_com.hora;
//        env_com.minutos = rec_com.minutos;
//        env_com.segundos = rec_com.segundos;
//        osMessageQueuePut(mid_MsgQueue_PRINC_COM, &env_com, 0U, 0U);
//      
//        // ACTUALIZAR LOS DATOS QUE HAN LLEGADO
//        horas = rec_com.hora;
//        minutos = rec_com.minutos;
//        segundos = rec_com.segundos;
//      
//        // MOSTRAR EN EL LCD
//        //   env_lcd.modo = M_COM;
//        //env_lcd.ct_pwm = env_pwm.pulse;
//        //env_lcd.temp_med = rec_pot.lumninosidad_refida_potenciometro1_med;
//        //env_lcd.temp_ref = rec_pot.lumninosidad_refida_potenciometro2_ref;
//        //   env_lcd.segundos = rec_com.segundos;
//        //   env_lcd.minutos = rec_com.minutos;
//        //   env_lcd.hora = rec_com.hora;
//        // ATENCION PUEDE SER QUE TENGAMOS QUE PONER EL RELOJ FIJO EN ESTE MODO Y QUE LUEGO SIGA CONTANDO DESDE OTRO
//      
//        //osMessageQueuePut(mid_MsgQueue_LCD, &env_lcd, 0U, 0U);
//            
//      break;
//      
//      case 0x25:
//        env_com.cmd = 0xDA;
//          env_com.lumninosidad = rec_com.lumninosidad;
//        osMessageQueuePut(mid_MsgQueue_PRINC_COM, &env_com, 0U, 0U);
//      
//        lum = rec_com.lumninosidad;
//      
//        // MOSTRAR EN EL LCD
//        //env_lcd.modo = M_COM;
//        //env_lcd.temp_ref = Tr;
//      
//        //osMessageQueuePut(mid_MsgQueue_LCD, &env_lcd, 0U, 0U);
//      
//      break;
//      
//      case 0x55:
////        osMessageQueueGet(mid_MsgQueue_buf_circ, &sacar_obj, NULL, osWaitForever);
////        env_com.cmd = 0xAF;
////        env_com.len = 0x25;
////        env_com.horas = sacar_obj.hora;
////        env_com.minutos = sacar_obj.minutos;
////        env_com.segundos = sacar_obj.segundos;
////        env_com.lumninosidad = sacar_obj.temp_ref;
////        env_com.lumninosidad_ref = sacar_obj.temp_med;
////        env_com.ct_pwm = sacar_obj.ct_pwm;
////        osMessageQueuePut(mid_MsgQueue_PRINC_COM, &env_com, 0U, 0U);
//      
//      break;
//      
//      case 0x60:
////        osMessageQueueReset(mid_MsgQueue_buf_circ);
////        env_com.cmd = 0x9F;
////        env_com.len = 0x04;
////        osMessageQueuePut(mid_MsgQueue_PRINC_COM, &env_com, 0U, 0U);
//      break;
//  }
//}// if(status_com == osOK)
//  //osMessageQueueReset(&env_com);
//}
