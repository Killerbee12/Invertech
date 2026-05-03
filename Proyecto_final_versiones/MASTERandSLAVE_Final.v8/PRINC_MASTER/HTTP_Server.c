/*------------------------------------------------------------------------------
 * MDK Middleware - Component ::Network
 * Copyright (c) 2004-2019 Arm Limited (or its affiliates). All rights reserved.
 *------------------------------------------------------------------------------
 * Name:    HTTP_Server.c
 * Purpose: HTTP Server example
 *----------------------------------------------------------------------------*/

#include <stdio.h>

#include "main.h"

#include "rl_net.h"                     // Keil.MDK-Pro::Network:CORE

#include "stm32f4xx_hal.h"              // Keil::Device:STM32Cube HAL:Common
//#include "Board_LED.h"                  // ::Board Support:LED
#include "LEDs.h"                  			// ::Board Support:LED
#include "Board_Buttons.h"              // ::Board Support:Buttons
//#include "Board_ADC.h"                  // ::Board Support:A/D Converter
#include "adc.h"
//#include "Board_GLCD.h"                 // ::Board Support:Graphic LCD
#include "Thlcd.h"                      // LCD
//#include "GLCD_Config.h"                // Keil.MCBSTM32F400::Board Support:Graphic LCD
#include "hcsr04.h"
#include "Principal_Master.h"
#include "AT24C256.h"
#include "Thlcd.h"


// Main stack size must be multiple of 8 Bytes
#define APP_MAIN_STK_SZ (1024U)
uint64_t app_main_stk[APP_MAIN_STK_SZ / 8];
const osThreadAttr_t app_main_attr = {
  .stack_mem  = &app_main_stk[0],
  .stack_size = sizeof(app_main_stk)
};

//extern GLCD_FONT GLCD_Font_6x8;
//extern GLCD_FONT GLCD_Font_16x24;

extern uint16_t AD_in          (uint32_t ch);
extern uint8_t  get_button     (void);
extern void     netDHCP_Notify (uint32_t if_num, uint8_t option, const uint8_t *val, uint32_t len);

extern bool LEDrun;
//extern char lcd_text[2][20+1];

extern MEDIDAS_t meas_global;

extern osThreadId_t TID_Display;
extern osThreadId_t TID_Led;
//extern osThreadId_t TID_BH1750;
extern osThreadId_t TID_PRINC_MASTER;

extern void UartTx  (void *arg);
extern void UartRx  (void *arg);	

bool LEDrun;
//char lcd_text[2][20+1] = { "LCD line 1",
//                           "LCD line 2" };
													 
MEDIDAS_t meas_global;
													 

/* Thread IDs */
osThreadId_t TID_Display;
osThreadId_t TID_Led;
osThreadId_t TID_PRINC_MASTER;
extern osThreadId_t TID_UartTx;
extern osThreadId_t TID_UartRx;
													 
/* Thread declarations */
//static void BlinkLed (void *arg);
//static void Display  (void *arg);
//extern void EvrNetHTTPs_ShowUserCredentials	(	const char * 	credentials,uint32_t 	length);
//char admin[5];

__NO_RETURN void app_main (void *arg);

///* Read analog inputs */
//uint16_t AD_in (uint32_t ch) {
//  int32_t val = 0;

//  switch(ch){
//    case 0:
//      val = ADC_getVoltage(&adchandle , 13 ); //get values from channel 13->ADC123_IN13
//    break;
//    case 1:
//      val = ADC_getVoltage(&adchandle , 10 ); //get values from channel 10->ADC123_IN10
//    break;
//    
//  }
//  
//  return ((uint16_t)val);
//}

/* Read digital inputs */
uint8_t get_button (void) {
  return ((uint8_t)Buttons_GetState ());
}

/* IP address change notification */
void netDHCP_Notify (uint32_t if_num, uint8_t option, const uint8_t *val, uint32_t len) {

  (void)if_num;
  (void)val;
  (void)len;

  if (option == NET_DHCP_OPTION_IP_ADDRESS) {
    /* IP address change, trigger LCD update */
    osThreadFlagsSet (TID_Display, 0x01);
  }
}

//static __NO_RETURN void AQ_HUM (void *arg){
//	
//	(void)arg;
//  
//  Init_Thbme680();
//  
//  while(1){
//    
//    osMessageQueueGet(mid_MsgQueue_bme680, &rx_msg_bme680, NULL, osWaitForever);
//    humidity = rx_msg_bme680.humidity;
//    air_quality = rx_msg_bme680.iaq;
//    
//  }
//  
//}
//  
//static __NO_RETURN void Water_Level (void *arg){
//	
//	(void)arg;
//	
//	osDelay(2000);  // ESPERO A ARRANCAR TODO EL SISTEMA OPERATIVO
//  
//  GPIO_HCSR04 ();
//  IC_TIM4_Initialization ();
//  initMBED_leds ();
//	
//	while(1){
//    // Insert thread code here...
//		
////		osThreadFlagsWait(BRIGHT_MEASURE, osFlagsWaitAny, osWaitForever);
//		quantity = getMeasure();
//    if (quantity >= 0.0f){
//      ledsON(quantity);
//      printf("Nivel de agua en el tanque: %.1f%%\n", quantity);
//    }else{
//      printf("Error en la medida\n");
//    }
//    osDelay(1000);
//		
//    //osThreadYield();															// suspend thread
//    
//  }
//	
//}

//static __NO_RETURN void Luminosity (void *arg){
//	
//	(void)arg;
//	
//	osDelay(2000);  // ESPERO A ARRANCAR TODO EL SISTEMA OPERATIVO
//  
//  Init_I2C();
//	Init_BH1750();
//	
//	while(1){
//    // Insert thread code here...
//		
////		osThreadFlagsWait(BRIGHT_MEASURE, osFlagsWaitAny, osWaitForever);
//		lum = Brightness_Reading();
//		osDelay(1000);
//		
//    //osThreadYield();															// suspend thread
//    
//  }
//	
//}

/*----------------------------------------------------------------------------
  Thread 'Display': LCD display handler
 *---------------------------------------------------------------------------*/
//static __NO_RETURN void Display (void *arg) {

//  (void)arg;
//  
//	//Inicializacion del LCD
//  Init_PinesGPIO();
//  LCD_Reset();
//  LCD_Init();
//	cleanLCD();
//  LCD_Update();

//  while(1) {
//    /* Wait for signal from DHCP */
//    osThreadFlagsWait (0x01U, osFlagsWaitAll, osWaitForever);
//		
//		cleanLCD();

//    /* Display user text line 1 */
//		write_lcd(lcd_text[0],1, strlen(lcd_text[0]));
//		/* Display user text line 2 */
//		write_lcd(lcd_text[1],2, strlen(lcd_text[1]));
//		
////    LCD_Update();
//    
//  }
//}

/*----------------------------------------------------------------------------
  Thread 'BlinkLed': Blink the LEDs on an eval board
 *---------------------------------------------------------------------------*/
static __NO_RETURN void BlinkLed (void *arg) {	// Función que hace que los leds vayan parpadeando
  const uint8_t led_val[16] = { 0x48,0x88,0x84,0x44,0x42,0x22,0x21,0x11,
                                0x12,0x0A,0x0C,0x14,0x18,0x28,0x30,0x50 };
  uint32_t cnt = 0U;
	
  (void)arg;

  LEDrun = true;
																
	
	int i=0;															
																
  while(1) {
    /* Every 100 ms */
    if (LEDrun == true) {
//      LED_SetOut (led_val[cnt]);
//			Encender_Apagar_LEDs(led_val[cnt]);
      if (++cnt >= sizeof(led_val)) {
        cnt = 0U;
      }
    }
    
    
		
//    osDelay (1000);
		
  }
}

/*----------------------------------------------------------------------------
  Main Thread 'main': Run Network
 *---------------------------------------------------------------------------*/
__NO_RETURN void principal_Master (void *arg) {
  
	
  (void)arg;
	
	while(1){
//    EvrNetHTTPs_ShowUserCredentials(admin, strlen(admin));
		automata_PrincipalMaster();
		
	}
}
/*----------------------------------------------------------------------------
  Main Thread 'main': Run Network
 *---------------------------------------------------------------------------*/
__NO_RETURN void app_main (void *arg) {
  (void)arg;

	// Inicializacion de los LEDs
//  Init_LEDs();
	
	// Inicializacion de los ADCs
//	ADC1_pins_F429ZI_config(); //specific PINS configuration
//	ADC_Init_Single_Conversion(&adchandle , ADC1); //ADC1 configuration
	
  netInitialize ();			// Inicializa un monton de cosas del Ethernet

//  TID_Led     = osThreadNew (BlinkLed, NULL, NULL);
	
//  TID_Display = osThreadNew (Display,  NULL, NULL);
//	TID_BH1750 = osThreadNew (Luminosity,  NULL, NULL);
//	TID_HCSR04 = osThreadNew (Water_Level,  NULL, NULL);
//  TID_BME680 = osThreadNew (AQ_HUM,  NULL, NULL);
	TID_PRINC_MASTER = osThreadNew(principal_Master, NULL, NULL);
	Init_LCD ();
  TID_UartTx     = osThreadNew (UartTx, NULL, NULL);
	TID_UartRx     = osThreadNew (UartRx, NULL, NULL);
  
  osThreadExit();
}
