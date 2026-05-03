#include "uart.h"

extern ARM_DRIVER_USART Driver_USART3;
static ARM_DRIVER_USART *UARTdrv = &Driver_USART3;

static bool uart_initialized = false;
static bool first_command_send = false;

volatile uint32_t uart_flags = 0;

uint8_t data_rx[40];
uint8_t commandtx = 0x01;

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

    if (event & ARM_USART_EVENT_TRANSFER_COMPLETE)
        printf("[UART CALLBACK]Transferencia completada\n");

    if (event & ARM_USART_EVENT_RX_TIMEOUT){
//        if (!rx_completo) {
//            printf("[UART CALLBACK] Timeout en recepción sin datos completos\n");
//        }
				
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

    printf("\n\n[UART] Enviando comando: 0x%02X\n", command);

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
		
		memset(data_rx, 0, sizeof(data_rx));
			
		return UARTdrv->Receive(data, 40);
//    return UARTdrv->Receive(data, 12);
}


/*----------------------------------------------------------------------------
  Thread 'UART': UART handler for transmision
 *---------------------------------------------------------------------------*/
void UartTx (void *arg) {
    UART_Init();
    osDelay(4000); // Tiempo para asegurar que todo esté inicializado
//		int aux=0;

    while (1) {
			
        if (UART_SendCommand(commandtx) == ARM_DRIVER_OK) {
						// Después de enviar, no hacemos nada hasta que la recepción esté lista
            printf("Comando 0x%02X enviado correctamente\n",commandtx);
						if(commandtx==0xAA){
							printf("Comando para dormir al SLAVE enviado correctamente\n");
						}
						 // 2. Decirle al hilo Rx que prepare recepción
						osThreadFlagsSet(TID_UartRx, 0x01); // FLAG_PREPARAR_RX
					
						uint32_t flags = osThreadFlagsWait(0x02, osFlagsWaitAny, 10000); // FLAG_RX_COMPLETADO
						 if (flags & 0x02) {
                printf("Tx: recepción confirmada por hilo Rx\n");
            } else {
                printf("Tx: timeout esperando confirmación del hilo Rx\n");
            }
        } else {
            printf("Error al enviar comando\n");
        }
				
//				if(aux<5){
//					aux++;
//					commandtx=0x01;
//				}else if(aux==5){
//					aux++;
//					commandtx=0xAA;
//				}else
//					commandtx=0x01;
				
//				osThreadFlagsWait(ARM_USART_EVENT_RECEIVE_COMPLETE, osFlagsWaitAny, osWaitForever);
				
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
				if (UART_ReceiveData(data_rx) != ARM_DRIVER_OK) {
							printf("Error al preparar recepción\n");
					}else{
						osThreadFlagsWait(ARM_USART_EVENT_RECEIVE_COMPLETE, osFlagsWaitAny, osWaitForever);
						
						if(commandtx==0x02){
								uint16_t numero_recibido = ((uint16_t)data_rx[0] << 8) | (uint16_t)data_rx[1];
								float temperatura= (float)numero_recibido / 100.0;
								printf("[Comando 0x02]Datos recibidos: 0x%02X 0x%02X   Y la temperatura es de %0.2f\n\n", data_rx[0], data_rx[1],temperatura);
						}else if(commandtx==0x01){
							// Temperatura
//								uint16_t temperatura_recibida = ((uint16_t)data_rx[0] << 8) | (uint16_t)data_rx[1];
//								float temperatura = (float)temperatura_recibida / 100.0;
								printf("[Comando 0x01] Temperatura: %02X %02X %02X %02X ºC\n", data_rx[0],data_rx[1],data_rx[2],data_rx[3]);

								// Consumo
//								uint16_t consumo_recibido = ((uint16_t)data_rx[2] << 8) | (uint16_t)data_rx[3];
//								float consumo = (float)consumo_recibido / 100.0;
//								printf("[Comando 0x01] Consumo: %0.2f A\n", consumo);
                printf("[Comando 0x01] Consumo: %02X %02X %02X %02X A\n", data_rx[4],data_rx[5],data_rx[6],data_rx[7]);

								// Luminosidad
//								uint16_t luminosidad_recibida = ((uint16_t)data_rx[4] << 8) | (uint16_t)data_rx[5];
//								int luminosidad = (int)luminosidad_recibida;
//								printf("[Comando 0x01] Luminosidad: %d lux\n", luminosidad);
                printf("[Comando 0x01] Luminosidad: %02X %02X ºC\n", data_rx[10],data_rx[11]);

								// Humedad
//								char air_quality_message[36]; // Buffer para el mensaje de calidad del aire
//								size_t air_quality_length = 0;


//								while (data_rx[6 + air_quality_length] != '\0' && air_quality_length < sizeof(air_quality_message) - 1) {
//									air_quality_length++;
//								}

//								// Convertir los bytes ASCII a una cadena de caracteres
//								asciiToString(&data_rx[6], air_quality_message, air_quality_length);
//								printf("[Comando 0x01] Calidad del aire: %s\n", air_quality_message);
								printf("[Comando 0x01] Humedad: %02X %02X %\n", data_rx[8],data_rx[9]);
								// Nivel de agua (Bytes 38 y 39)
//                uint16_t nivel_agua_recibido = ((uint16_t)data_rx[38] << 8) | (uint16_t)data_rx[39];
//                float nivel_agua = (float)nivel_agua_recibido / 100.0; // Convertir a porcentaje
//                printf("[Comando 0x01] Nivel de agua: %0.2f %%\n\n", nivel_agua);
                printf("[Comando 0x01] Nivel de agua: %02X %02X  %\n", data_rx[12],data_rx[13]);

						}else if(commandtx==0x03){
								char air_quality_message[36]; // Buffer para el mensaje de calidad del aire
                size_t air_quality_length = 0;

                // Calcular la longitud de la cadena de calidad del aire (excluyendo el terminador '\0')
                while (data_rx[6 + air_quality_length] != '\0' && air_quality_length < sizeof(air_quality_message) - 1) {
                    air_quality_length++;
                }

                // Convertir los bytes ASCII a una cadena de caracteres
                asciiToString(&data_rx[6], air_quality_message, air_quality_length);
                printf("[Comando 0x03] Calidad del aire: %s\n\n", air_quality_message);
							
						}else if(commandtx==0x04){
								uint16_t medidac_recibida = ((uint16_t)data_rx[2] << 8) | (uint16_t)data_rx[3];
								float consumo= (float)medidac_recibida / 100.0;
								printf("[Comando 0x04]Datos recibidos: 0x%02X 0x%02X   Y el consumo es de %0.2f A\n\n", data_rx[2], data_rx[3],consumo);
							
						}else if(commandtx==0x05){
								uint16_t medidal_recibida = ((uint16_t)data_rx[4] << 8) | (uint16_t)data_rx[5];
								int luminosidad= (int)medidal_recibida;
								printf("[Comando 0x05]Datos recibidos: 0x%02X 0x%02X   Y la luminosidad es de %d lux\n\n", data_rx[4], data_rx[5],luminosidad);
						}else if(commandtx==0x06){
								uint16_t medidan_recibida = ((uint16_t)data_rx[38] << 8) | (uint16_t)data_rx[39];
								float nivelagua= (float)medidan_recibida;
								printf("[Comando 0x06]Datos recibidos: 0x%02X 0x%02X   Y la luminosidad es de %0.2f lux\n\n", data_rx[38], data_rx[39],nivelagua);
						}else if(commandtx==0xAA){
								printf("[Comando 0xAA]Enviado comando 0xAA dormir al SLAVE");
						}
						
						osThreadFlagsSet(TID_Uart, 0x02); // FLAG_RX_COMPLETADO
						
						
				}
				
			osDelay(10);
    }
}



