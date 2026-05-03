#include "com.h"

extern ARM_DRIVER_USART Driver_USART3;
static ARM_DRIVER_USART *UARTdrv = &Driver_USART3;

/* Threads */
osThreadId_t tid_Slave_Com; // Hilo para enviar datos al PC
osThreadId_t tid_Com_Slave; // Hilo para recibir comandos del PC

/* Colas de mensajes */
osMessageQueueId_t mid_Com_Slave_MsgQueue;
MSGQUEUE_OBJ_COMS rx_comands;

extern osMessageQueueId_t mid_Slave_Com_MsgQueue;
MSGQUEUE_OBJ_MEAS rx_Meas;

/* Functions prototypes */
int Init_Com_Slave_Queue (void);
void Th_Slave_Com (void *argument);                   // thread function
void Th_Com_Slave (void *argument);                   // thread function

/* Variables de medición */
uint16_t v_rtd; 													// Voltaje RTD (Temperatura)
double hum;																// Humedad
float luz;																// Luminosidad (Lux)
int aq;																		// Calidad del aire
float aqLvl;															// Nivel de agua
uint16_t v_crnt;													// Voltaje de consumo

/* UART */
static bool uart_initialized = false;			//Boleano para depurar
uint8_t commandrx;												//Comando que se recibe desde la Placa A(Master)
extern uint8_t commandrx;
uint8_t DATATx[12];												//Array recpecion y transmision

int Init_ThCom (void) {
 
  /* Hilo encargado de enviar info al PC */
  tid_Slave_Com = osThreadNew(Th_Slave_Com, NULL, NULL);		// Hilo de transmisión
  if (tid_Slave_Com == NULL) {
    return(-1);
  }
  
  /* Hilo encargado de recibir info del PC */
  tid_Com_Slave = osThreadNew(Th_Com_Slave, NULL, NULL);		// Hilo de recepción
  if (tid_Com_Slave == NULL) {
    return(-1);
  }
  
  UART_Init();								// Inicializa el periférico UART
  Init_Com_Slave_Queue();			// Crea cola de mensajes
  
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
		
				// Espera nuevos datos de medición
				osMessageQueueGet(mid_Slave_Com_MsgQueue, &rx_Meas, NULL, NULL);
		
				// Almacena las mediciones
				v_rtd = rx_Meas.Voltaje_RTD;
				hum = rx_Meas.humidity;
				luz = rx_Meas.luminosity;
				aqLvl = rx_Meas.aquaLevel;
				aq = rx_Meas.air_quality;
				v_crnt = rx_Meas.Voltaje_CONSUMPTION;
				
				osThreadFlagsWait(0x01, osFlagsWaitAny, osWaitForever);
				// Espera comando de recepción
//    		osThreadFlagsWait(ARM_USART_EVENT_RECEIVE_COMPLETE, osFlagsWaitAny, osWaitForever);
        
        memset(DATATx, 0xFF, sizeof(DATATx));
				
				// Procesa comando recibido
				switch (commandrx) {
            //case 0x02: { // Temperatura (2 bytes)
//								float rtd_V = (double)((float)((rtd_V*3.3f)/4096)*15.625f)-7;
//								rtd_V = rtd_V * 100;
//								uint16_t rtd_scaled = (uint16_t)rtd_V;
//                DATATx[0] = (uint8_t)(rtd_scaled >> 8)  & 0xFF;	// Byte más significativo (MSB)
//                DATATx[1] = (uint8_t)(rtd_scaled & 0xFF);       // Byte menos significativo (LSB)
//                printf("[UART TX] Temperatura: %.2f V\n", rtd_V);
//                break;
//            }

            case 0x03: { // Humedad (2 bytes)
                uint16_t humscaled = (uint16_t)(hum * 100);  // Byte más significativo (MSB)
                DATATx[8] = (uint8_t)(humscaled >> 8);       // 
                DATATx[9] = (uint8_t)(humscaled & 0xFF);     // Byte menos significativo (LSB)
                //printf("[UART TX] IAQ Score: %d \n", aq);
                break;
            }

            case 0x04: { // Consumo (2 bytes)
								float consumption_V = (double)((((float)v_crnt*3.3f)/4096));
								consumption_V = consumption_V * 100;
								uint16_t consumption_scaled = (uint16_t)consumption_V;
                DATATx[2] = (uint8_t)(consumption_scaled >> 8)  & 0xFF;	// Byte más significativo (MSB)
                DATATx[3] = (uint8_t)(consumption_scaled & 0xFF);       // Byte menos significativo (LSB)
                //printf("[UART TX] Consumo: %.2f V\n", consumption_V);
                break;
            }

            case 0x05: { // Lux (3 bytes)
                uint32_t luz_100x = (uint32_t)(luz * 100.0f); 
                DATATx[4] = (uint8_t)((luz_100x >> 16) & 0xFF);  // Byte más significativo (MSB)
								DATATx[5] = (uint8_t)((luz_100x >> 8)  & 0xFF);  // 
								DATATx[6] = (uint8_t)(luz_100x & 0xFF);          // Byte menos significativo (LSB)
                //printf("[UART TX] Lux: %.2f lx\n", luz);
                break;
            }
						
						case 0x06: { // Nivel de agua (3 bytes)
                uint16_t level_scaled = (uint16_t)(aqLvl * 100);  // Byte más significativo (MSB)
                DATATx[10] = (uint8_t)(level_scaled >> 8);        // 
                DATATx[11] = (uint8_t)(level_scaled & 0xFF);      // Byte menos significativo (LSB)
                //printf("[UART TX] Nivel de agua: %.2f %%\n", aqLvl);
                break;
            }

            case 0x01: { // Envio de todos los datos
                // Temperatura
								float rtdv_aux = ((float)v_rtd*3.3f)/4096.0f;
                float rtd_V =(rtdv_aux *15.625f)-7.0f;
								rtd_V = rtd_V * 100;
								uint16_t rtd_scaled = (uint16_t)rtd_V;
                DATATx[0] = (uint8_t)(rtd_scaled >> 8)  & 0xFF;	// Byte más significativo (MSB)
                DATATx[1] = (uint8_t)(rtd_scaled & 0xFF);       // Byte menos significativo (LSB)
							
                // Consumo
								float consumption_V = ((((float)v_crnt*3.3f)/4096));
								consumption_V = consumption_V * 100;
								uint16_t consumption_scaled = (uint16_t)consumption_V;
                DATATx[2] = (uint8_t)(consumption_scaled >> 8)  & 0xFF;	// Byte más significativo (MSB)
                DATATx[3] = (uint8_t)(consumption_scaled & 0xFF);       // Byte menos significativo (LSB)
                                                                        
                // Lux
                uint32_t luz_100x = (uint32_t)(luz * 100.0f); 
                DATATx[4] = (uint8_t)((luz_100x >> 16) & 0xFF);  // Byte más significativo (MSB)
								DATATx[5] = (uint8_t)((luz_100x >> 8)  & 0xFF);  // 
								DATATx[6] = (uint8_t)(luz_100x & 0xFF);          // Byte menos significativo (LSB)
								
								// Calidad del Aire
//								uint8_t quality = (uint8_t)aq;
								DATATx[7] = (uint8_t)aq;	// Byte más significativo (MSB)
								
                // Humedad
                uint16_t humscaled = (uint16_t)(hum * 100);  // Byte más significativo (MSB)
                DATATx[8] = (uint8_t)(humscaled >> 8);       // 
                DATATx[9] = (uint8_t)(humscaled & 0xFF);     // Byte menos significativo (LSB)
								
                // Nivel de agua
								uint16_t level_scaled = (uint16_t)(aqLvl * 100);  // Byte más significativo (MSB)
                DATATx[10] = (uint8_t)(level_scaled >> 8);        // 
                DATATx[11] = (uint8_t)(level_scaled & 0xFF);      // Byte menos significativo (LSB)

//								printf("[UART TX] Datos enviados:\n"
//											"Temperatura: %.2f *C\n"
//											"Consumo: %.2f A\n"
//											"Luminosidad: %.2f lx\n"
//											"Calidad del Aire: %d\n"
//											"Humedad: %.2f %%\n"
//											"Nivel de Agua: %.2f %%\n",
//											rtd_V/100, consumption_V/100, luz, aq, hum, aqLvl);
                break;
            }
            
            case 0xBB: { //COMANDO SLEEP
//							memset(DATATx, 0xFF, sizeof(DATATx));
              DATATx[11] = 0xAA;
              break;
            }
            
            case 0xAA: { //WAKE UP
//							memset(DATATx, 0xFF, sizeof(DATATx));
              DATATx[11] = 0xBB;
              break;
            }

            default:
              //printf("[UART TX] Comando desconocido: 0x%02X\n", commandrx);
              break;
					}
						// Envía los datos
						
						if (UART_SendData(DATATx) != ARM_DRIVER_OK) {
            //printf("[UART TX] Error al enviar respuesta\n");
        }
				
        osDelay(100);
  }
}

//Aquí recibimos el comando del Master
void Th_Com_Slave (void *argument) {
    
    osDelay(2000); // Tiempo para asegurar que todo esté inicializado
    int aux=0;
    while (1) {
        // Esperar comando
        if (UART_ListenCommand(&commandrx) == ARM_DRIVER_OK) {
						osThreadFlagsSet(tid_Slave_Com,0x01);
            //printf("[UART] Comando recibido: [0x%02X]\n", commandrx);
        } else {
            //printf("Error al recibir comando\n");
        }
        // Espero confirmación de envío de datos por linea Tx(Para que no reciba un comando nuevo hasta que no haya respondido al ultimo comando)
        osThreadFlagsWait(ARM_USART_EVENT_SEND_COMPLETE, osFlagsWaitAny, osWaitForever);
        
        osDelay(30);
    }
}

/* Funciones UART */
void USART_Callback(uint32_t event) {
    if (event & ARM_USART_EVENT_RECEIVE_COMPLETE) {
        osThreadFlagsSet(tid_Slave_Com, ARM_USART_EVENT_RECEIVE_COMPLETE);
				osThreadFlagsSet(tid_Com_Slave, ARM_USART_EVENT_RECEIVE_COMPLETE);
        //printf("[UART CALLBACK] Comando recibido\n");
    }

    if (event & ARM_USART_EVENT_SEND_COMPLETE) {
				osThreadFlagsSet(tid_Com_Slave, ARM_USART_EVENT_SEND_COMPLETE);
				osThreadFlagsSet(tid_Slave_Com, ARM_USART_EVENT_SEND_COMPLETE);
        //printf("[UART CALLBACK] Respuesta enviada al master\n\n");
    }
}


void UART_Init(void) {
		// Configuración estándar:
		// - 115200 baudios
		// - 8 bits de datos
		// - Sin paridad
		// - 1 bit de stop
		// - Sin control de flujo
	
    // 1. Inicialización 
    int32_t status; 
	
		status = UARTdrv->Initialize(USART_Callback);  
    if(status != ARM_DRIVER_OK) {
        //printf("[UART] Error en Initialize: %d\n", status);
        return;
    }
    // 2. Encender el periférico 
    status = UARTdrv->PowerControl(ARM_POWER_FULL);
    if(status != ARM_DRIVER_OK) {
        //printf("[UART] Error en PowerControl: %d\n", status);
        return;
    }
		
		
    // 3. Configurar parámetros UART 
    status = UARTdrv->Control(
        ARM_USART_MODE_ASYNCHRONOUS |  // Modo UART (asíncrono)
        ARM_USART_DATA_BITS_8      |   // 8 bits de datos
        ARM_USART_PARITY_NONE      |   // Sin paridad
        ARM_USART_STOP_BITS_1      |   // 1 bit de parada
        ARM_USART_FLOW_CONTROL_NONE,   // Sin control de flujo
        9600                         // Baudrate 
    );
	
		if(status == ARM_DRIVER_OK) {
        //printf("[UART] Inicializado correctamente a 115200 baudios\n");
        uart_initialized = true;
    } else {
        //printf("[UART] Error en Control: %d\n", status);
    }
		
		// 4. Habilitar TX y RX
    status = UARTdrv->Control(ARM_USART_CONTROL_TX, 1);
    if (status != ARM_DRIVER_OK) {
        //printf("[UART] Error al habilitar TX: %d\n", status);
        return;
    }
			// Habilitar interrupción por recepción usando el callback (no IRQ directa)
    status = UARTdrv->Control(ARM_USART_CONTROL_RX, 1);
    if (status != ARM_DRIVER_OK) {
        //printf("[UART] Error al habilitar RX: %d\n", status);
        return;
    }
		
		NVIC_EnableIRQ(USART3_IRQn);
		

}

int32_t UART_ListenCommand(uint8_t* command_buffer) {
    if (!uart_initialized) {
        //printf("[UART] Error: No inicializado antes de recibir comando\n");
        return ARM_DRIVER_ERROR;
    }
    //printf("[UART] Esperando comando...\n");

    int32_t result = UARTdrv->Receive(command_buffer, 1);
    if (result != ARM_DRIVER_OK) {
        //printf("[UART] Error al iniciar recepcion del comando: %d\n", result);
        return result;
    }

		osThreadFlagsWait(ARM_USART_EVENT_RECEIVE_COMPLETE, osFlagsWaitAny, osWaitForever);

    
    return ARM_DRIVER_OK;
}

int32_t UART_SendData(uint8_t* datatx) {
    if (!uart_initialized) {
        //printf("[UART] Error: No inicializado antes de enviar temperatura\n");
        return ARM_DRIVER_ERROR;
    }


    int32_t result = UARTdrv->Send(datatx, 12);
    if (result != ARM_DRIVER_OK) {
        //printf("[UART] Error al enviar temperatura: %d\n", result);
        return result;
    }

		osThreadFlagsWait(ARM_USART_EVENT_SEND_COMPLETE, osFlagsWaitAny, osWaitForever);

    return ARM_DRIVER_OK;
}
