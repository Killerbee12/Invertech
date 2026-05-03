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

uint8_t temp_read_index = 0;
uint8_t hum_read_index = 0;
uint8_t air_read_index = 0;
uint8_t light_read_index = 0;
uint8_t water_read_index = 0;
uint8_t cons_read_index = 0;

uint8_t write_buffer[PAGE_SIZE]; 
uint8_t read_buffer[PAGE_SIZE];      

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

void leer_todas_las_medidas(uint16_t* temperatura,uint16_t* humedad,uint8_t* calidad_aire,uint32_t* luminosidad,uint16_t* consumo,uint16_t* nivel_agua){
    uint8_t buffer[3];
  
    leer_medida(TEMP_PAGE_ADDR, buffer, 2, &temp_read_index);
    *temperatura = (buffer[0] << 8) | buffer[1];
  
    leer_medida(HUM_PAGE_ADDR, buffer, 2, &hum_read_index);
    *humedad = (buffer[0] << 8) | buffer[1];
  
    leer_medida(AIR_PAGE_ADDR, buffer, 1, &air_read_index);
    *calidad_aire = buffer[0];
  
    leer_medida(LUMI_PAGE_ADDR, buffer, 3, &light_read_index);
    *luminosidad = ((uint32_t)buffer[0] << 16) | ((uint32_t)buffer[1] << 8) | buffer[2];
  
    leer_medida(CONS_PAGE_ADDR, buffer, 2, &cons_read_index);
    *consumo = (buffer[0] << 8) | buffer[1];
  
    leer_medida(WATER_PAGE_ADDR, buffer, 2, &water_read_index);
    *nivel_agua = (buffer[0] << 8) | buffer[1];
}




