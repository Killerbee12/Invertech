#include "AT24C256.h"

static void I2C_SignalEvent(uint32_t event);

extern ARM_DRIVER_I2C Driver_I2C1;
static ARM_DRIVER_I2C *I2Cdrv = &Driver_I2C1; //Manejador del bus I2C
static volatile uint32_t I2C_Event; //Eventos que se producen con respecto al protocolo I2C

uint8_t temp_index = 0;
uint8_t hum_index = 0;
uint8_t air_index = 0;
uint8_t light_index = 0;
uint8_t water_index = 0;
uint8_t cons_index = 0;
uint8_t hora_index = 0;

uint8_t temp_read_index = 0;
uint8_t hum_read_index = 0;
uint8_t air_read_index = 0;
uint8_t light_read_index = 0;
uint8_t water_read_index = 0;
uint8_t cons_read_index = 0;
uint8_t hora_read_index = 0;

uint8_t write_buffer[PAGE_SIZE]; 
uint8_t read_buffer[PAGE_SIZE];      

/* Prueba Aitor */
char web_buffer[BUFFER_SIZE][STRING_SIZE];
uint8_t buffer_index = 0;

extern char web_buffer[BUFFER_SIZE][STRING_SIZE];
extern uint8_t buffer_index;

static void I2C_SignalEvent (uint32_t event) {
  //Guardamos el evento que se ha producido
  I2C_Event |= event;
}

void I2C_Inicialize(void) {
  uint8_t val; //Variable para almacenar el dato recibido de prueba del bus I2C
	
	//Inicializamos el driver especificando la función que vamos a emplear para gestionar sus eventos
  I2Cdrv->Initialize (I2C_SignalEvent);
  
	//Especificamos las características del bus I2C
  I2Cdrv->PowerControl (ARM_POWER_FULL);
  I2Cdrv->Control      (ARM_I2C_BUS_SPEED, ARM_I2C_BUS_SPEED_FAST);
  I2Cdrv->Control      (ARM_I2C_BUS_CLEAR, 0);
  
}

uint8_t writememory( uint8_t* WriteData, uint32_t longwrite){
  
	//Limpiamos los flags de eventos al realizar una nueva transmisión
  I2C_Event = 0U;
	//Transmitimos la dirección del registro donde escribir y sus datos
  I2Cdrv->MasterTransmit (ADDRESS_MEMORIA, WriteData, longwrite, false);
	//Esperemos hasta que se realice la transmisión
  while ((I2C_Event & ARM_I2C_EVENT_TRANSFER_DONE) == 0U);
	//Comprobamos que todos los datos se han transmitido
  if ((I2C_Event & ARM_I2C_EVENT_TRANSFER_INCOMPLETE) != 0U) return -1;
	
	return 0;
}

uint8_t readmemory(uint8_t* Registerdirectory, uint8_t* data, uint32_t longlecture){
  
  //Direccion del registro
  //Limpiamos los flags de eventos al realizar una nueva transmisión
  I2C_Event = 0U;
		//Transmitimos la dirección del registro a leer
  I2Cdrv->MasterTransmit (ADDRESS_MEMORIA, Registerdirectory, 2, true);
		//Esperemos hasta que se realice la transmisión
  while ((I2C_Event & ARM_I2C_EVENT_TRANSFER_DONE) == 0U);
		//Comprobamos que todos los datos se han transmitido
  if ((I2C_Event & ARM_I2C_EVENT_TRANSFER_INCOMPLETE) != 0U) return -1;
	
	//Lectura datos registro
		//Limpiamos los flags de eventos al realizar una nueva transmisión
  I2C_Event = 0U;
		//Solicitamos recibir los datos
  I2Cdrv->MasterReceive (ADDRESS_MEMORIA, data, longlecture , false);
		//Esperemos hasta que se realice la transmisión
  while ((I2C_Event & ARM_I2C_EVENT_TRANSFER_DONE) == 0U);
  	//Comprobamos que todos los datos se han transmitido
  if ((I2C_Event & ARM_I2C_EVENT_TRANSFER_INCOMPLETE) != 0U) return -1;

	return 0;
}

void guardar_medida(uint16_t base_addr, uint8_t* data, uint8_t data_len, uint8_t* index) {
    // Calculamos cuántas entradas caben por página según el tamaño de los datos
    uint8_t max_entries = PAGE_SIZE / data_len;

    // Si el índice supera el límite, lo reseteamos
    if (*index >= max_entries) {
        *index = 0;
    }

    // Dirección en memoria para esta medida
    uint16_t addr = base_addr + (*index * data_len);

    // Preparar el buffer: 2 bytes de dirección + data_len bytes de dato
    write_buffer[0] = (addr >> 8) & 0xFF;  // Dirección MSB
    write_buffer[1] = addr & 0xFF;         // Dirección LSB

    for (uint8_t i = 0; i < data_len; i++) {
        write_buffer[2 + i] = data[i];     // Copiamos el dato al buffer
    }

    writememory(write_buffer, 2 + data_len);  // Dirección + dato
    osDelay(5);
    
    (*index)++;  // Aumentamos el índice
    
}

void guardar_temperatura(uint16_t medida) {
    uint8_t data[2];
    data[0] = (medida >> 8) & 0xFF;
    data[1] = medida & 0xFF;

    guardar_medida(TEMP_PAGE_ADDR, data, 2, &temp_index);
}

void guardar_humedad(uint16_t medida) {
    uint8_t data[2];
    data[0] = (medida >> 8) & 0xFF;
    data[1] = medida & 0xFF;

    guardar_medida(HUM_PAGE_ADDR, data, 2, &hum_index);
}

void guardar_luminosidad(uint32_t medida) {
    uint8_t data[3];
    data[0] = (medida >> 16) & 0xFF;
    data[1] = (medida >> 8) & 0xFF;
    data[2] = medida & 0xFF;

    guardar_medida(LUMI_PAGE_ADDR, data, 3, &light_index);
}

void guardar_calidad_aire(uint8_t medida) {
    uint8_t data = medida;
//    data[0] = (medida >> 8) & 0xFF;
//    data[1] = medida & 0xFF;

    guardar_medida(AIR_PAGE_ADDR, &medida, 1, &air_index);
}

void guardar_nivel_agua(uint16_t medida) {
    uint8_t data[2];
    data[0] = (medida >> 8) & 0xFF;
    data[1] = medida & 0xFF;

    guardar_medida(WATER_PAGE_ADDR, data, 2, &water_index);
}

void guardar_consumo(uint16_t medida) {
    uint8_t data[2];
    data[0] = (medida >> 8) & 0xFF;
    data[1] = medida & 0xFF;

    guardar_medida(CONS_PAGE_ADDR, data, 2, &cons_index);
}

void guardar_hora(uint8_t horas, uint8_t minutos, uint8_t segundos) {
    uint8_t data[3] = {horas, minutos, segundos};
    
    guardar_medida(HORA_PAGE_ADDR, data, 3, &hora_index);
}

void leer_hora(uint8_t* horas, uint8_t* minutos, uint8_t* segundos) {
    uint8_t buffer[3];
    
    leer_medida(HORA_PAGE_ADDR, buffer, 3, &hora_read_index);
    
    *horas = buffer[0];
    *minutos = buffer[1];
    *segundos = buffer[2];
}

void leer_medida(uint16_t base_addr, uint8_t* destino, uint8_t data_len, uint8_t* read_index){
    
    uint8_t max_entries = PAGE_SIZE / data_len;
    
    if (*read_index >= max_entries) {
        *read_index = 0;
    }
    
     uint16_t addr = base_addr + (*read_index * data_len);
    
    uint8_t addr_buf[2];
    addr_buf[0] = (addr >> 8) & 0xFF;
    addr_buf[1] = addr & 0xFF;

    readmemory(addr_buf, destino, data_len);
    
    (*read_index)++;
}

void leer_todas_las_medidas(uint16_t* temperatura, uint16_t* humedad, uint8_t* calidad_aire,
                          uint32_t* luminosidad, uint16_t* consumo, uint16_t* nivel_agua,
                          uint8_t* horas, uint8_t* minutos, uint8_t* segundos) {
    uint8_t buffer[3];
  
    // Leer temperatura (2 bytes)
    leer_medida(TEMP_PAGE_ADDR, buffer, 2, &temp_read_index);
    *temperatura = (buffer[0] << 8) | buffer[1];
  
    // Leer humedad (2 bytes)
    leer_medida(HUM_PAGE_ADDR, buffer, 2, &hum_read_index);
    *humedad = (buffer[0] << 8) | buffer[1];
  
    // Leer calidad aire (1 byte)
    leer_medida(AIR_PAGE_ADDR, buffer, 1, &air_read_index);
    *calidad_aire = buffer[0];
  
    // Leer luminosidad (3 bytes)
    leer_medida(LUMI_PAGE_ADDR, buffer, 3, &light_read_index);
    *luminosidad = ((uint32_t)buffer[0] << 16) | ((uint32_t)buffer[1] << 8) | buffer[2];
  
    // Leer consumo (2 bytes)
    leer_medida(CONS_PAGE_ADDR, buffer, 2, &cons_read_index);
    *consumo = (buffer[0] << 8) | buffer[1];
  
    // Leer nivel agua (2 bytes)
    leer_medida(WATER_PAGE_ADDR, buffer, 2, &water_read_index);
    *nivel_agua = (buffer[0] << 8) | buffer[1];
    
    // Leer hora (3 bytes: horas, minutos, segundos)
    leer_medida(HORA_PAGE_ADDR, buffer, 3, &hora_read_index);
    *horas = buffer[0];
    *minutos = buffer[1];
    *segundos = buffer[2];
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

int8_t verificar_escritura(uint16_t addr, uint8_t* expected_data, uint8_t data_len) {
    uint8_t addr_buf[2] = {(addr >> 8) & 0xFF, addr & 0xFF};
    uint8_t read_data[data_len];
    
    // Leer los datos de la EEPROM
    if (readmemory(addr_buf, read_data, data_len) != 0) {
        printf("Error al leer de la EEPROM para verificación\n");
        return -1;
    }
    
    // Comparar byte a byte
    for (uint8_t i = 0; i < data_len; i++) {
        if (read_data[i] != expected_data[i]) {
            printf("Error de verificación en addr 0x%04X, byte %d\n", addr, i);
            printf("Escrito: 0x%02X, Leido: 0x%02X\n", expected_data[i], read_data[i]);
            return -1;
        }
    }
    
    return 0; // Verificación exitosa
}

uint8_t prueba_escritura_verificada(uint16_t base_addr, uint8_t data_len, uint8_t num_pruebas) {
    uint8_t fallos = 0;
    uint8_t index = 0;
    
    printf("\nIniciando prueba de escritura verificada...\n");
    printf("Pagina: 0x%04X, Tamano dato: %d bytes\n", base_addr, data_len);
    
    for (uint8_t i = 0; i < num_pruebas; i++) {
        // Generar datos aleatorios
        uint8_t test_data[data_len];
        for (uint8_t j = 0; j < data_len; j++) {
            test_data[j] = rand() % 256;
        }
        
        // Escribir datos
        guardar_medida(base_addr, test_data, data_len, &index);
        osDelay(10); // Espera adicional para asegurar escritura
        
        // Calcular dirección donde se escribió
        uint16_t addr = base_addr + ((index == 0 ? (PAGE_SIZE/data_len - 1) : (index - 1)) * data_len);
        
        // Verificar escritura
        if (verificar_escritura(addr, test_data, data_len) != 0) {
            fallos++;
        }
        
        osDelay(5); // Pequeña pausa entre pruebas
    }
    
    printf("Prueba completada. Fallos: %d/%d\n", fallos, num_pruebas);
    return fallos;
}

void prueba_completa_EEPROM () {
    printf("\n=== INICIO PRUEBA COMPLETA EEPROM ===\n");
    
    // Probamos cada tipo de dato con su configuración específica
    uint8_t fallos = 0;
    
    // 1. Prueba temperatura (2 bytes)
    fallos += prueba_escritura_verificada(TEMP_PAGE_ADDR, 2, 5);
    
    // 2. Prueba humedad (2 bytes)
    fallos += prueba_escritura_verificada(HUM_PAGE_ADDR, 2, 5);
    
    // 3. Prueba calidad aire (1 byte)
    fallos += prueba_escritura_verificada(AIR_PAGE_ADDR, 1, 5);
    
    // 4. Prueba luminosidad (3 bytes)
    fallos += prueba_escritura_verificada(LUMI_PAGE_ADDR, 3, 5);
    
    // 5. Prueba nivel agua (2 bytes)
    fallos += prueba_escritura_verificada(WATER_PAGE_ADDR, 2, 5);
    
    // 6. Prueba consumo (2 bytes)
    fallos += prueba_escritura_verificada(CONS_PAGE_ADDR, 2, 5);
    
    printf("\n=== RESUMEN PRUEBAS ===\n");
    printf("Total pruebas fallidas: %d/30\n", fallos);
    
    if (fallos == 0) {
        printf("EEPROM funcionando correctamente!\n");
    } else {
        printf("ATENCION: Se detectaron problemas en la EEPROM\n");
    }
}

void agregar_buffCirc (const char* texto){
  snprintf(web_buffer[buffer_index], STRING_SIZE, "%s", texto);
  buffer_index = (buffer_index + 1) % BUFFER_SIZE;
}

void read_and_save_WEB (void){
  
  uint16_t temp_raw = 0, hum_raw = 0, cons = 0, nvl_wtr_raw = 0;
  uint8_t air_q = 0;
  uint32_t lum_raw = 0;
  uint8_t hor = 0, min = 0, seg = 0;
  
  leer_todas_las_medidas(&temp_raw, &hum_raw, &air_q, &lum_raw, &cons, &nvl_wtr_raw, &hor, &min, &seg);
  
  float temp    = temp_raw / 100.f;
  float hum     = hum_raw / 100.0f;
  float nvl_wtr = nvl_wtr_raw / 100.f;
  float lum     = lum_raw / 100.0f;
  
  char linea[STRING_SIZE];
  snprintf(linea, STRING_SIZE,
          "H: %02d:%02d:%02d | T: %.1fºC | H:%.1f %% | WL:%.1f %% | L:%.1f lx | AQ: %d PM",
          hor, min, seg, temp, hum, nvl_wtr, lum, air_q);
  
  printf("%s", linea);
  
  agregar_buffCirc(linea);
}

// Simula la llegada de nuevas medidas random y las guarda en la EEPROM
void guardar_todas_las_medidas_random(void) {
    // Generar valores aleatorios
    float temp = (rand() % 400) / 10.0f + 10.0f;     // 10.0°C a 50.0°C
    float hum = (rand() % 800) / 10.0f + 20.0f;      // 20.0% a 100.0%
    float agua = (rand() % 500) / 10.0f;             // 0.0 a 50.0
    float lumi = (rand() % 10000) / 10.0f;           // 0.0 a 1000.0
    uint8_t aire = rand() % 100;                    // 0 a 99

    // Hora ficticia
    uint8_t h = rand() % 24;
    uint8_t m = rand() % 60;
    uint8_t s = rand() % 60;

    // Convertir y guardar
    guardar_temperatura((uint16_t)(temp * 10));
    guardar_humedad((uint16_t)(hum * 10));
    guardar_nivel_agua((uint16_t)(agua * 10));
    guardar_luminosidad((uint32_t)(lumi * 10));
    guardar_calidad_aire(aire);
    guardar_hora(h, m, s);

    printf("[GUARDADO] T: %.1f, H: %.1f, Agua: %.1f, Luz: %.1f, Aire: %d, Hora: %02d:%02d:%02d\n",
           temp, hum, agua, lumi, aire, h, m, s);
}

void leer_una_medida_y_mostrar(void) {
  uint16_t temp, hum, agua, consumo;
  uint8_t aire, h, m, s;
  uint32_t luz;

  leer_todas_las_medidas(&temp, &hum, &aire, &luz, &consumo, &agua, &h, &m, &s);

  printf("[LEIDO] Temp: %.1f, Hum: %.1f, Agua: %.1f, Luz: %.1f, Aire: %d, Hora: %02d:%02d:%02d\n",
          temp / 10.0f, hum / 10.0f, agua / 10.0f, luz / 10.0f, aire, h, m, s);
  
  char linea[STRING_SIZE];
  snprintf(linea, STRING_SIZE,
          "H: %02d:%02d:%02d | T: %.1fºC | H:%.1f %% | WL:%.1f %% | L:%.1f lx | AQ: %d PM",
          h, m, s, temp/10.0f, hum/10.0f, agua/10.0f, luz/10.0f, aire);
  
  agregar_buffCirc(linea);
  
}

//void prueba_random_eeprom (void) {
//    for (int i = 0; i < 10; i++) {
//        guardar_todas_las_medidas_random();
//        osDelay(500);
//    }

//    printf("\nLeyendo datos secuenciales:\n");

//    for (int i = 0; i < 10; i++) {
//        leer_una_medida_y_mostrar();
//        osDelay(500);
//    }
//}
