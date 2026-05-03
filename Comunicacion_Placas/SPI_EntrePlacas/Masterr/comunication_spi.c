#include "comunication_spi.h"

SPI_HandleTypeDef hspi2;  // Manejador global (como tu I2Cdrv)
extern ARM_DRIVER_SPI Driver_SPI2;
ARM_DRIVER_SPI* SPIdrvxd = &Driver_SPI2;
static osThreadId_t TID_SPI_Comm;

/* Callback SPI */
static void SPI2_Callback(uint32_t event) {
    switch(event) {
        case ARM_SPI_EVENT_TRANSFER_COMPLETE:
            osThreadFlagsSet(TID_SPI_Comm, SPI_TRANSFER_DONE);
            break;
        default:
            printf("Error SPI: %lu\n", event);
    }
}

void SPI2_Init(void) {
			
		SPIdrvxd->Initialize(SPI2_Callback);
		SPIdrvxd->PowerControl(ARM_POWER_FULL);
		SPIdrvxd->Control(ARM_SPI_MODE_MASTER | ARM_SPI_CPOL0_CPHA0 | ARM_SPI_MSB_LSB | ARM_SPI_DATA_BITS(8), 1000000);
			
//    // Configuración de SPI2 (maestro)
//    hspi2.Instance = SPI2;
//    hspi2.Init.Mode = SPI_MODE_MASTER;
//    hspi2.Init.Direction = SPI_DIRECTION_2LINES;
//    hspi2.Init.DataSize = SPI_DATASIZE_8BIT;
//    hspi2.Init.CLKPolarity = SPI_POLARITY_LOW;      // CPOL = 0 
//    hspi2.Init.CLKPhase = SPI_PHASE_1EDGE;          // CPHA = 0
//    hspi2.Init.NSS = SPI_NSS_SOFT;                  // NSS manual 
//    hspi2.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_16; 
//    hspi2.Init.FirstBit = SPI_FIRSTBIT_MSB;
//    hspi2.Init.TIMode = SPI_TIMODE_DISABLED;
//    hspi2.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLED;

    __HAL_RCC_GPIOB_CLK_ENABLE();         //NSS (PB12)
		__HAL_RCC_SPI2_CLK_ENABLE();
	
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    // 3. Configurar NSS (PB12) 
    GPIO_InitStruct.Pin = GPIO_PIN_12;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;   
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Alternate = 0;               
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_SET); //inactivo inicialmente
		
}

HAL_StatusTypeDef SPI2_SendCommand(uint8_t command, uint8_t* response, uint16_t size) {
		HAL_StatusTypeDef status;

//    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_RESET);
//    printf("[DEBUG] NSS activado (LOW)\r\n");

//    // Verificar si el periférico SPI2 está listo
//    if (__HAL_SPI_GET_FLAG(&hspi2, SPI_FLAG_TXE)) {					//verificar si el buffer de transmision esta vacio, el flag SPI_FLAG_TXE es un bit del registro de estado 
//        printf("[DEBUG] SPI2 listo para transmitir\r\n");		//del perfiferico SPI que indica si el buffer de transmision esta vacio y listo para recibir nuevos datos
//    } else {
//        printf("[DEBUG] ERROR: SPI2 no está listo\r\n");
//    }

////    status = HAL_SPI_TransmitReceive(&hspi2, &command, response, size, 100); //aqui puede devolver distintos estados, 0=transmision y recepcion exitosas, 1=error generico 
////    printf("[DEBUG] Estado SPI: %d\r\n", status);														 //2=el periferico SPI esta ocupado, 3=timeout alcanzado y por lo tanto el esclavo SPI no respondio
//																																						 //en el tiempo especificado
//		
//		status = HAL_SPI_TransmitReceive(&hspi2, &command, response, size, 10);

//		switch (status) {
//			case HAL_OK:
//					printf("SPI OK. Respuesta: 0x%02X 0x%02X\r\n", response[0], response[1]);
//					break;
//			case HAL_ERROR:
//					printf("Error: SPI no inicializado o pines mal configurados.\r\n");
//					break;
//			case HAL_BUSY:
//					printf("Error: SPI ocupado.\r\n");
//					break;
//			case HAL_TIMEOUT:
//					printf("Error: Timeout. Verificar conexiones con el esclavo.\r\n");
//					break;
//		}
//		
//    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_SET);
//    printf("[DEBUG] NSS desactivado (HIGH)\r\n");
//    return status;

		uint8_t tx_data = command;
    uint32_t flags;
    
    printf("[SPI_DEBUG] Iniciando comunicación SPI. Comando: 0x%02X\r\n", command);
    printf("[SPI_DEBUG] Activando línea CS (PB12 LOW)\r\n");
    
    // Activar CS
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_RESET);
    
    printf("[SPI_DEBUG] Enviando comando: 0x%02X\r\n", tx_data);
    
    // 1. Enviar comando
    SPIdrvxd->Send(&tx_data, 1);
    
    if(flags != SPI_TRANSFER_DONE) {
        printf("[SPI_ERROR] Timeout en envío de comando. Flags recibidos: 0x%08lX\r\n", flags);
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_SET);
        return HAL_ERROR;
    }
    
    printf("[SPI_DEBUG] Comando enviado correctamente. Esperando respuesta (%d bytes)...\r\n", size);
    
    // 2. Recibir respuesta
    SPIdrvxd->Receive(response, size);
    flags = osThreadFlagsWait(SPI_TRANSFER_DONE, osFlagsWaitAny, 100);
    
    // Desactivar CS
    printf("[SPI_DEBUG] Desactivando línea CS (PB12 HIGH)\r\n");
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_SET);
    
    if(flags != SPI_TRANSFER_DONE) {
        printf("[SPI_ERROR] Timeout en recepción de respuesta. Flags recibidos: 0x%08lX\r\n", flags);
        return HAL_TIMEOUT;
    }
    
    return HAL_OK;
}
