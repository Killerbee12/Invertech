#include "Thread.h"                          // CMSIS RTOS header file
 
/*----------------------------------------------------------------------------
 *      Thread 1 'Thread_Name': Sample thread
 *---------------------------------------------------------------------------*/
 
/* Flags constants */
#define ENTER_INV 0x01
#define EXIT_INV  0x02

/* Thread ID*/
osThreadId_t tid_Display;                        // thread id
extern osThreadId_t tid_Display;                        // thread id

/* Local functions */
void Thread (void *argument);                   // thread function
static void Set_Timers (void);
void Timer_Callback_1s (void);

/* Timers IDs */
osTimerId_t id_tim_1s;
osStatus_t status_1s;

uint8_t tiempo = 0;
char lcd_text[2][20+1] = {0};
bool exitLoop = false;

int Init_Thread (void) {
 
  tid_Display = osThreadNew(Thread, NULL, NULL);
  if (tid_Display == NULL) {
    return(-1);
  }
  
  Set_Timers();
 
  return(0);
}
 
void Thread (void *argument) {
  uint32_t flagNFC = 0x0000;
  /* LCD Initialization */
  LCD_Initialize ();
  
  /* Timer Initialization */
  osTimerStart(id_tim_1s, 1000);
 
  while (1) {
    
    /* 1º) Primer panel: modo bajo consumo. */
    strcpy(lcd_text[0], "  Consumo actual BC:");
    strcpy(lcd_text[1], "      0.123 A   ");
    escrituraLCD_V2(1, lcd_text[0]);
    escrituraLCD_V2(2, lcd_text[1]);
    LCD_Update();
    
    flagNFC = osThreadFlagsWait(ENTER_INV, osFlagsWaitAll, osWaitForever);
    
    if((flagNFC & ENTER_INV) == ENTER_INV){
      flagNFC = 0x0000; //Flag reset
      
      /* 2º) Segundo panel: NFC detectado. */
      LCD_Clean();
      strcpy(lcd_text[0], "      Bienvenido    ");
      strcpy(lcd_text[1], "    al invernadero!  ");
      escrituraLCD_V2(1, lcd_text[0]);
      escrituraLCD_V2(2, lcd_text[1]);
      LCD_Update();
      osDelay(5000);
      
      exitLoop = false;
      
      do{
        /* 3º) Consumo actual de la tarjeta. */
        LCD_Clean();
        strcpy(lcd_text[0], "   Consumo actual:   ");
        strcpy(lcd_text[1], "      0.123 A      ");
        escrituraLCD_V2(1, lcd_text[0]);
        escrituraLCD_V2(2, lcd_text[1]);
        LCD_Update();
        osDelay(10000);
        
        /* 4º) Primeras medidas. */
        LCD_Clean();
        strcpy(lcd_text[0], "L:1234.1 lx w: 78.1%");
        strcpy(lcd_text[1], "   CA: 439.1 PM   ");
        escrituraLCD_V2(1, lcd_text[0]);
        escrituraLCD_V2(2, lcd_text[1]);
        LCD_Update();
        osDelay(10000);
        
        /* 5º) Segundas medidas. */
        LCD_Clean();
        strcpy(lcd_text[0], "    T: 24.1 *C    ");
        strcpy(lcd_text[1], "     H: 34 %      ");
        escrituraLCD_V2(1, lcd_text[0]);
        escrituraLCD_V2(2, lcd_text[1]);
        LCD_Update();
        
        flagNFC = osThreadFlagsWait(ENTER_INV, osFlagsWaitAll, 10000U);
        if((flagNFC & EXIT_INV) == EXIT_INV){exitLoop = true;}
      }while(!exitLoop); //Sale al recibir el segundo flag del NFC (salida del invernadero)
    }
    
    /* 6º) NFC de salida detectado (mismo ID). */
    LCD_Clean();
    strcpy(lcd_text[0], "    Hasta luego!   ");
    strcpy(lcd_text[1], "   Vuelve pronto!   ");
    escrituraLCD_V2(1, lcd_text[0]);
    escrituraLCD_V2(2, lcd_text[1]);
    LCD_Update();
    osDelay(5000);
    
    /* 7º) NFC de salida detectado (mismo ID). */
//    LCD_Clean();
//    strcpy(lcd_text[0], "Consumo actual BC:");
//    strcpy(lcd_text[1], "   0.123 A   ");
//    escrituraLCD_V2(1, lcd_text[0]);
//    escrituraLCD_V2(2, lcd_text[1]);
//    LCD_Update ();
    
//    osThreadYield();                            // suspend thread
  }
}

static void Set_Timers (void){
  
  id_tim_1s = osTimerNew((osTimerFunc_t)&Timer_Callback_1s, osTimerPeriodic, NULL, NULL);
  
}

/* This timer will simulate when NFC card is detected */
void Timer_Callback_1s (void){
  
  //Enviar flag ENTER_INV cuando pasen 10 segundos
  tiempo++;
  if(tiempo == 10){
    osThreadFlagsSet(tid_Display, ENTER_INV);
  }//Enviar flag EXIT_INV cuando pase 1 minuto
  if(tiempo == 60){
    tiempo = 0;
    osThreadFlagsSet(tid_Display, EXIT_INV);
  }
  
}
