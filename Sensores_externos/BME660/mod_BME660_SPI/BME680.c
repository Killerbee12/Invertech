#include "BME680.h"

// DRIVER I2C 
#include "Driver_I2C.h"

// DRIVER SPI
#include "Driver_SPI.h"

//GPIO
GPIO_InitTypeDef GPIO_InitStruct;

// I2C DRIVER INSTANCE
extern ARM_DRIVER_I2C               Driver_I2C1;
static ARM_DRIVER_I2C *bme680drv = &Driver_I2C1;

static volatile uint32_t I2C_Event;

// HILOS, COLAS, TIMERS
osThreadId_t tid_bme680;
OBJ_bme680   obj_bme680;
osMessageQueueId_t mid_MsgQueue_bme680;
osTimerId_t tim_P_1s;

// Declaración de funciones
static void Tim_P_1s_Callback (void const *arg);
double compensate_humidity(uint16_t hum_adc, double temp_comp,
                            uint16_t par_h1, uint16_t par_h2, uint16_t par_h3,
                            uint16_t par_h4, uint16_t par_h5, uint16_t par_h6, uint16_t par_h7);
double compensate_temperature(uint32_t temp_adc,
                               uint16_t par_t1, uint16_t par_t2, uint16_t par_t3);

double measure_HUM (void);
void test_scan_bme680(void);
void write_I2C (uint8_t reg, uint8_t value);
uint16_t read_I2C (uint8_t reg);
uint8_t read8 (uint8_t reg);
void Conf_bme680 (void);



int Init_Thbme680 (void){
	
	// CREACIÓN DEL HILO BME680
	tid_bme680 = osThreadNew(ThBME680, NULL, NULL);
  if (tid_bme680 == NULL) {
    return(-1);
  }
	
	mid_MsgQueue_bme680 = osMessageQueueNew(MSGQUEUE_OBJECTS, sizeof(OBJ_bme680), NULL);
  if (mid_MsgQueue_bme680 == NULL) {
    ; // Message Queue object not created, handle failure
  }
	
	uint32_t exec1;
	tim_P_1s = osTimerNew((osTimerFunc_t)&Tim_P_1s_Callback, osTimerPeriodic, &exec1, NULL);
  if (tim_P_1s != NULL) {  // Periodic timer created
    }
	
	
	return NULL;
}

static void Tim_P_1s_Callback (void const *arg) {
  // add user code here
  osThreadFlagsSet(tid_bme680, MEDIDA);
  
}
void ThBME680 (void *argument){
	
	Init_I2C_MASTER();
	test_scan_bme680();
	Conf_bme680();
	osStatus_t status_tim = osTimerStart(tim_P_1s, 1000U);
	
	while(1){
		osThreadFlagsWait(MEDIDA, osFlagsWaitAny, osWaitForever);
		obj_bme680.humidity = measure_HUM();
		uint8_t meas_Status = read8(MEAS_STATUS);
	  
		
	}
}
/* SPI Driver */
extern ARM_DRIVER_SPI Driver_SPI1;
 
 
void mySPI_callback(uint32_t event)
{
    switch (event)
    {
    case ARM_SPI_EVENT_TRANSFER_COMPLETE:
        /* Success: Wakeup Thread */
        osThreadFlagsSet(tid_bme680, S_TRANSFER_DONE);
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

void I2C_SignalEvent (uint32_t event) {
 
  /* Save received events */
  I2C_Event = event;
 
  if (event & ARM_I2C_EVENT_TRANSFER_DONE) {
    /* Transfer or receive is finished */
    osThreadFlagsSet(tid_bme680, S_TRANSFER_DONE);
  }
	
	if (event & ARM_I2C_EVENT_TRANSFER_INCOMPLETE) {
    /* Less data was transferred than requested */
  }
 
  if (event & ARM_I2C_EVENT_ADDRESS_NACK) {
    /* Slave address was not acknowledged */
  }
 
  if (event & ARM_I2C_EVENT_ARBITRATION_LOST) {
    /* Master lost bus arbitration */
  }
 
  if (event & ARM_I2C_EVENT_BUS_ERROR) {
    /* Invalid start/stop position detected */
  }
 
  if (event & ARM_I2C_EVENT_BUS_CLEAR) {
    /* Bus clear operation completed */
  }
 
  if (event & ARM_I2C_EVENT_GENERAL_CALL) {
    /* Slave was addressed with a general call address */
  }
 
  if (event & ARM_I2C_EVENT_SLAVE_RECEIVE) {
    /* Slave addressed as receiver but SlaveReceive operation is not started */
  }
 
  if (event & ARM_I2C_EVENT_SLAVE_TRANSMIT) {
    /* Slave addressed as transmitter but SlaveTransmit operation is not started */
  }
}
  // INICIALIZACION I2C MASTER -> tid_bme680
void Init_I2C_MASTER(void){
	
		__HAL_RCC_GPIOG_CLK_ENABLE();
	
	GPIO_InitStruct.Pin = GPIO_PIN_2;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);
	
	HAL_GPIO_WritePin(GPIOG, GPIO_PIN_2, GPIO_PIN_SET);
	
	
	
  bme680drv->Initialize(I2C_SignalEvent);
  bme680drv->PowerControl(ARM_POWER_FULL);
  bme680drv->Control(ARM_I2C_BUS_SPEED, ARM_I2C_BUS_SPEED_FAST);
  bme680drv->Control(ARM_I2C_BUS_CLEAR, NULL);
	ARM_I2C_STATUS statusI2C = bme680drv->GetStatus();
	
	osDelay(5000);

}
void Init_SPI_MASTER(void){
	
	ARM_DRIVER_SPI* SPIdrv = &Driver_SPI1;
	
	SPIdrv->Initialize(mySPI_callback);
	/* Power up the SPI peripheral */
	SPIdrv->PowerControl(ARM_POWER_FULL);
	/* Configure the SPI to Master, 8-bit mode @10000 kBits/sec */
	SPIdrv->Control(ARM_SPI_MODE_MASTER | ARM_SPI_CPOL1_CPHA1 | ARM_SPI_MSB_LSB | ARM_SPI_SS_MASTER_SW | ARM_SPI_DATA_BITS(8), 10000000);

	/* SS line = INACTIVE = HIGH */
	SPIdrv->Control(ARM_SPI_CONTROL_SS, ARM_SPI_SS_INACTIVE);
	
}
void write_I2C (uint8_t reg, uint8_t value){
	
	uint8_t cmd[2];
	cmd[0] = reg;
	cmd[1] = value;
	
	bme680drv->MasterTransmit(ADDR, cmd, 2, false);
	osThreadFlagsWait(S_TRANSFER_DONE, osFlagsWaitAny, osWaitForever);
	
	printf("Read reg 0x%02X - valor de escritura: 0x%02X\n", reg, value); // agrega esta línea para debug
	
}

uint16_t read_I2C (uint8_t reg){
	uint8_t measure[2];
	
	bme680drv->MasterTransmit(ADDR, &reg, 1, true);
	osThreadFlagsWait(S_TRANSFER_DONE, osFlagsWaitAny, osWaitForever);
	bme680drv->MasterReceive(ADDR, measure, 2, false);
	osThreadFlagsWait(S_TRANSFER_DONE, osFlagsWaitAny, osWaitForever);
	
	printf("Read reg 0x%02X, Measure 0x%02X - 0x%02X\n", reg, measure[0], measure[1]); // agrega esta línea para debug
	
	return (measure[0] << 8) | measure[1];
}

uint8_t read8 (uint8_t reg){
	uint8_t buff;
	
	bme680drv->MasterTransmit(ADDR, &reg, 1, false);
	osThreadFlagsWait(S_TRANSFER_DONE, osFlagsWaitAny, osWaitForever);
	bme680drv->MasterReceive(ADDR, &buff, 1, false);
	osThreadFlagsWait(S_TRANSFER_DONE, osFlagsWaitAny, osWaitForever);
	
	printf("Read reg 0x%02X - valor leido: 0x%02X\n", reg, buff); // agrega esta línea para debug
	
	return buff;
}

void Conf_bme680 (void){
	
	//write_I2C(RESET_REG, 0xB6);
	//osDelay(10);                      // Tarda 2 ms el reset, poemos un osDelay de 5 ms
	
	uint8_t chip_id = read8(ID_REG);
	
	printf("Chip ID leido: 0x%02X\n", chip_id);
	
	if(chip_id != 0x61)
		printf("El sensor BME680 no esta conectado correctamente.\n");
	else
		printf("El sensor BME680 esta listo para medir.\n");
	
	// Para realizar la configuración se escriben en los registros pertinentes los valores 
	// con los cuales se configurará el sensor BME680
	write_I2C(CONFIG, 0x00);         // SPI desactivado
	write_I2C(CTRL_HUM,  OVERx1);    // HUM oversampling x4 011 = OVERX4
	write_I2C(CTRL_MEAS, 0x20);      // osrs_t 010 <7:5>
	write_I2C(STATUS, 0x00);
	
  write_I2C(CTRL_MEAS, (0x20 << 1) | 1);
	//write_I2C(RESET_REG, 0xB6);
	osDelay(5000);                      // Tarda 2 ms el reset, poemos un osDelay de 5 ms
}
double measure_HUM (void){
	uint16_t hum_adc;
	uint32_t temp_adc;
	
	uint16_t par_t[3];
	uint16_t par_h[7];
	
	par_t[0]  = (read8(PAR_T1_MSB) << 8) | read8(PAR_T1_LSB);
	par_t[1]  = (read8(PAR_T2_MSB) << 8) | read8(PAR_T2_LSB);
	par_t[2]  = read8(PAR_T3) >> 8;
	
	temp_adc = (read8(TEMP_MSB) << 12) | (read8(TEMP_xLSB) << 4) | (read8(TEMP_LSB) >> 4);
	double temp_comp = compensate_temperature(temp_adc, par_t[0], par_t[1], par_t[2]);
	
	par_h[0]  = (read8(PAR_H1_MSB) << 8) | read8(PAR_H1_LSB);
	par_h[1]  = (read8(PAR_H2_MSB) << 8) | read8(PAR_H2_LSB);
	par_h[2]  = read8(PAR_H3);
	par_h[3]  = read8(PAR_H4);
	par_h[4]  = read8(PAR_H5);
	par_h[5]  = read8(PAR_H6);
	par_h[6]  = read8(PAR_H7);
	hum_adc = read_I2C(HUM_MSB);
	
	double hum_comp = compensate_humidity(hum_adc, temp_comp, par_h[0], par_h[1], par_h[2], par_h[3], par_h[4], par_h[5], par_h[6]);
	
	return hum_comp;

}
double compensate_temperature(uint32_t temp_adc,
                               uint16_t par_t1, uint16_t par_t2, uint16_t par_t3)
{
    double var1, var2, temp_comp, t_fine;

    var1 = (((double)temp_adc / 16384.0) - ((double)par_t1 / 1024.0)) * ((double)par_t2);
    var2 = ((((double)temp_adc / 131072.0) - ((double)par_t1 / 8192.0)) *
            (((double)temp_adc / 131072.0) - ((double)par_t1 / 8192.0))) *
            ((double)par_t3 * 16.0);
    t_fine = var1 + var2;
    temp_comp = t_fine / 5120.0;

    return temp_comp;
}

double compensate_humidity(uint16_t hum_adc, double temp_comp,
                            uint16_t par_h1, uint16_t par_h2, uint16_t par_h3,
                            uint16_t par_h4, uint16_t par_h5, uint16_t par_h6, uint16_t par_h7)
{
    double var1, var2, var3, var4;
    double hum_comp;

    var1 = (double)hum_adc - (((double)par_h1 * 16.0) + (((double)par_h3 / 2.0) * temp_comp));
    var2 = var1 * (((double)par_h2 / 262144.0) * (1.0 + (((double)par_h4 / 16384.0) * temp_comp) +
                                                   (((double)par_h5 / 1048576.0) * temp_comp * temp_comp)));
    var3 = (double)par_h6 / 16384.0;
    var4 = (double)par_h7 / 2097152.0;

    hum_comp = var2 + (var3 + (var4 * temp_comp)) * var2 * var2;

    if (hum_comp > 100.0)
        hum_comp = 100.0;
    else if (hum_comp < 0.0)
        hum_comp = 0.0;

    return hum_comp;
}

void test_scan_bme680(void) {
    printf("Iniciando escaneo de direcciones I2C...\n");

    for (uint8_t addr = 0x70; addr <= 0x77; addr++) {
        uint8_t reg = 0xD0; // chip_id
        uint8_t val = 0;

        printf("Probando direccion: 0x%02X ... ", addr);

        if (bme680drv->MasterTransmit(addr, &reg, 1, true) == ARM_DRIVER_OK) {
            osThreadFlagsWait(S_TRANSFER_DONE, osFlagsWaitAny, osWaitForever);

            if (bme680drv->MasterReceive((addr) | 1, &val, 1, false) == ARM_DRIVER_OK) {
                osThreadFlagsWait(S_TRANSFER_DONE, osFlagsWaitAny, osWaitForever);

                printf("Chip ID leido: 0x%02X ", val);
                if (val == 0x61) {
                    printf("? Sensor BME680 encontrado en 0x%02X\n", addr);
                } else {
                    printf("Valor inesperado\n");
                }
            } else {
                printf("Fallo lectura\n");
            }
        } else {
            printf("No responde\n");
        }
    }
}






