#include "uart.h"
#include "Principal_Master.h"
#include "AT24C256.h"

/////////////UART////////////////////////////////////////////////////////////
extern ARM_DRIVER_USART Driver_USART3;
static ARM_DRIVER_USART *UARTdrv = &Driver_USART3;

/////////////Auxiliares//////////////////////////////////////////////////////
static bool uart_initialized = false;
static bool first_command_send = false;

/////////////Variables de comunicacion UART//////////////////////////////////
static uint8_t rx_buffer[14];  
static uint8_t rx_index = 0;
static bool frame_started = false;
uint8_t data_rx[12];

/////////////EXTERN's////////////////////////////////////////////////////////
extern Estados_Principal_t estadoMaster;


void USART_Callback(uint32_t event) {

    if (event & ARM_USART_EVENT_SEND_COMPLETE){
        printf("[UART CALLBACK]Datos enviados\n");
				osThreadFlagsSet(TID_UartTx, ARM_USART_EVENT_SEND_COMPLETE);
		}
    if (event & ARM_USART_EVENT_RECEIVE_COMPLETE){
        printf("[UART CALLBACK]Datos recibidos correctamente\n");
				osThreadFlagsSet(TID_UartRx, ARM_USART_EVENT_RECEIVE_COMPLETE);
				osThreadFlagsSet(TID_UartTx, ARM_USART_EVENT_RECEIVE_COMPLETE);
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
		
		return UARTdrv->Receive(data, 1);
}


/*----------------------------------------------------------------------------
  Thread 'UART': UART handler for transmision
 *---------------------------------------------------------------------------*/
void UartTx (void *arg) {

    while (1) {
       // 1. Esperar señal para iniciar comunicación
			osThreadFlagsWait(0xFF, osFlagsWaitAll, osWaitForever);
       // 2. Notificar a Rx para preparar recepción ANTES de enviar
      osThreadFlagsSet(TID_UartRx, 0x01); // FLAG_PREPARAR_RX
       // 3. Esperar confirmación de que Rx está listo (con timeout)
       uint32_t flags_rx_ready = osThreadFlagsWait(0x10, osFlagsWaitAny, 1000); // FLAG_RX_READY
       if (!(flags_rx_ready & 0x10)) {
           printf("\nTx: Rx no preparado a tiempo\n");
           continue; // No enviar si Rx no está listo
       }
       // 4. Enviar comando
			 uint32_t timeout = 100;
       while(timeout-- && UARTdrv->GetStatus().tx_busy) osDelay(1);
       if (UART_SendCommand(comando) == ARM_DRIVER_OK) {
           printf("Comando 0x%02X enviado correctamente\n", comando);
       // 5. Esperar confirmación de recepción completa
           uint32_t flags = osThreadFlagsWait(0x02, osFlagsWaitAny, 10000); // FLAG_RX_COMPLETADO
						if (flags == osFlagsErrorTimeout) {
							printf("Tx: timeout esperando confirmación del hilo Rx\n");
							UART_SendCommand(comando);
						}else if (flags & 0x02) {
//							printf("Tx: Datos procesados por Rx correctamente\n");
						}
       } else {
           printf("Error al enviar comando\n");
       }
			
			osDelay(30); //Delay para que de tiempo de procesar todo lo que nos ha llegado al master antes de enviar un nuevo comando
			
    }
}

/*----------------------------------------------------------------------------
  Thread 'UART': UART handler for reception
 *---------------------------------------------------------------------------*/
void UartRx (void *arg) {
		uint8_t rx_byte;
	
    while (1) {
				
				 // 1. Esperar solicitud de preparación
        osThreadFlagsWait(0x01, osFlagsWaitAny, osWaitForever);
			
				// 2. Confirmar que está listo para recibir y limpiar buffer de recepcion
        osThreadFlagsSet(TID_UartTx, 0x10); // FLAG_RX_READY
		
				while(1){
					// 3. Iniciar recepción
					if (UART_ReceiveData(&rx_byte) != ARM_DRIVER_OK) {
						printf("[ERROR UART RECEIVE] Rx:Error al preparar recepción\n");
						osThreadFlagsSet(TID_UartTx, 0x02);
						break;
						}
					
					// 4. Esperar datos (con callback USART)   
					osThreadFlagsWait(ARM_USART_EVENT_RECEIVE_COMPLETE, osFlagsWaitAny, osWaitForever);
						
						
					// Procesar el byte recibido
							if (!frame_started) {
									if (rx_byte == COMIENZO_TRAMA) {
											frame_started = true;
											rx_index = 0;
											rx_buffer[rx_index++] = rx_byte;
									}
									// Si no es el byte de inicio, ignorar byte porque no me sirve
							} else {
									rx_buffer[rx_index++] = rx_byte;
									// Si recibimos más bytes de lo esperado, resetear
									if (rx_index >= sizeof(rx_buffer)) {
											frame_started = false;
											rx_index = 0;
											break;
									}
									
									// Comprobar si es el último byte de la trama (FRAME_END)
									if (rx_index == sizeof(rx_buffer)) {
											if (rx_buffer[rx_index - 1] == FINAL_TRAMA) {
													// Trama completa finiquitada no puedo meter mas bytes y coincide con el byte de final de trama
													frame_started = false;
													
													// Copiar los datos importantes que son 12 bytes(quitando el byte de comienzo de trama y final de trama)
													memcpy(data_rx, &rx_buffer[1], 12);
																	
													// 6. Procesar comandos		
													if(comando==0x01){							
									/////////// Temperatura
															uint16_t rtd_scaled = ((uint16_t)data_rx[0] << 8) | data_rx[1];
															meas_global.temperatura = ((float)rtd_scaled) / 100.0f;  // Te da el voltaje original con decimales
															printf("[Comando 0x01] Temperatura: 0x%02X 0x%02X ºC(Hexadecimal) || Temperatura: %0.1f ºC \n", data_rx[0],data_rx[1],meas_global.temperatura);
													
									/////////// Consumo
															uint16_t consumption_scaled = ((uint16_t)data_rx[2] << 8) | data_rx[3];
															meas_global.consumo = (((float)consumption_scaled) / 100.0f)/0.004f;  // Te da el consumo en mA original con decimales
															printf("[Comando 0x01] Consumo: 0x%02X 0x%02X V(Hexadecimal) || Consumo: %0.2f mA\n", data_rx[2],data_rx[3],meas_global.consumo);
													
									/////////// Luminosidad
															uint32_t luz_100x = (data_rx[4] << 16) | (data_rx[5] << 8) | data_rx[6];
															meas_global.lum = (float)luz_100x / 100.0f;
															printf("[Comando 0x01] Luminosidad: 0x%02X 0x%02X 0x%02X lx(Hexadecimal) || Luminosidad: %.2f lx\n", data_rx[4],data_rx[5],data_rx[6],meas_global.lum);
															
									/////////// Calidad del aire
															meas_global.air_quality = (int)data_rx[7];
															printf("[Comando 0x01] Calidad de aire: 0x%02X (Hexadecimal) || Calidad de aire: %d IAQ\n",data_rx[7],meas_global.air_quality);
														
									/////////// Humedad
															uint16_t hum_scaled = ((uint16_t)data_rx[8] << 8) | data_rx[9];
															meas_global.humidity =(float)hum_scaled/ 100.0f;
															printf("[Comando 0x01] Humedad: 0x%02X 0x%02X || Humedad: %.2f %%\n", data_rx[8],data_rx[9],meas_global.humidity);
															
									/////////// Nivel de agua 
															uint16_t nivel_agua_recibido = ((uint16_t)data_rx[10] << 8) | (uint16_t)data_rx[11];
															meas_global.quantity = (float)nivel_agua_recibido / 100.0; // Convertir a porcentaje
															printf("[Comando 0x01] Nivel de agua: %02X %02X %%|| Nivel de agua: %0.2f %%\n\n", data_rx[10],data_rx[11], meas_global.quantity);
															
															//[EEPROM] Guardar en la memoria solo en el modo STANDBY
															if(estadoMaster == STANBY)
																guardarMedidas();
															
									/////////// Flag para hilo principal_master	avisando de que ya recibi los datos y han sido procesados																
															osThreadFlagsSet(TID_PRINC_MASTER, comando);						
															
													}else if(comando==0xAA){
														if(data_rx[11]==0xAA){
															osThreadFlagsSet(TID_PRINC_MASTER, 0x08);
															printf("[Comando %02X]ACK de confirmacion dormir al SLAVE\n\n", comando);
														}
														
													}else if(comando==0xBB){
														if(data_rx[11]==0xAA){
															osThreadFlagsSet(TID_PRINC_MASTER, 0x80);
															printf("[Comando %02X]ACK de confirmacion despertar al SLAVE\n\n", comando);
														}
													}
													
													
													osThreadFlagsSet(TID_UartTx, 0x02); // FLAG_RX_COMPLETADO
													break;
													
												}else {
													// Trama no válida, resetear buffer
													printf("[UART Rx] Trama inválida: índice %d, final esperado: 0x%02X, recibido: 0x%02X\n", rx_index, FINAL_TRAMA, rx_buffer[rx_index - 1]);
													frame_started = false;
													rx_index = 0;
													osThreadFlagsSet(TID_UartTx, 0x02); 
													break;
												}
											}
										}
									}
	
			osDelay(10);
    }
}





