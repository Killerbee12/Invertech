#include "com.h"

/*----------------------------------------------------------------------------
 *      Thread 1 'Thread_Name': Sample thread
 *---------------------------------------------------------------------------*/

extern ARM_DRIVER_USART Driver_USART3;
static ARM_DRIVER_USART *UARTdrv = &Driver_USART3;

/* Threads */
osThreadId_t tid_Slave_Com;                        // thread id
osThreadId_t tid_Com_Slave;                        // thread id

/* Queues */
osMessageQueueId_t mid_Com_Slave_MsgQueue;
MSGQUEUE_OBJ_COMS rx_comands;

extern osMessageQueueId_t mid_Slave_Com_MsgQueue;
MSGQUEUE_OBJ_MEAS rx_Meas;

/* Functions prototypes */
int Init_Com_Slave_Queue (void);
void Th_Slave_Com (void *argument);                   // thread function
void Th_Com_Slave (void *argument);                   // thread function

/* Variables */
uint32_t v_rtd;
double hum;
float luz;
int aq;
float aqLvl;
uint32_t v_crnt;
static bool uart_initialized = false;
uint8_t commandrx;

//Arrays recpecion y transmision
uint8_t DATATx[40];

int Init_ThCom (void) {
 
  /* Hilo encargado de enviar info al PC */
  tid_Slave_Com = osThreadNew(Th_Slave_Com, NULL, NULL);
  if (tid_Slave_Com == NULL) {
    return(-1);
  }
  
  /* Hilo encargado de recibir info del PC */
  tid_Com_Slave = osThreadNew(Th_Com_Slave, NULL, NULL);
  if (tid_Com_Slave == NULL) {
    return(-1);
  }
  
  UART_Init();
  Init_Com_Slave_Queue();
  
  return(0);
}

int Init_Com_Slave_Queue (void){
  
  mid_Com_Slave_MsgQueue = osMessageQueueNew(COM_SLAVE_MSG_QUEUE, sizeof(MSGQUEUE_OBJ_COMS), NULL);
  if(mid_Com_Slave_MsgQueue == NULL){
    return -1;
  }
  
  return (0);
  
}

//Recibimos las medidas del Slave
void Th_Slave_Com (void *argument) {
  
  int i=0;
  
  while (1) {
    // Insert thread code here...
    osMessageQueueGet(mid_Slave_Com_MsgQueue, &rx_Meas, NULL, NULL);
    v_rtd = rx_Meas.Voltaje_RTD;
    hum = rx_Meas.humidity;
    luz = rx_Meas.luminosity;
    aq = rx_Meas.aquaLevel;
    v_crnt = rx_Meas.Voltaje_CONSUMPTION;
    
    				osThreadFlagsWait(ARM_USART_EVENT_RECEIVE_COMPLETE, osFlagsWaitAny, osWaitForever);
        
        memset(DATATx, 0xFF, sizeof(DATATx));
			
				switch (commandrx) {
            case 0x02: { // Temperatura
//                float tempC = (rand() % (3001 - 1500) + 1500) / 100.0f;
//                uint16_t tempInt = (uint16_t)(tempC * 100);
                DATATx[0] = (uint8_t)(v_rtd >> 24) && 0xFF;
                DATATx[1] = (uint8_t)(v_rtd >> 16) && 0xFF;
                DATATx[2] = (uint8_t)(v_rtd >> 8)  && 0xFF;
                DATATx[3] = (uint8_t)(v_rtd & 0xFF);
                printf("[UART TX] Temperatura: 0x%04X ºC(en hexadecimal)\n", v_rtd);
                break;
            }

            case 0x03: { // Humedad
//                int score = rand() % 501;
//                const char *IAQ;

//                if (score >= 301) IAQ = "Hazardous";
//                else if (score >= 201) IAQ = "Very Unhealthy";
//                else if (score >= 176) IAQ = "Unhealthy";
//                else if (score >= 151) IAQ = "Unhealthy for Sensitive Groups";
//                else if (score >= 51) IAQ = "Moderate";
//                else IAQ = "Good";

//                strncpy((char*)&DATATx[6], IAQ, 33);  // Dejar espacio hasta byte 39
                uint16_t humxd = (uint16_t)hum ;
                DATATx[8] = (uint8_t)(humxd >> 8);
                DATATx[9] = (uint8_t)(humxd & 0xFF);
                printf("[UART TX] IAQ Score: %d \n", aq);
                break;
            }

            case 0x04: { // Corriente
//                float current = (rand() % 121) / 100.0f;
//                uint16_t currentInt = (uint16_t)(current * 100);
                DATATx[4] = (uint8_t)(v_crnt >> 24) && 0xFF;
                DATATx[5] = (uint8_t)(v_crnt >> 16) && 0xFF;
                DATATx[6] = (uint8_t)(v_crnt >> 8)  && 0xFF;
                DATATx[7] = (uint8_t)(v_crnt & 0xFF);
                
                printf("[UART TX] Corriente: 0x%04X A(en hexdecimal)\n", v_crnt);
                break;
            }

            case 0x05: { // Lux
//                uint16_t lux = rand() % 65535 + 1;
                uint16_t lux = (uint16_t)luz ;
                DATATx[10] = (uint8_t)(lux >> 8);
                DATATx[11] = (uint8_t)(lux & 0xFF);
                printf("[UART TX] Lux: 0x%04X lx(en hexadecimal)\n", lux);
                break;
            }

            case 0x01: { // Todos los datos
                // Temperatura
//                float tempC = (rand() % (3001 - 1500) + 1500) / 100.0f;
//                uint16_t tempInt = (uint16_t)(tempC * 100);
//                DATATx[0] = (uint8_t)(tempInt >> 8);
//                DATATx[1] = (uint8_t)(tempInt & 0xFF);
                DATATx[0] = (uint8_t)(v_rtd >> 24) && 0xFF;
                DATATx[1] = (uint8_t)(v_rtd >> 16) && 0xFF;
                DATATx[2] = (uint8_t)(v_rtd >> 8)  && 0xFF;
                DATATx[3] = (uint8_t)(v_rtd & 0xFF);
                // Corriente
//                float current = (rand() % 121) / 100.0f;
//                uint16_t currentInt = (uint16_t)(current * 100);
//                DATATx[2] = (uint8_t)(currentInt >> 8);
//                DATATx[3] = (uint8_t)(currentInt & 0xFF);
                DATATx[4] = (uint8_t)(v_crnt >> 24) && 0xFF;
                DATATx[5] = (uint8_t)(v_crnt >> 16) && 0xFF;
                DATATx[6] = (uint8_t)(v_crnt >> 8)  && 0xFF;
                DATATx[7] = (uint8_t)(v_crnt & 0xFF);
                // Lux
//                uint16_t lux = rand() % 65535 + 1;
//                DATATx[4] = (uint8_t)(lux >> 8);
//                DATATx[5] = (uint8_t)(lux & 0xFF);
                uint16_t lux = (uint16_t)luz ;
                DATATx[10] = (uint8_t)(lux >> 8);
                DATATx[11] = (uint8_t)(lux & 0xFF);

                // Humedad
//                int score = rand() % 501;
//                const char *IAQ;

//                if (score >= 301) IAQ = "Hazardous";
//                else if (score >= 201) IAQ = "Very Unhealthy";
//                else if (score >= 176) IAQ = "Unhealthy";
//                else if (score >= 151) IAQ = "Unhealthy for Sensitive Groups";
//                else if (score >= 51) IAQ = "Moderate";
//                else IAQ = "Good";

//                strncpy((char*)&DATATx[6], IAQ, 32); // dejar los últimos 2 bytes libres
                uint16_t humxd = (uint16_t)hum ;
                DATATx[8] = (uint8_t)(humxd >> 8);
                DATATx[9] = (uint8_t)(humxd & 0xFF);
                // Nivel de agua
//                float water = (rand() % 10000) / 100.0f;
//                uint16_t waterInt = (uint16_t)(water * 100);
                uint16_t waterInt = (uint16_t)(aq * 100);
                
                DATATx[12] = (uint8_t)(waterInt >> 8);
                DATATx[13] = (uint8_t)(waterInt & 0xFF);

//                printf("[UART TX] Todo enviado: %.2f ºC, %.2f A, %u lx, %s, %.2f %% agua\n",
//                    tempC, current, lux, IAQ, water);
                break;
            }
            
            case 0xAA: {
//              if(i==0){
//								osThreadSuspend(TID_UartRx);
//								osThreadSuspend(TID_UartTx);
//               	ETH_PhyEnterPowerDownMode();
//								SleepMode_Measure();
//								osThreadResume(TID_UartRx);
//								osThreadResume(TID_UartTx);

//								Init_Led();
//								UART_Init();
//                i++;
//                
//              }else{
//                printf("[UART SLEEP] Hemos salido del modo bajo consumo");
//              }
                
              
              
              
            }

            default:
                printf("[UART TX] Comando desconocido: 0x%02X\n", commandrx);
                break;
						
					}
						
						if (UART_SendData(DATATx) != ARM_DRIVER_OK) {
            printf("[UART TX] Error al enviar respuesta\n");
        }
				
        osDelay(100);
    // osThreadYield();                            // suspend thread
  }
}

//Aqquí enviamos el comando al Slave
void Th_Com_Slave (void *argument) {
    
    osDelay(2000); // Tiempo para asegurar que todo esté inicializado
    int aux=0;
    while (1) {
        // Esperar comando
        if (UART_ListenCommand(&commandrx) == ARM_DRIVER_OK) {
            printf("[UART] Comando recibido: [0x%02X]\n", commandrx);
        } else {
            printf("Error al recibir comando\n");
        }
        
        osThreadFlagsWait(ARM_USART_EVENT_SEND_COMPLETE, osFlagsWaitAny, osWaitForever);
        
        osDelay(30);
    }
}

/* Funciones UART */
void USART_Callback(uint32_t event) {
    if (event & ARM_USART_EVENT_RECEIVE_COMPLETE) {
        osThreadFlagsSet(tid_Slave_Com, ARM_USART_EVENT_RECEIVE_COMPLETE);
				osThreadFlagsSet(tid_Com_Slave, ARM_USART_EVENT_RECEIVE_COMPLETE);
        printf("[UART CALLBACK] Comando recibido\n");
    }

    if (event & ARM_USART_EVENT_SEND_COMPLETE) {
				osThreadFlagsSet(tid_Com_Slave, ARM_USART_EVENT_SEND_COMPLETE);
				osThreadFlagsSet(tid_Slave_Com, ARM_USART_EVENT_SEND_COMPLETE);
        printf("[UART CALLBACK] Respuesta enviada al master\n\n");
    }
}


void UART_Init(void) {
    // 1. Inicialización 
    int32_t status; 
	
		status = UARTdrv->Initialize(USART_Callback);  
    if(status != ARM_DRIVER_OK) {
        printf("[UART] Error en Initialize: %d\n", status);
        return;
    }
    // 2. Encender el periférico 
    status = UARTdrv->PowerControl(ARM_POWER_FULL);
    if(status != ARM_DRIVER_OK) {
        printf("[UART] Error en PowerControl: %d\n", status);
        return;
    }
		
		
    // 3. Configurar parámetros UART 
    status = UARTdrv->Control(
        ARM_USART_MODE_ASYNCHRONOUS |  // Modo UART (asíncrono)
        ARM_USART_DATA_BITS_8      |   // 8 bits de datos
        ARM_USART_PARITY_NONE      |   // Sin paridad
        ARM_USART_STOP_BITS_1      |   // 1 bit de parada
        ARM_USART_FLOW_CONTROL_NONE,   // Sin control de flujo
        115200                         // Baudrate 
    );
	
		if(status == ARM_DRIVER_OK) {
        printf("[UART] Inicializado correctamente a 115200 baudios\n");
        uart_initialized = true;
    } else {
        printf("[UART] Error en Control: %d\n", status);
    }
		
		// 4. Habilitar TX y RX
    status = UARTdrv->Control(ARM_USART_CONTROL_TX, 1);
    if (status != ARM_DRIVER_OK) {
        printf("[UART] Error al habilitar TX: %d\n", status);
        return;
    }
			// Habilitar interrupción por recepción usando el callback (no IRQ directa)
    status = UARTdrv->Control(ARM_USART_CONTROL_RX, 1);
    if (status != ARM_DRIVER_OK) {
        printf("[UART] Error al habilitar RX: %d\n", status);
        return;
    }
		
		NVIC_EnableIRQ(USART3_IRQn);
		

}

int32_t UART_ListenCommand(uint8_t* command_buffer) {
    if (!uart_initialized) {
        printf("[UART] Error: No inicializado antes de recibir comando\n");
        return ARM_DRIVER_ERROR;
    }
    printf("[UART] Esperando comando...\n");

    int32_t result = UARTdrv->Receive(command_buffer, 1);
    if (result != ARM_DRIVER_OK) {
        printf("[UART] Error al iniciar recepción del comando: %d\n", result);
        return result;
    }

		osThreadFlagsWait(ARM_USART_EVENT_RECEIVE_COMPLETE, osFlagsWaitAny, osWaitForever);

    
    return ARM_DRIVER_OK;
}

int32_t UART_SendData(uint8_t* datatx) {
    if (!uart_initialized) {
        printf("[UART] Error: No inicializado antes de enviar temperatura\n");
        return ARM_DRIVER_ERROR;
    }


    int32_t result = UARTdrv->Send(datatx, 40);
    if (result != ARM_DRIVER_OK) {
        printf("[UART] Error al enviar temperatura: %d\n", result);
        return result;
    }

		osThreadFlagsWait(ARM_USART_EVENT_SEND_COMPLETE, osFlagsWaitAny, osWaitForever);

    return ARM_DRIVER_OK;
}
