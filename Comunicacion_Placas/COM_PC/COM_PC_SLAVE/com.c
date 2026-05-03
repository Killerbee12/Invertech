#include "com.h"
#include "Driver_USART.h"
#include <stdio.h>
#include <string.h>

/*----------------------------------------------------------------------------
 *      Thread 1 'Thread_Name': Sample thread
 *---------------------------------------------------------------------------*/
 
 #define MSGQUEUE_OBJECTS 1
 #define ASCII 0x30
 
// DRIVER PARA USART 
extern ARM_DRIVER_USART Driver_USART3;
static ARM_DRIVER_USART * USARTdrv = &Driver_USART3;

osThreadId_t tid_ThRX;                        // thread id
osThreadId_t tid_ThTX;

osMessageQueueId_t mid_MsgQueue_Enviar_Master;           // msgQueue
osMessageQueueId_t mid_MsgQueue_Recibir_Master;

void ThRX (void *argument);                   // thread function
void ThTX (void *argument);

// En el principal, las variables se llamaran t_comR y r_comT

// VARIABLES PARA GUARDAR LA INFORMACION ENTRE PC-PRINCIPAL
uint8_t buf_rx[3];
char trama[120];
//uint8_t buf[12];
uint8_t buf;
int i = 0;
bool tramaCompleta = false;

Medidas env_M;
Recibir_Master rec_M;
 
 void Init_leds(void);
 
 int Init_Thcom (void) {
  
  // Lo inicializo aqui para que ambos hilos puedan usarlo
   // Habilito un hilo y luego otro para comprobar su funcionamiento por separado (PRESTAR ATENCION A LOS FLAGS, ALGUNO HAY QUE COMENTAR)
  
  tid_ThRX = osThreadNew(ThRX, NULL, NULL);
  if (tid_ThRX == NULL) {
    return(-1);
  }
  
  tid_ThTX = osThreadNew(ThTX, NULL, NULL);
  if (tid_ThTX == NULL) {
    return(-1);
  }
  
  mid_MsgQueue_Enviar_Master = osMessageQueueNew(MSGQUEUE_OBJECTS, sizeof(Medidas), NULL);
  if (mid_MsgQueue_Enviar_Master == NULL) {
    ; // Message Queue object not created, handle failure
  }
  
  mid_MsgQueue_Recibir_Master = osMessageQueueNew(MSGQUEUE_OBJECTS, sizeof(Recibir_Master), NULL);
  if (mid_MsgQueue_Recibir_Master == NULL) {
    ; // Message Queue object not created, handle failure
  }
 
  return(0);
}

// THREAD PARA TRANSMITIR INF. TX
void ThTX (void *argument) {  // GET - SEND
  
	// SLAVE TRANSMIT
  uint8_t i = 0;
  osStatus_t status;
  Init_USART();
  //USARTdrv->Send("Comunicacion HILO-TERATERM-SLAVE\n\r", 34);
  //osThreadFlagsWait(S_MASK_SEND, osFlagsWaitAny, osWaitForever);
 
  while (1) {
    status = osMessageQueueGet(mid_MsgQueue_Recibir_Master, &env_M, NULL, 0U);
    if(status == osOK){
      osThreadFlagsWait(S_MASK_RECEIVE, osFlagsWaitAny, osWaitForever);   // Se activa cuando se recibe una trama del teraterm (comentar si solo pruebo el hilo de recepcion)
      formar_trama();
      //osMessageQueueReset(&rec_princ);
    }
    
    //osDelay(5000);
    
    osThreadYield();                            // suspend thread   NO COMENTARLO NUNCA
  }
}
// THREAD PARA RECIBIR INF. RX
void ThRX (void *argument) {
	
	// SLAVE RECEIVE
  Init_USART();
	Init_leds();
  //USARTdrv->Send("Comunicacion HILO-TERATERM\n\r", 34);
  //osThreadFlagsWait(S_MASK_SEND, osFlagsWaitAny, osWaitForever);
 
  while (1) {
		recibir_trama();
		
    osThreadYield();                            // suspend thread
  }
}

void formar_trama(void){
  char str[120];    // Cuidado con el tamaño
  
  switch(env_M.cmd){
    case TEMPERATURA:
      sprintf(str, "0x%X 0x%X Temp: %.2f C 0x%X \n\r",
              SOH, env_M.cmd, env_M.temperatura, EOT);
    break;
    
    case HUMEDAD:
      sprintf(str, "0x%X 0x%X Humedad: %.2f%% 0x%X \n\r",
              SOH, env_M.cmd, env_M.humedad, EOT);
    break;
    
    case LUMINOSIDAD:
      sprintf(str, "0x%X 0x%X Lum: %.2f lx 0x%X \n\r",
              SOH, env_M.cmd,
              env_M.lumninosidad, EOT);
    break;
    
    case CONSUMO:
      sprintf(str, "0x%X 0x%X Consumo: %.2f 0x%X \n\r",
              SOH, env_M.cmd, env_M.consumo, EOT); // Completar si defines campo de consumo
    break;
    
    case IAQ:
      sprintf(str, "0x%X 0x%X IAQ: %s 0x%X \n\r",
              SOH, env_M.cmd, env_M.iaq, EOT);
    break;
    
    case ACCION_ACK:
      sprintf(str, "0x%X 0x%X ACK: 0x%X 0x%X \n\r",
              SOH, env_M.cmd, env_M.accion_ack, EOT);
    break;
    
    case ALL_MEAS:
      sprintf(str,
        "0x%X\n"
		    "0x%X\n"
        "Temp: %.2f C\n"
        "Hum: %.2f%%\n"
        "Lum: %.2f lx\n"
        "IAQ: %s\n"
		    "Cons: %.2f\n" 	
        "0x%X \n\r",
		    SOH,
        env_M.cmd,
        env_M.temperatura,
        env_M.humedad,
        env_M.lumninosidad,
        env_M.iaq,
		    env_M.consumo,
        EOT
      );
    break;
  }
  
  USARTdrv->Send(str, strlen(str));
  osThreadFlagsWait(S_MASK_SEND, osFlagsWaitAny, osWaitForever);
}

void iniciando_comunicacion(void){
  char str[120];
  uint8_t trama[3] = {SOH, 0x01, EOT};
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_SET);
  
  if (recibir_trama_char() == true){
    sprintf(str, "0x%X 0x%X 0x%X  \n\r", trama[0], trama[1], trama[2]);
    USARTdrv->Send(str, strlen(str));
    osThreadFlagsWait(S_MASK_SEND, osFlagsWaitAny, osWaitForever);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_RESET);
    osDelay(6000);
    USARTdrv->Send("Comunicacion INICIADA\n\r", 34);
    osThreadFlagsWait(S_MASK_SEND, osFlagsWaitAny, osWaitForever);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_SET);
  }
}
//void enviar_principal(void){
//  //uint8_t buf;
//  //uint8_t buf_rx[12];
//  int transfer_complete = 0;
//  
//  while(transfer_complete == 0)
//    transfer_complete = recibir_trama();
//  //buf_rx[0] = buf;
//  
//  
//  if(transfer_complete){
//    //buf_rx[0] = buf;
//    //if(i > 0){
//      //buf_rx[1] = buf;
//      switch(buf_rx[1]){
//        case 0x20:
//          env_princ.cmd = 0x20;
//          hora_ASCII();
//          osMessageQueuePut(mid_MsgQueue_Enviar_Master, &env_princ, 0U, 0U);
//        break;
//        
//        case 0x25:
//          env_princ.cmd = 0x25;
//          lum_ASCII();
//          osMessageQueuePut(mid_MsgQueue_Enviar_Master, &env_princ, 0U, 0U);
//        break;
//        
//        case 0x55:
//          env_princ.cmd = 0x55;
//          osMessageQueuePut(mid_MsgQueue_Enviar_Master, &env_princ, 0U, 0U);
//        break;
//        
//        case 0x60:
//          // borrar??
//          env_princ.cmd = 0x60;
//          osMessageQueuePut(mid_MsgQueue_Enviar_Master, &env_princ, 0U, 0U);
//        break;
//       }// switch
//       //memset(buf_rx, 0, sizeof(buf_rx));
//       //osMessageQueueReset(&env_princ);
//     }// transfer_complete
//}
//}

int recibir_trama_char(void){
  
  for(i = 0; i<120; i++){
    USARTdrv->Receive(&trama[i], 1);
    osThreadFlagsWait(S_MASK_RECEIVE, osFlagsWaitAny, osWaitForever);
  }

  return strcmp("Iniciando comunicacion....", trama);
}
void recibir_trama (void){
  
  USARTdrv->Receive(&buf, 1);
  uint32_t statusFlag = osThreadFlagsWait(S_MASK_RECEIVE, osFlagsWaitAny, osWaitForever);
 
	if(statusFlag == ARM_USART_EVENT_RECEIVE_COMPLETE & tramaCompleta == false){
		if(buf == SOH){
			i = 0;
			buf_rx[i] = buf;
			i++;
		}else{
			if(buf == EOT){
				buf_rx[i] = buf;
				i = 0;
				tramaCompleta = true;
				//osDelay(1000);
				//memset(buf_rx, 0x00, sizeof(buf_rx));
			}else{
				buf_rx[i] = buf;
				i++;
			}
		}
	}
	memset(&buf, 0x00, sizeof(buf));
  
//    buf_rx[0] = buf[0];
//    buf_rx[1] = buf[1];
//    buf_rx[2] = buf[2];
//    buf_rx[3] = buf[3];
//    buf_rx[4] = buf[4];
//    buf_rx[5] = buf[5];
//    buf_rx[6] = buf[6];
//    buf_rx[7] = buf[7];
//    buf_rx[8] = buf[8];
//    buf_rx[9] = buf[9];
//    buf_rx[10] = buf[10];
//    buf_rx[11] = buf[11];
  
  //memset(buf, 0, sizeof(buf));
    //buf_rx[12] = buf[12];
  
  //return buf;
    
//    if(buf[0] == 0x01){
//      for(int i = 0; buf[i] == 0xFE; i++){
//        buf_rx[i] = buf[i];
//      }
//    }else
//        HAL_GPIO_WritePin(GPIOD, GPIO_PIN_13, GPIO_PIN_RESET);      
  
  
//  for(i = 0; buf_rx[0] != 0x01 || buf_rx[i] == 0xFE || i < 12; i++){
//    USARTdrv->Receive(&buf, 1);
//    osThreadFlagsWait(S_MASK_RECEIVE, osFlagsWaitAny, osWaitForever);
//    buf_rx[i] = buf;
//  }
}

void Init_leds(void){
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  
// RGB -- VERDE
  GPIO_InitTypeDef led_G = {
   .Pin = GPIO_PIN_12,
   .Mode = GPIO_MODE_OUTPUT_PP,
   .Pull = GPIO_NOPULL,
   .Speed = GPIO_SPEED_FREQ_LOW
 };   
  
 HAL_GPIO_Init(GPIOD, &led_G);
 HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, GPIO_PIN_SET);
 
 // RGB -- AZUL
  GPIO_InitTypeDef led_A = {
   .Pin = GPIO_PIN_11,
   .Mode = GPIO_MODE_OUTPUT_PP,
   .Pull = GPIO_NOPULL,
   .Speed = GPIO_SPEED_FREQ_LOW
 };   
  
 HAL_GPIO_Init(GPIOD, &led_A);
 HAL_GPIO_WritePin(GPIOD, GPIO_PIN_11, GPIO_PIN_SET);
 
  // RGB -- ROJO
 GPIO_InitTypeDef led_R = {
   .Pin = GPIO_PIN_13,
   .Mode = GPIO_MODE_OUTPUT_PP,
   .Pull = GPIO_NOPULL,
   .Speed = GPIO_SPEED_FREQ_LOW
 }; 
 
 HAL_GPIO_Init(GPIOD, &led_R);
 HAL_GPIO_WritePin(GPIOD, GPIO_PIN_13, GPIO_PIN_SET);
 
 // LEDS PLACA STM32
 // LED1 - VERDE
 GPIO_InitTypeDef led_led1 = {
   .Pin = GPIO_PIN_0,
   .Mode = GPIO_MODE_OUTPUT_PP,
   .Pull = GPIO_NOPULL,
   .Speed = GPIO_SPEED_FREQ_LOW
 }; 
 
 HAL_GPIO_Init(GPIOB, &led_led1);
 HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET);
 
 // LED2 - AZUL
 GPIO_InitTypeDef led_led2 = {
   .Pin = GPIO_PIN_7,
   .Mode = GPIO_MODE_OUTPUT_PP,
   .Pull = GPIO_NOPULL,
   .Speed = GPIO_SPEED_FREQ_LOW
 }; 
 
 HAL_GPIO_Init(GPIOB, &led_led2);
 HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_RESET);
 
 // LED3 - ROJO
 GPIO_InitTypeDef led_led3 = {
   .Pin = GPIO_PIN_14,
   .Mode = GPIO_MODE_OUTPUT_PP,
   .Pull = GPIO_NOPULL,
   .Speed = GPIO_SPEED_FREQ_LOW
 }; 
 
 HAL_GPIO_Init(GPIOB, &led_led3);
 HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, GPIO_PIN_RESET);
  
}
/*--------------------------------------------------------------------------
 *                               USART
 *--------------------------------------------------------------------------*/

void myUSART_callback(uint32_t event){
	
	uint32_t mask;
	mask = ARM_USART_EVENT_TRANSFER_COMPLETE |
	ARM_USART_EVENT_SEND_COMPLETE |
	ARM_USART_EVENT_TX_COMPLETE ;
	
  if (event & mask) {
    /* Success: Wakeup Thread */
    osThreadFlagsSet(tid_ThTX, S_MASK_SEND);
    
  }
  if (event & ARM_USART_EVENT_RECEIVE_COMPLETE){
    osThreadFlagsSet(tid_ThRX, S_MASK_RECEIVE);
    osThreadFlagsSet(tid_ThTX, S_MASK_RECEIVE);
    //osThreadFlagsSet(tid_Thread, S_MASK_RECEIVE);
    //HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_0);
    
  }
	
	if (event & ARM_USART_EVENT_SEND_COMPLETE){
		osThreadFlagsSet(tid_ThTX, S_MASK_SEND);
		osThreadFlagsSet(tid_ThRX, S_MASK_SEND);
	}
		
}

void Init_USART(void){
	
	/*Initialize the USART driver */
  USARTdrv->Initialize(myUSART_callback);
  /*Power up the USART peripheral */
  USARTdrv->PowerControl(ARM_POWER_FULL);
  /*Configure the USART to 4800 Bits/sec */
  USARTdrv->Control(ARM_USART_MODE_ASYNCHRONOUS |
                    ARM_USART_DATA_BITS_8 |
                    ARM_USART_PARITY_NONE |
                    ARM_USART_STOP_BITS_1 |
                    ARM_USART_FLOW_CONTROL_NONE, 115200);
     
  /* Enable Receiver and Transmitter lines */
  USARTdrv->Control (ARM_USART_CONTROL_TX, 1);
  USARTdrv->Control (ARM_USART_CONTROL_RX, 1);
  
  Init_leds();
	
}

//void Init_led_R (void){
//  
//  __HAL_RCC_GPIOD_CLK_ENABLE();
//  
//  // LED 3 - PULSACION LARGA  -- ROJO
// GPIO_InitTypeDef led_ld3 = {
//   .Pin = GPIO_PIN_13,
//   .Mode = GPIO_MODE_OUTPUT_PP,
//   .Pull = GPIO_NOPULL,
//   .Speed = GPIO_SPEED_FREQ_LOW
// }; 
// 
// HAL_GPIO_Init(GPIOD, &led_ld3);
// HAL_GPIO_WritePin(GPIOD, GPIO_PIN_13, GPIO_PIN_SET);
// 
//}

/***********************************************/
/*
+---------------------+-----------+------------+--------+
| Character           | Decimal   | Hexadecimal| Binary |
+---------------------+-----------+------------+--------+
| NUL (null)          | 0         | 00         | 00000000 |
| SOH (start of header)| 1         | 01         | 00000001 |
| STX (start of text)  | 2         | 02         | 00000010 |
| ETX (end of text)    | 3         | 03         | 00000011 |
| EOT (end of transmit)| 4         | 04         | 00000100 |
| ENQ (enquiry)        | 5         | 05         | 00000101 |
| ACK (acknowledge)    | 6         | 06         | 00000110 |
| BEL (bell)           | 7         | 07         | 00000111 |
| BS  (backspace)      | 8         | 08         | 00001000 |
| HT  (horizontal tab) | 9         | 09         | 00001001 |
| LF  (line feed)      | 10        | 0A         | 00001010 |
| VT  (vertical tab)   | 11        | 0B         | 00001011 |
| FF  (form feed)      | 12        | 0C         | 00001100 |
| CR  (carriage return)| 13        | 0D         | 00001101 |
| SO  (shift out)      | 14        | 0E         | 00001110 |
| SI  (shift in)       | 15        | 0F         | 00001111 |
| DLE (data link escape)| 16       | 10         | 00010000 |
| DC1 (device control 1)| 17       | 11         | 00010001 |
| DC2 (device control 2)| 18       | 12         | 00010010 |
| DC3 (device control 3)| 19       | 13         | 00010011 |
| DC4 (device control 4)| 20       | 14         | 00010100 |
| NAK (negative ack.)  | 21       | 15         | 00010101 |
| SYN (synchronous idle)| 22       | 16         | 00010110 |
| ETB (end of trans. blk)| 23      | 17         | 00010111 |
| CAN (cancel)         | 24        | 18         | 00011000 |
| EM  (end of medium)  | 25        | 19         | 00011001 |
| SUB (substitute)     | 26        | 1A         | 00011010 |
| ESC (escape)         | 27        | 1B         | 00011011 |
| FS  (file separator) | 28        | 1C         | 00011100 |
| GS  (group separator)| 29        | 1D         | 00011101 |
| RS  (record separator)| 30       | 1E         | 00011110 |
| US  (unit separator) | 31        | 1F         | 00011111 |
| Space               | 32        | 20         | 00100000 |
| !                   | 33        | 21         | 00100001 |
| "                   | 34        | 22         | 00100010 |
| #                   | 35        | 23         | 00100011 |
| $                   | 36        | 24         | 00100100 |
| %                   | 37        | 25         | 00100101 |
| &                   | 38        | 26         | 00100110 |
| '                   | 39        | 27         | 00100111 |
| (                   | 40        | 28         | 00101000 |
| )                   | 41        | 29         | 00101001 |
| *                   | 42        | 2A         | 00101010 |
| +                   | 43        | 2B         | 00101011 |
| ,                   | 44        | 2C         | 00101100 |
| -                   | 45        | 2D         | 00101101 |
| .                   | 46        | 2E         | 00101110 |
| /                   | 47        | 2F         | 00101111 |
| 0                   | 48        | 30         | 00110000 |
| 1                   | 49        | 31         | 00110001 |
| 2                   | 50        | 32         | 00110010 |
| 3                   | 51        | 33         | 00110011 |
| 4                   | 52        | 34         | 00110100 |
| 5                   | 53        | 35         | 00110101 |
| 6                   | 54        | 36         | 00110110 |
| 7                   | 55        | 37         | 00110111 |
| 8                   | 56        | 38         | 00111000 |
| 9                   | 57        | 39         | 00111001 |
| :                   | 58        | 3A         | 00111010 |
| ;                   | 59        | 3B         | 00111011 |
| <                   | 60        | 3C         | 00111100 |
| =                   | 61        | 3D         | 00111101 |
| >                   | 62        | 3E         | 00111110 |
| ?                   | 63        | 3F         | 00111111 |
| @                   | 64        | 40         | 01000000 |
| A                   | 65        | 41         | 01000001 |
| B                   | 66        | 42         | 01000010 |
| C                   | 67        | 43         | 01000011 |
| D                   | 68        | 44         | 01000100 |
| E                   | 69        | 45         | 01000101 |
| F                   | 70        | 46         | 01000110 |
| G                   | 71        | 47         | 01000111 |
| H                   | 72        | 48         | 01001000 |
| I                   | 73        | 49         | 010
*/
