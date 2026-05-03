#include "test.h"                          // CMSIS RTOS header file
 
/*----------------------------------------------------------------------------
 *      Thread 1 'Thread_Name': Sample thread
 *---------------------------------------------------------------------------*/

/* Thread ID*/
osThreadId_t tid_Display;                        // thread id
extern osThreadId_t tid_Display;                        // thread id

/* Local functions */
void Thread (void *argument);                   // thread function
static void Set_Timers (void);

char lcd_text[2][20+1] = {0};
bool exitLoop = false;
uint32_t flagNFC = 0x0000;

int Init_Thread (void) {
 
  tid_Display = osThreadNew(Thread, NULL, NULL);
  if (tid_Display == NULL) {
    return(-1);
  }
 
  return(0);
}
 
void Thread (void *argument) {
  
  /* LCD Initialization */
  LCD_Initialize ();
  
  /* Timer Initialization */
//  osTimerStart(id_tim_1s, 1000U);
 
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
      
      while(!exitLoop){
        /* 3º) Consumo actual de la tarjeta. */
        LCD_Clean();
        strcpy(lcd_text[0], "   Consumo actual:   ");
        strcpy(lcd_text[1], "      0.123 A      ");
        escrituraLCD_V2(1, lcd_text[0]);
        escrituraLCD_V2(2, lcd_text[1]);
        LCD_Update();
        
        flagNFC = osThreadFlagsWait(EXIT_INV, osFlagsWaitAll, 10000U);
        if(flagNFC == EXIT_INV){ //Devuelve 0xFFFFFFFE, por eso entraba en el if porque hacía & con 0x02
          exitLoop = true;
          break;
        }
        
        /* 4º) Primeras medidas. */
        LCD_Clean();
        strcpy(lcd_text[0], "L:1234.1 lx w: 78.1%");
        strcpy(lcd_text[1], "   CA: 439.1 PM   ");
        escrituraLCD_V2(1, lcd_text[0]);
        escrituraLCD_V2(2, lcd_text[1]);
        LCD_Update();
        
        flagNFC = osThreadFlagsWait(EXIT_INV, osFlagsWaitAll, 10000U);
        if(flagNFC == EXIT_INV){ //Devuelve 0xFFFFFFFE, por eso entraba en el if porque hacía & con 0x02
          exitLoop = true;
          break;
        }
        
        /* 5º) Segundas medidas. */
        LCD_Clean();
        strcpy(lcd_text[0], "    T: 24.1 *C    ");
        strcpy(lcd_text[1], "     H: 34 %      ");
        escrituraLCD_V2(1, lcd_text[0]);
        escrituraLCD_V2(2, lcd_text[1]);
        LCD_Update();
        
        flagNFC = osThreadFlagsWait(EXIT_INV, osFlagsWaitAll, 10000U);
        if(flagNFC == EXIT_INV){ //Devuelve 0xFFFFFFFE, por eso entraba en el if porque hacía & con 0x02
          exitLoop = true;
          break;
        }
      }
    }
    
    /* 6º) NFC de salida detectado (mismo ID). */
    LCD_Clean();
    strcpy(lcd_text[0], "    Hasta luego!   ");
    strcpy(lcd_text[1], "   Vuelve pronto!   ");
    escrituraLCD_V2(1, lcd_text[0]);
    escrituraLCD_V2(2, lcd_text[1]);
    LCD_Update();
    osDelay(5000);
    
//    osThreadYield();                            // suspend thread
  }
}
