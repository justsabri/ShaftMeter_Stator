#ifndef __BSPSYSTICK_H
#define __BSPSYSTICK_H

#include "bsp_systick.h"
#include <stdio.h>
#include <stm32f10x.h>
#include "data_process.h"
#include "communication_protocol.h"

volatile uint32_t systick_ms = 0;

void SysTick_Init(void)
{
    // 系统时钟为72MHz时，72MHz / 72000 = 1KHz，即1ms
    SysTick_Config(SystemCoreClock / 1000);
}


void BSP_SysTick_Handler(void)
{
    systick_ms++;
    data_tick();
    communication_tick();
}

uint32_t GetSysTickMs(void)
{
    return systick_ms;
}


#endif
