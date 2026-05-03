#include "Principal_Master.h"
//#include "LEDs.h"
#include "AT24C256.h"
#include "SNTP.h"

extern RTC_HandleTypeDef rtchandler;

// VARIABLES GLOBALES
uint8_t comando = NULL;

//Auxiliares
uint32_t auxiliar_despertar;
uint32_t auxiliarmedida;
uint32_t aux;
bool auxbool=true;

//Memoria EEPROM
uint16_t temperatura_leida = 0;
uint16_t humedad_leida = 0;
uint8_t calidad_aire_leida = 0;
uint32_t luminosidad_leida = 0;
uint16_t consumo_leida = 0;
uint16_t nivel_agua_leida = 0;

//Interrupciones NFC and WEB
bool NFC;
bool web;
extern bool web;
//PRESENCIAL
osTimerId_t tim_id2;  
static uint32_t exec2;

Estados_Principal_t estadoMaster = INIT;
extern Estados_Principal_t estadoMaster;

char circBuff[20][90] = {"H: 19:03:22 | T: 25.3ºC | H: 43.1% | WL: 56.3% | L: 467.4 lx | CA: 10 PM",
                         "H: 19:03:22 | T: 25.3ºC | H: 43.1% | WL: 56.3% | L: 467.4 lx | CA: 10 PM",
                         "H: 19:03:22 | T: 25.3ºC | H: 43.1% | WL: 56.3% | L: 467.4 lx | CA: 10 PM",
                         "H: 19:03:22 | T: 25.3ºC | H: 43.1% | WL: 56.3% | L: 467.4 lx | CA: 10 PM",
                         "H: 19:03:22 | T: 25.3ºC | H: 43.1% | WL: 56.3% | L: 467.4 lx | CA: 10 PM",
                         "H: 19:03:22 | T: 25.3ºC | H: 43.1% | WL: 56.3% | L: 467.4 lx | CA: 10 PM",
                         "H: 19:03:22 | T: 25.3ºC | H: 43.1% | WL: 56.3% | L: 467.4 lx | CA: 10 PM",
                         "H: 19:03:22 | T: 25.3ºC | H: 43.1% | WL: 56.3% | L: 467.4 lx | CA: 10 PM"};
extern char circBuff[20][90];


// Declaracion de funciones static
static bool entrada_NFC(bool activo_NFC);
static bool entrada_WEB(bool activo_WEB);
static void init_despertar_Slave(void);


void despertar_Slave(void);
void guardar_Memory(void);
extern void despertar_Slave(void);
extern void guardar_Memory(void);

//int i=0;
static uint32_t dormir_Slave(void);

void automata_PrincipalMaster(void){
	switch(estadoMaster){
		case STANBY:
			//  La Web y el modo Presencial estan inactivos, la placa Slave se duerme
      ledsOFF();	
      dormir_Slave();
    
			//printf("ACK de confirmación recibido\n\r");
		
		uint32_t flagAlarma = osThreadFlagsWait(0x70, osFlagsWaitAny, osWaitForever);
		// Esperar Alarma cada x tiempo
				if(flagAlarma == 0x10){
          RTC_SetAlarm();
					//printf("Las medidas se han recibido correctamente\n\r");
					
					despertar_Slave();
					comando = MEAS;
					osThreadFlagsSet(TID_UartTx, 0xFF);
									// Esperar confirmacion
					auxiliarmedida = osThreadFlagsWait(MEAS, osFlagsWaitAny, osWaitForever);
				}
				
					
				// PARA SALIR DE ESTE MODO, se tiene que pasar la tarjeta NFC o una señal por la web
				if(insideGreenhouse){
					despertar_Slave();
          HAL_RTC_DeactivateAlarm(&rtchandler, RTC_ALARM_A);
					//osTimerStart(tim_id2, 5000U); 
					estadoMaster = PRESENCIAL;
				}
				if(web){
					despertar_Slave();
					estadoMaster = WEB;
				}
		  
		break;
		
		case INIT:
			UART_Init();
			Init_Timers();
			I2C_Inicialize();
			RTC_Init();
			RTC_SetAlarm();
			RTC_Time_Config(0x00,0x00,0x00);
			init_despertar_Slave();
      Init_Altavoz();
      Init_RFID();
      initMBED_leds ();
//		  web = false;
		
		  osDelay(6000);
      SNTP_Init ();
		  //printf("INVERT TECH se ha configurado correctamente\n\r");
			estadoMaster = STANBY;
		break;
		
		case PRESENCIAL:
			
			
			if(insideGreenhouse){
				//printf(" MODO PRESENCIAL \n\n\n\r");
//				auxbool=true;
				comando = MEAS;
				osThreadFlagsSet(TID_UartTx, 0xFF);
				ledsON(meas_global.quantity);
								// Esperar confirmacion
				auxiliarmedida = osThreadFlagsWait(MEAS, osFlagsWaitAny, osWaitForever);
				osDelay(2000);
			}else{
				//osTimerStop(tim_id2); 
				if(web){
					estadoMaster = WEB;
				}else{
          RTC_SetAlarm ();
				  estadoMaster = STANBY;
        }
			}
			
		break;
		
		case WEB:
			comando = INIT_WEB;
      ledsOFF();
		  osThreadFlagsSet(TID_UartTx, 0xFF);
//			osThreadFlagsWait(0x04,osFlagsWaitAny,osWaitForever);
			leer_todas_las_medidas(&temperatura_leida, &humedad_leida, &calidad_aire_leida, &luminosidad_leida, &consumo_leida, &nivel_agua_leida);
        
//		printf("Accion %d:\n", i + 1);
//		printf("  Temperatura     -> Leído: 0x%04X\n", temperatura_leida);
//		printf("  Humedad         -> Leído: 0x%04X\n",  humedad_leida);
//		printf("  Calidad Aire    -> Leído: 0x%02X\n",  calidad_aire_leida);
//		printf("  Luminosidad     ->  Leído: 0x%06X\n",  luminosidad_leida);
//		printf("  Consumo         -> Leído: 0x%04X\n",  consumo_leida);
//		printf("  Nivel Agua      -> Leído: 0x%04X\n\n",  nivel_agua_leida);
		
		  if(!web){
				if(insideGreenhouse){
					//osTimerStart(tim_id2, 5000U); 
					estadoMaster = PRESENCIAL;
				}else{
          RTC_SetAlarm ();
				  estadoMaster = STANBY;
        }
			}
    osDelay(1000);  
		break;
	}
}

void despertar_Slave(void){
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_SET);
	comando = WAKE_UP;
	osThreadFlagsSet(TID_UartTx, 0xFF);
//	osThreadFlagsClear(0xFF);
	auxiliar_despertar = osThreadFlagsWait(0x80, osFlagsWaitAll, osWaitForever);
	
}
static uint32_t dormir_Slave(void){
	uint32_t aux;
	comando = SLEEP;
	osThreadFlagsSet(TID_UartTx, 0xFF);
//	osThreadFlagsClear(0xFF);
	aux = osThreadFlagsWait(0x08, osFlagsWaitAll, osWaitForever);
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_RESET);
	return aux;

}
static void init_despertar_Slave(void){
	
	// INICIALIZACIÓN DEL GPIO PARA DESPERTAR EL SLAVE
	__HAL_RCC_GPIOB_CLK_ENABLE();
	
	GPIO_InitTypeDef despertar ={
		.Pin = GPIO_PIN_1,
		.Mode = GPIO_MODE_OUTPUT_PP,
		.Pull = GPIO_PULLUP,
		.Speed = GPIO_SPEED_FREQ_VERY_HIGH
	};
	
	HAL_GPIO_Init(GPIOB, &despertar);
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_RESET);
}

//static bool entrada_NFC(bool activo_NFC){
//	
//	// CON UN FLAG PROVENIENTE DEL HILO DEL NFC ACTIVAMOS o DESACTIVAMOS EL BOLEANO
////	osThreadFlagsWait(0x20, osFlagsWaitAny, osWaitForever);
//	if(i==4)
//		activo_NFC=true;
//		
//	return activo_NFC;
//}

static bool entrada_WEB(bool activo_WEB){
	
	// CON UN FLAG PROVENIENTE DE LA WEB ACTIVAMOS o DESACTIVAMOS EL BOLEANO
//	osThreadFlagsWait(0x40, osFlagsWaitAny, osWaitForever);
	
	return activo_WEB;
}

void guardar_Memory(void){
	//printf("Se ha guardado en la memoria\n\r");
}

//Timer Presencial

static void Timer_Callback_Presencial (void const *arg) {
	
//	osThreadFlagsSet(TID_PRINC_MASTER, 0x02);
	auxbool=false;

}

int Init_Timers (void) {
  osStatus_t status;                            

  exec2 = 2U;
  tim_id2 = osTimerNew((osTimerFunc_t)&Timer_Callback_Presencial, osTimerPeriodic, &exec2, NULL);
  if (tim_id2 != NULL) {  // Periodic timer created
    // start timer with periodic 1000ms interval
           
    if (status != osOK) {
      return -1;
    }
  }
  return NULL;
}
