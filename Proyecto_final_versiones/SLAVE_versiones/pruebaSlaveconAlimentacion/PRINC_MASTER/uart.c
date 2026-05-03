#include "uart.h"
#include "Principal_Master.h"
#include "AT24C256.h"

extern ARM_DRIVER_USART Driver_USART3;
static ARM_DRIVER_USART *UARTdrv = &Driver_USART3;

static bool uart_initialized = false;
static bool first_command_send = false;

volatile uint32_t uart_flags = 0;

uint8_t data_rx[12];
//uint8_t commandtx = 0x01;

osThreadId_t TID_UartTx;	
osThreadId_t TID_UartRx;

extern osThreadId_t TID_Led;

// Función para convertir de bytes ASCII a una cadena de caracteres
void asciiToString(uint8_t* asciiBytes, char* outputString, size_t length) {
    for (size_t i = 0; i < length; i++) {
        outputString[i] = (char)asciiBytes[i];  // Convertir el byte a carácter
    }
    outputString[length] = '\0';  // Asegurarse de que el string esté terminado con '\0'
}

void USART_Callback(uint32_t event) {

    if (event & ARM_USART_EVENT_SEND_COMPLETE){
        //printf("[UART CALLBACK]Datos enviados\n");
				osThreadFlagsSet(TID_UartTx, ARM_USART_EVENT_SEND_COMPLETE);
		}
    if (event & ARM_USART_EVENT_RECEIVE_COMPLETE){
        //printf("[UART CALLBACK]Datos recibidos correctamente\n");
				osThreadFlagsSet(TID_UartRx, ARM_USART_EVENT_RECEIVE_COMPLETE);
				osThreadFlagsSet(TID_UartTx, ARM_USART_EVENT_RECEIVE_COMPLETE);
		}

    if (event & ARM_USART_EVENT_TRANSFER_COMPLETE)
        //printf("[UART CALLBACK]Transferencia completada\n");

    if (event & ARM_USART_EVENT_RX_TIMEOUT){
//        if (!rx_completo) {
//            printf("[UART CALLBACK] Timeout en recepción sin datos completos\n");
//        }
				
		}
}


void UART_Init(void) {
	
		TID_UartTx     = osThreadNew (UartTx, NULL, NULL);
		TID_UartRx     = osThreadNew (UartRx, NULL, NULL);
	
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
        9600                        // Baudrate 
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

    status = UARTdrv->Control(ARM_USART_CONTROL_RX, 1);
    if (status != ARM_DRIVER_OK) {
        //printf("[UART] Error al habilitar RX: %d\n", status);
        return;
    }
		
//    /* Enable Receiver and Transmitter lines */
//    UARTdrv->Control (ARM_USART_CONTROL_TX, 1);
//    UARTdrv->Control (ARM_USART_CONTROL_RX, 1);

}

int32_t UART_SendCommand(uint8_t command) {
    if (!uart_initialized) {
        //printf("[UART] Error: No inicializado antes de enviar\n");
        return ARM_DRIVER_ERROR;
    }

    //printf("[UART] Enviando comando: 0x%02X\n", command);

    int32_t result = UARTdrv->Send(&command, 1);
    if(result != ARM_DRIVER_OK) {
        //printf("[UART] Error al enviar: %d\n", command);
        return result;
    }
		
		osThreadFlagsWait(ARM_USART_EVENT_SEND_COMPLETE, osFlagsWaitAny, osWaitForever);


    return ARM_DRIVER_OK;
}


int32_t UART_ReceiveData(uint8_t* data) {
    if(!uart_initialized) {
        //printf("[UART] Error: No inicializado antes de recibir\n");
        return ARM_DRIVER_ERROR;
    }
		
		memset(data_rx, 0, sizeof(data_rx));
			
		return UARTdrv->Receive(data, 12);
//    return UARTdrv->Receive(data, 12);
}


/*----------------------------------------------------------------------------
  Thread 'UART': UART handler for transmision
 *---------------------------------------------------------------------------*/
void UartTx (void *arg) {
//    UART_Init();
    osDelay(4000); // Tiempo para asegurar que todo esté inicializado

    while (1) {
			uint32_t auxestado = osThreadFlagsWait(0xFF, osFlagsWaitAll, osWaitForever);
			
        if (UART_SendCommand(comando) == ARM_DRIVER_OK) {
						// Después de enviar, no hacemos nada hasta que la recepción esté lista
            //printf("Comando 0x%02X enviado correctamente\n",comando);
						
						 // 2. Decirle al hilo Rx que prepare recepción
						osThreadFlagsSet(TID_UartRx, 0x01); // FLAG_PREPARAR_RX
						
						uint32_t flags = osThreadFlagsWait(0x02, osFlagsWaitAny, 30000); // FLAG_RX_COMPLETADO
						 if (flags & 0x02) {
//                printf("Tx: recepción confirmada por hilo Rx\n");
            } else {
                //printf("Tx: timeout esperando confirmación del hilo Rx\n");
            }
        } else {
            //printf("Error al enviar comando\n");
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
				if (UART_ReceiveData(data_rx) != ARM_DRIVER_OK) {
							//printf("Error al preparar recepción\n");
					}else{
						osThreadFlagsWait(ARM_USART_EVENT_RECEIVE_COMPLETE, osFlagsWaitAny, osWaitForever);
						
						if(comando==0x02){ //[Comando] Recibir tmeperatura
								uint16_t numero_recibido = ((uint16_t)data_rx[0] << 8) | (uint16_t)data_rx[1];
								meas_global.temperatura = (float)numero_recibido / 100.0;
								//printf("[Comando 0x02]Datos recibidos: 0x%02X 0x%02X   Y la temperatura es de %0.2f\n\n", data_rx[0], data_rx[1], meas_global.temperatura);
							
						}else if(comando==0x01){ //[Comando] Recibir todos los datos
							osThreadFlagsSet(TID_PRINC_MASTER, comando);
							// Temperatura
								uint16_t rtd_scaled = ((uint16_t)data_rx[0] << 8) | data_rx[1];
								guardar_temperatura(rtd_scaled);
								meas_global.temperatura = ((float)rtd_scaled) / 100.0f;  // Te da el voltaje original con decimales
								//printf("[Comando 0x01] Temperatura: 0x%02X 0x%02X ºC(Hexadecimal) || Temperatura: %0.1f ºC \n", data_rx[0],data_rx[1],meas_global.temperatura);

								// Consumo
								uint16_t consumption_scaled = ((uint16_t)data_rx[2] << 8) | data_rx[3];
								guardar_consumo(consumption_scaled);
								meas_global.consumo = (((float)consumption_scaled) / 100.0f)/0.004f;  // Te da el voltaje original con decimales
                //printf("[Comando 0x01] Consumo: 0x%02X 0x%02X V(Hexadecimal) || Consumo: %0.2f mA\n", data_rx[2],data_rx[3],meas_global.consumo);

								// Luminosidad
								uint32_t luz_100x = (data_rx[4] << 16) | (data_rx[5] << 8) | data_rx[6];
								guardar_luminosidad(luz_100x);
								meas_global.lum = (float)luz_100x / 100.0f;
								//printf("[Comando 0x01] Luminosidad: 0x%02X 0x%02X 0x%02X lx(Hexadecimal) || Luminosidad: %.2f lx\n", data_rx[4],data_rx[5],data_rx[6],meas_global.lum);
								
								// Calidad del aire
								meas_global.air_quality = (int)data_rx[7];
								guardar_calidad_aire(data_rx[7]);
								//printf("[Comando 0x01] Calidad de aire: 0x%02X (Hexadecimal) || Calidad de aire: %d IAQ\n",data_rx[7],meas_global.air_quality);
							
								// Humedad
								uint16_t hum_scaled = ((uint16_t)data_rx[8] << 8) | data_rx[9];
								guardar_humedad(hum_scaled);
								meas_global.humidity =(float)hum_scaled/ 100.0f;
								//printf("[Comando 0x01] Humedad: 0x%02X 0x%02X || Humedad: %.2f %%\n", data_rx[8],data_rx[9],meas_global.humidity);
								
								// Nivel de agua 
                uint16_t nivel_agua_recibido = ((uint16_t)data_rx[10] << 8) | (uint16_t)data_rx[11];
								guardar_nivel_agua(nivel_agua_recibido);
                meas_global.quantity = (float)nivel_agua_recibido / 100.0; // Convertir a porcentaje
                //printf("[Comando 0x01] Nivel de agua: %02X %02X %%|| Nivel de agua: %0.2f %%\n\n", data_rx[10],data_rx[11], meas_global.quantity);
                osThreadFlagsSet(TID_Led,0x04);

						}else if(comando==0x03){ //[Comando] Recibir humedad
								uint16_t hum_scaled = ((uint16_t)data_rx[8] << 8) | data_rx[9];
								meas_global.humidity =(float)hum_scaled/ 100.0f;
                //printf("[Comando 0x03] Humedad: %.2f %%\n\n", meas_global.humidity);
							
						}else if(comando==0x04){ //[Comando] Recibir consumo
								uint16_t consumption_scaled = ((uint16_t)data_rx[2] << 8) | data_rx[3];
								meas_global.consumo = ((float)consumption_scaled) / 100.0f;  // Te da el voltaje original con decimales
								//printf("[Comando 0x04] Consumo: %0.2f V\n\n", meas_global.consumo);
							
						}else if(comando==0x05){ //[Comando] Recibir luminosidad
								uint32_t luz_100x = (data_rx[4] << 16) | (data_rx[5] << 8) | data_rx[6];
								meas_global.lum = (float)luz_100x / 100.0f;
								//printf("[Comando 0x05] Luminosidad: %.2f lux\n\n", meas_global.lum);
							
						}else if(comando==0x06){ //[Comando] Recibir Nivel de agua
								uint16_t nivel_agua_recibido = ((uint16_t)data_rx[10] << 8) | (uint16_t)data_rx[11];
                meas_global.quantity = (float)nivel_agua_recibido / 100.0; // Convertir a porcentaje
								//printf("[Comando 0x06] Nivel del agua: %.2f %%\n\n", meas_global.quantity);
							
						}else if(comando==0xAA){
							osThreadFlagsSet(TID_PRINC_MASTER, 0x08);
							//printf("[Comando %02X]ACK de confirmacion dormir al SLAVE\n\n", comando);
						}else if(comando==0xBB){
							osThreadFlagsSet(TID_PRINC_MASTER, 0x80);
							//printf("[Comando %02X]ACK de confirmacion despertar al SLAVE\n\n", comando);
						}
						
//						comando = 0x00;
						osThreadFlagsSet(TID_UartTx, 0x02); // FLAG_RX_COMPLETADO
						
						
				}
				
			osDelay(10);
    }
}



