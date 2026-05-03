#ifndef __LOW
#define __LOW

#include "stdio.h"
#include "stm32f4xx_hal.h"

#define PHY_PWR_DOWN       (1<<11)
#define PHY_ADDRESS        0x00 /* default ADDR for PHY: LAN8742 */
#define LAN8742A_PHY_ADDRESS            0x00U

void Low  (void *arg);

void SleepMode_Measure(void);
void ETH_PhyEnterPowerDownMode(void);
void ETH_PhyExitFromPowerDownMode(void);

extern void SystemClock_Config(void);

#endif 