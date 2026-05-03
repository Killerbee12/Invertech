#include "uart.h"

extern ARM_DRIVER_USART Driver_USART3;
static ARM_DRIVER_USART *UARTdrv = &Driver_USART3;

static bool uart_initialized = false;
static bool first_command_send = false;

volatile uint32_t uart_flags = 0;

uint8_t data_rx[41];
uint8_t commandtx;

osThreadId_t TID_Uart;	
osThreadId_t TID_UartRx;


// Función para convertir de bytes ASCII a una cadena de caracteres
void asciiToString(uint8_t* asciiBytes, char* outputString, size_t length) {
    for (size_t i = 0; i < length; i++) {
        outputString[i] = (char)asciiBytes[i];  // Convertir el byte a carácter
    }
    outputString[length] = '\0';  // Asegurarse de que el string esté terminado con '\0'
}

void USART_Callback(uint32_t event) {

    if (event & ARM_USART_EVENT_SEND_COMPLETE){
        printf("[UART CALLBACK]Datos enviados\n");
				osThreadFlagsSet(TID_Uart, ARM_USART_EVENT_SEND_COMPLETE);
		}
    if (event & ARM_USART_EVENT_RECEIVE_COMPLETE){
        printf("[UART CALLBACK]Datos recibidos correctamente\n");
				osThreadFlagsSet(TID_UartRx, ARM_USART_EVENT_RECEIVE_COMPLETE);
				osThreadFlagsSet(TID_Uart, ARM_USART_EVENT_RECEIVE_COMPLETE);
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
        115200                        // Baudrate 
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

    status = UARTdrv->Control(ARM_USART_CONTROL_RX, 1);
    if (status != ARM_DRIVER_OK) {
        printf("[UART] Error al habilitar RX: %d\n", status);
        return;
    }
		

}

int32_t UART_SendCommand(uint8_t command) {
    if (!uart_initialized) {
        printf("[UART] Error: No inicializado antes de enviar\n");
        return ARM_DRIVER_ERROR;
    }

    printf("[UART] Enviando comando: 0x%02X\n", command);

    int32_t result = UARTdrv->Send(&command, 1);
    if(result != ARM_DRIVER_OK) {
        printf("[UART] Error al enviar: %d\n", command);
        return result;
    }
		
		osThreadFlagsWait(ARM_USART_EVENT_SEND_COMPLETE, osFlagsWaitAny, osWaitForever);


    return ARM_DRIVER_OK;
}


int32_t UART_ReceiveData(uint8_t* data) {
    if(!uart_initialized) {
        printf("[UART] Error: No inicializado antes de recibir\n");
        return ARM_DRIVER_ERROR;
    }
		
		return UARTdrv->Receive(data, 41);

}


/*----------------------------------------------------------------------------
  Thread 'UART': UART handler for transmision
 *---------------------------------------------------------------------------*/
void UartTx (void *arg) {
    
    osDelay(2000); // Tiempo para asegurar que todo esté inicializado
//		int aux=0;

    while (1) {
				
				osThreadFlagsSet(TID_UartRx, 0x01); // FLAG_PREPARAR_RX
			
				uint32_t flags_rx_ready = osThreadFlagsWait(0x10, osFlagsWaitAny, 1000); // FLAG_RX_READY
				if (!(flags_rx_ready & 0x10)) {
           printf("\nTx: Rx no preparado a tiempo\n");
           continue; // No enviar si Rx no está listo
				}
				
				uint32_t timeout = 100;
				while(timeout-- && UARTdrv->GetStatus().tx_busy) osDelay(1);
				
        if (UART_SendCommand(commandtx) == ARM_DRIVER_OK) {
            printf("Comando 0x%02X enviado correctamente\n",commandtx);
						
						uint32_t flags = osThreadFlagsWait(0x02, osFlagsWaitAny, 10000); // FLAG_RX_COMPLETADO
						if (flags == osFlagsErrorTimeout) {
							printf("Tx: timeout esperando confirmación del hilo Rx\n");
							UART_SendCommand(commandtx);
						}else if (flags & 0x02) {
//							printf("Tx: Datos procesados por Rx correctamente\n");
						}
        } else {
            printf("Error al enviar comando\n");
        }
		
				osDelay(30); //Delay para que de tiempo de procesar todo lo que nos ha llegado al master antes de enviar un nuevo comando
				
        osDelay(1000); // Delay solo para el debugger printf para poder ver los datos con mas detenimiento
    }
}

/*----------------------------------------------------------------------------
  Thread 'UART': UART handler for reception
 *---------------------------------------------------------------------------*/
void UartRx (void *arg) {
		
    while (1) {
				
				osThreadFlagsWait(0x01, osFlagsWaitAny, osWaitForever); // FLAG_PREPARAR_RX
			
				osThreadFlagsSet(TID_Uart, 0x10); // FLAG_RX_READY
				osDelay(5);
				memset(data_rx, 0, sizeof(data_rx));
			
				if (UART_ReceiveData(data_rx) != ARM_DRIVER_OK) {
							printf("Error al preparar recepción\n");
					}
				
						osThreadFlagsWait(ARM_USART_EVENT_RECEIVE_COMPLETE, osFlagsWaitAny, osWaitForever);
						
						if(commandtx==0x01){
							// Temperatura
								uint16_t temperatura_recibida = ((uint16_t)data_rx[0] << 8) | (uint16_t)data_rx[1];
								float temperatura = (float)temperatura_recibida / 100.0;
								printf("[Comando 0x01] Temperatura: %0.2f ºC\n", temperatura);

								// Consumo
								uint16_t consumo_recibido = ((uint16_t)data_rx[2] << 8) | (uint16_t)data_rx[3];
								float consumo = (float)consumo_recibido / 100.0;
								printf("[Comando 0x01] Consumo: %0.2f A\n", consumo);

								// Luminosidad
								uint16_t luminosidad_recibida = ((uint16_t)data_rx[4] << 8) | (uint16_t)data_rx[5];
								int luminosidad = (int)luminosidad_recibida;
								printf("[Comando 0x01] Luminosidad: %d lux\n", luminosidad);

								// Calidad del aire
								char air_quality_message[36]; // Buffer para el mensaje de calidad del aire
								size_t air_quality_length = 0;


								while (data_rx[6 + air_quality_length] != '\0' && air_quality_length < sizeof(air_quality_message) - 1) {
									air_quality_length++;
								}

								// Convertir los bytes ASCII a una cadena de caracteres
								asciiToString(&data_rx[6], air_quality_message, air_quality_length);
								printf("[Comando 0x01] Calidad del aire: %s\n", air_quality_message);
								
								// Nivel de agua (Bytes 38 y 39)
                uint16_t nivel_agua_recibido = ((uint16_t)data_rx[38] << 8) | (uint16_t)data_rx[39];
                float nivel_agua = (float)nivel_agua_recibido / 100.0; // Convertir a porcentaje
                printf("[Comando 0x01] Nivel de agua: %0.2f %%\n\n", nivel_agua);

						}else if(commandtx==0xBB){
								printf("[Comando 0x%02X]Enviado comando 0x%02X despertado al SLAVE",data_rx[40],data_rx[40]);
						}else if(commandtx==0xAA){
								printf("[Comando 0x%02X]Enviado comando 0x%02X dormido el SLAVE",data_rx[40],data_rx[40]);
						}
						
						osThreadFlagsSet(TID_Uart, 0x02); // FLAG_RX_COMPLETADO
						
						
				
				
			osDelay(10);
    }
}



