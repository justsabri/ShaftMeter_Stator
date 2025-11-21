#ifndef __RPM_H
#define __RPM_H

#include "stm32f10x.h"

//#define USE_EXTERNAL_CLK 1

#define RPM_MASTER_TIM                      TIM2
#define RPM_MASTER_TIM_PORT                 GPIOA
#define RPM_MASTER_TIM_PIN                  GPIO_Pin_0
#define RPM_MASTER_TIM_RCC_GPIO_CLOCK       RCC_APB2Periph_GPIOA
#define RPM_MASTER_TIM_RCC_GPIO_CLOCK_CMD   RCC_APB2PeriphClockCmd
#define RPM_MASTER_TIM_RCC_CLOCK            RCC_APB1Periph_TIM2
#define RPM_TIM_RCC_CLOCK_CMD        RCC_APB1PeriphClockCmd
#define RPM_TIM_IRQn                 TIM2_IRQn
#define RPM_TIM_IRQHandler           TIM2_IRQHandler
#define GENERAL_RPM_TIM_Prescaler    720        // 预分频器：720-1 => 72MHz/720 = 100kHz
#define GENERAL_RPM_TIM_CLK          (72 * 1000 * 1000 / GENERAL_RPM_TIM_Prescaler)
#define GENERAL_RPM_TIM_Period       50000      // 计数周期：50000个计数 (500ms)
#define RPM_MAX_COUNT                (6000 * GENERAL_RPM_TIM_CLK / (1000 * GENERAL_RPM_TIM_Period))  // 超过6000ms认为转速为0

#define RPM_SLAVE_TIM                      TIM3
#define RPM_SLAVE_TIM_PORT                 GPIOB
#define RPM_SLAVE_TIM_PIN                  GPIO_Pin_6
#define RPM_SLAVE_TIM_RCC_GPIO_CLOCK       RCC_APB2Periph_GPIOB
#define RPM_SLAVE_TIM_RCC_GPIO_CLOCK_CMD   RCC_APB2PeriphClockCmd
#define RPM_SLAVE_TIM_RCC_CLOCK            RCC_APB1Periph_TIM3

#define RPM_HALL_PORT                 GPIOC
#define RPM_HALL_PIN                  GPIO_Pin_1
#define RPM_HALL_RCC_GPIO_CLOCK       (RCC_APB2Periph_GPIOC | RCC_APB2Periph_AFIO)
#define RPM_HALL_RCC_GPIO_CLOCK_CMD   RCC_APB2PeriphClockCmd
#define RPM_HALL_GPIO_PORTSOURCE      GPIO_PortSourceGPIOC
#define RPM_HALL_GPIO_PINSOURCE       GPIO_PinSource1
#define RPM_HALL_EXIT_LINE            EXTI_Line1
#define RPM_HALL_EXIT_IRQ             EXTI1_IRQn
#define RPM_HALL_EXIT_IRQHandler      EXTI1_IRQHandler

void Rpm_Tim_Init(void);
float getRpm(void);

#endif

