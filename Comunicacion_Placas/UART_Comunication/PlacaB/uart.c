#include "uart.h"



static bool uart_initialized = false;

osThreadId_t TID_UartRx;	
osThreadId_t TID_UartTx;

uint8_t commandrx;

uint8_t DATATx[40];   //Datos que enviamos al master/Placa A

void USART_Callback(uint32_t event) {
    if (event & ARM_USART_EVENT_RECEIVE_COMPLETE) {
        osThreadFlagsSet(TID_UartTx, ARM_USART_EVENT_RECEIVE_COMPLETE);
				osThreadFlagsSet(TID_UartRx, ARM_USART_EVENT_RECEIVE_COMPLETE);
        printf("[UART CALLBACK] Comando recibido\n");
    }

    if (event & ARM_USART_EVENT_SEND_COMPLETE) {
				osThreadFlagsSet(TID_UartRx, ARM_USART_EVENT_SEND_COMPLETE);
				osThreadFlagsSet(TID_UartTx, ARM_USART_EVENT_SEND_COMPLETE);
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


/*----------------------------------------------------------------------------
  Thread 'UARTRx': UARTRx handler for reception
 *---------------------------------------------------------------------------*/
void UartRx (void *arg) {
    UART_Init();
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

/*----------------------------------------------------------------------------
  Thread 'UARTTx': UARTtx handler for transmision
 *---------------------------------------------------------------------------*/
void UartTx (void *arg) {
    int i=0;
    while (1) {
			
				osThreadFlagsWait(ARM_USART_EVENT_RECEIVE_COMPLETE, osFlagsWaitAny, osWaitForever);
        
        memset(DATATx, 0xFF, sizeof(DATATx));
			
				switch (commandrx) {
            case 0x02: { // Temperatura
                float tempC = (rand() % (3001 - 1500) + 1500) / 100.0f;
                uint16_t tempInt = (uint16_t)(tempC * 100);
                DATATx[0] = (uint8_t)(tempInt >> 8);
                DATATx[1] = (uint8_t)(tempInt & 0xFF);
                printf("[UART TX] Temperatura: %.2f ºC\n", tempC);
                break;
            }

            case 0x03: { // Calidad del aire
                int score = rand() % 501;
                const char *IAQ;

                if (score >= 301) IAQ = "Hazardous";
                else if (score >= 201) IAQ = "Very Unhealthy";
                else if (score >= 176) IAQ = "Unhealthy";
                else if (score >= 151) IAQ = "Unhealthy for Sensitive Groups";
                else if (score >= 51) IAQ = "Moderate";
                else IAQ = "Good";

                strncpy((char*)&DATATx[6], IAQ, 33);  // Dejar espacio hasta byte 39
                printf("[UART TX] IAQ Score: %d, Texto: %s\n", score, IAQ);
                break;
            }

            case 0x04: { // Corriente
                float current = (rand() % 121) / 100.0f;
                uint16_t currentInt = (uint16_t)(current * 100);
                DATATx[2] = (uint8_t)(currentInt >> 8);
                DATATx[3] = (uint8_t)(currentInt & 0xFF);
                printf("[UART TX] Corriente: %.2f A\n", current);
                break;
            }

            case 0x05: { // Lux
                uint16_t lux = rand() % 65535 + 1;
                DATATx[4] = (uint8_t)(lux >> 8);
                DATATx[5] = (uint8_t)(lux & 0xFF);
                printf("[UART TX] Lux: %u lx\n", lux);
                break;
            }

            case 0x01: { // Todos los datos
                // Temperatura
                float tempC = (rand() % (3001 - 1500) + 1500) / 100.0f;
                uint16_t tempInt = (uint16_t)(tempC * 100);
                DATATx[0] = (uint8_t)(tempInt >> 8);
                DATATx[1] = (uint8_t)(tempInt & 0xFF);

                // Corriente
                float current = (rand() % 121) / 100.0f;
                uint16_t currentInt = (uint16_t)(current * 100);
                DATATx[2] = (uint8_t)(currentInt >> 8);
                DATATx[3] = (uint8_t)(currentInt & 0xFF);

                // Lux
                uint16_t lux = rand() % 65535 + 1;
                DATATx[4] = (uint8_t)(lux >> 8);
                DATATx[5] = (uint8_t)(lux & 0xFF);

                // Calidad del aire
                int score = rand() % 501;
                const char *IAQ;

                if (score >= 301) IAQ = "Hazardous";
                else if (score >= 201) IAQ = "Very Unhealthy";
                else if (score >= 176) IAQ = "Unhealthy";
                else if (score >= 151) IAQ = "Unhealthy for Sensitive Groups";
                else if (score >= 51) IAQ = "Moderate";
                else IAQ = "Good";

                strncpy((char*)&DATATx[6], IAQ, 32); // dejar los últimos 2 bytes libres

                // Nivel de agua
                float water = (rand() % 10000) / 100.0f;
                uint16_t waterInt = (uint16_t)(water * 100);
                DATATx[38] = (uint8_t)(waterInt >> 8);
                DATATx[39] = (uint8_t)(waterInt & 0xFF);

                printf("[UART TX] Todo enviado: %.2f ºC, %.2f A, %u lx, %s, %.2f %% agua\n",
                    tempC, current, lux, IAQ, water);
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
    }
}



