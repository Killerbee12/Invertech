//#include "placaMaster.h"
#include "Driver_SPI.h"
#include "Thread.h"                          // CMSIS RTOS header file

//		SPI DRIVER
extern ARM_DRIVER_SPI Driver_SPI3;
ARM_DRIVER_SPI* SPIdrv = &Driver_SPI3;

//    TIMER y GPIO
TIM_HandleTypeDef htim7;
GPIO_InitTypeDef  GPIO_InitStruct;

void mySPI_callback(uint32_t event){
    switch (event)
    {
    case ARM_SPI_EVENT_TRANSFER_COMPLETE:
        /* Success: Wakeup Thread */
        osThreadFlagsSet(tid_Thread, S_TRANS_DONE_SPI); 
        break;
    case ARM_SPI_EVENT_DATA_LOST:
        /*  Occurs in slave mode when data is requested/sent by master
            but send/receive/transfer operation has not been started
            and indicates that data is lost. Occurs also in master mode
            when driver cannot transfer data fast enough. */
        break;
    case ARM_SPI_EVENT_MODE_FAULT:
        /*  Occurs in master mode when Slave Select is deactivated and
            indicates Master Mode Fault. */
        break;
    }
}
/*
		Función que genera el retardo en microsegundos especificado como parámetro. 

		Inicialmente se usará la función HAL_delay() que usa el Systck como base de tiempos.

		Esta función finalmente hará uso del Timer 7 para generar el retardo. 
*/

void delay_us(uint32_t n_microsegundos){
	__HAL_TIM_SET_AUTORELOAD(&htim7, n_microsegundos-1);
	HAL_TIM_Base_Start(&htim7);
	
	if(n_microsegundos!=1)
		while(!__HAL_TIM_GET_FLAG(&htim7, TIM_FLAG_UPDATE));
		
	__HAL_TIM_CLEAR_FLAG(&htim7, TIM_FLAG_UPDATE);
	HAL_TIM_Base_Stop(&htim7);
  __HAL_TIM_SET_COUNTER(&htim7, 0);
}

void GPIO_Init(void){
  TIM_HandleTypeDef htim7;
	
//	__HAL_RCC_GPIOA_CLK_ENABLE();
//	__HAL_RCC_GPIOF_CLK_ENABLE();	
  __HAL_RCC_GPIOG_CLK_ENABLE();	
  
	GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull  = GPIO_PULLUP;
	
//  // RESET PIN PA6
//	GPIO_InitStruct.Pin   = GPIO_PIN_6; 
//	HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
//	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_SET);
//  
//  // A0 PIN PF13
//	GPIO_InitStruct.Pin   = GPIO_PIN_13;  
//	HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);
//	HAL_GPIO_WritePin(GPIOF, GPIO_PIN_13, GPIO_PIN_SET);
  
  // CS PIN PG3
	GPIO_InitStruct.Pin   = GPIO_PIN_3;
	HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);
	HAL_GPIO_WritePin(GPIOG, GPIO_PIN_3, GPIO_PIN_SET);
}

void TIM7_Init(void){
	
	__HAL_RCC_TIM7_CLK_ENABLE(); //Habilita el periferico TIM7
  
	htim7.Instance  = TIM7;
	htim7.Init.Prescaler = 83; //84MHz/84 = 1 MHz 
	//htim7.Init.Period = 999; //1ms
  
 	HAL_TIM_Base_Init(&htim7); //Configura el timer
  
	__HAL_TIM_CLEAR_FLAG(&htim7, TIM_FLAG_UPDATE);//////LIMPIAR ESTE FLAG ES IMPORTANTE
}

/**

  Funcion de reset del LCD que configura la interfaz SPI 
*/
void SPI_Init(void){
    //Inicializacion y configuracion del SPI driver
    SPIdrv->Initialize(mySPI_callback);
    SPIdrv->PowerControl(ARM_POWER_FULL);
    SPIdrv->Control(ARM_SPI_MODE_MASTER | ARM_SPI_CPOL1_CPHA1 | ARM_SPI_MSB_LSB | ARM_SPI_DATA_BITS(8), 20000000);
		
		TIM7_Init();
		GPIO_Init();
	
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_RESET);
		delay_us(10);
		
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_SET);
		delay_us(1);		
		
}

void SPI_Read(void){
	
}

void SPI_Write(unsigned char data){
		// Selecciono CS = 0
	HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_RESET);
	
	// Selecciono A0 = 1
	//HAL_GPIO_WritePin(GPIOF, GPIO_PIN_13, GPIO_PIN_SET);
	
	// Escribo un dato (data) usando la funcion Send
	SPIdrv->Send(&data, sizeof(data));
	
	// Esperamos a que se libere el bus SPI
	
	osThreadFlagsWait(S_TRANS_DONE_SPI, osFlagsWaitAny, osWaitForever);
	
	// Selecciono CS = 1
	HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_SET);
}