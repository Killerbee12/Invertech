#include "Principal_Master.h"
//#include "LEDs.h"

// VARIABLES GLOBALES
uint8_t comando = NULL;
uint8_t meas_save = 0;
extern uint8_t meas_save;

bool NFC;
bool web;

typedef enum{
	INIT,
	STANBY,
	PRESENCIAL,
	WEB,
}Estados_Principal_t;

Estados_Principal_t estadoMaster = INIT;

MEDIDAS_t meas_global;
MEDIDAS_t meas; //Queue
extern MEDIDAS_t meas_global;

extern uint8_t h, m, s;

// Declaracion de funciones static
static bool entrada_NFC(bool activo_NFC);
static bool entrada_WEB(bool activo_WEB);
static void init_despertar_Slave(void);
static void despertar_Slave(void);
static void guardar_Memory(void);

extern char web_buffer[BUFFER_SIZE][STRING_SIZE];
extern uint8_t buffer_index;

void automata_PrincipalMaster(void){
	switch(estadoMaster){
		case STANBY:
			//  La Web y el modo Presencial estan inactivos, la placa Slave se duerme
		  comando = SLEEP;    // Lanzar un flag al compc del master
		  osThreadFlagsSet(tid_Thread, 0xFF);
		
		  osStatus_t status_conf = osThreadFlagsWait(0xFF, osFlagsWaitAny, 5000);
			if(status_conf == 0xFF){
//				printf("ACK de confirmación recibido\n\r");
				
				// ENVIAR MEDIDAS CADA MEDIA HORA, utilizar alarma
/** Configurar y activar alarma **/
				
					despertar_Slave();
					comando = MEAS;
				  osThreadFlagsSet(tid_Thread, 0xFF);
				
					// Esperar confirmacion
					osThreadFlagsWait(0xFF, osFlagsWaitAny, osWaitForever);

				// PARA SALIR DE ESTE MODO, se tiene que pasar la tarjeta NFC o una señal por la web
				if(entrada_NFC(NFC)){
					despertar_Slave();
					estadoMaster = PRESENCIAL;
				}
				if(entrada_WEB(web)){
					despertar_Slave();
					estadoMaster = WEB;
				}
				
//				osDelay(5000);    // Simula la alarma
			}else
			  printf("Comunicacion fallida\n\r");
		  
		break;
		
		case INIT:
			init_despertar_Slave();
		  osDelay(5000);
		  printf("INVERT TECH se ha configurado correctamente\n\r");
			estadoMaster = STANBY;
		break;
		
		case PRESENCIAL:
			comando = INIT_PRESENCIAL;
		  osThreadFlagsSet(tid_Thread, 0xFF);
		
		  if(!entrada_NFC(NFC)){
				if(entrada_WEB(web)){
					estadoMaster = WEB;
				}else
				  estadoMaster = STANBY;
			}
			
		break;
		
		case WEB:
			comando = INIT_WEB;
		  osThreadFlagsSet(tid_Thread, 0xFF);
			
		
		  if(!entrada_WEB(web)){
				if(entrada_NFC(NFC)){
					estadoMaster = PRESENCIAL;
				}else
				  estadoMaster = STANBY;
			}
		break;
	}
}

void all_Measure(MEDIDAS_t* medidas){
  
  osStatus_t statusMedidas = osMessageQueueGet(mid_Enviar_Master, &meas, NULL, 1000);
  
  if(statusMedidas == osOK){
    medidas->temperatura = meas.temperatura;
    guardar_temperatura(meas.temperatura);
    medidas->humidity = meas.humidity;
    guardar_humedad(meas.humidity);
    medidas->lum = meas.lum;
    guardar_luminosidad(meas.lum);
    medidas->air_quality = meas.air_quality;
    guardar_calidad_aire(meas.air_quality);
    medidas->consumo = meas.consumo;		
    medidas->quantity = meas.quantity;
    guardar_nivel_agua(meas.quantity);
    guardar_hora(h, m, s);
    
    printf("[GUARDADO] H: %02d:%02d:%02d | T: %.1f | H: %.1f | L: %.1f | AQ: %.1d | WL: %.1f\n", h, m, s, meas.temperatura,
           meas.humidity, meas.lum, meas.air_quality, meas.quantity);
	}
}

static void despertar_Slave(void){
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_SET);
	osDelay(1000);
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_RESET);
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

static bool entrada_NFC(bool activo_NFC){
	
	// CON UN FLAG PROVENIENTE DEL HILO DEL NFC ACTIVAMOS o DESACTIVAMOS EL BOLEANO
	
	
	return activo_NFC;
}

static bool entrada_WEB(bool activo_WEB){
	
	// CON UN FLAG PROVENIENTE DE LA WEB ACTIVAMOS o DESACTIVAMOS EL BOLEANO
	
	return activo_WEB;
}

static void guardar_Memory(void){
//	printf("Se ha guardado en la memoria\n\r");
}

