#ifndef __BSPSYSTICK_H
#define __BSPSYSTICK_H

#include <stm32f10x.h>

void BSP_SysTick_Handler(void);
void SysTick_Init(void);
uint32_t GetSysTickMs(void);


#endif
