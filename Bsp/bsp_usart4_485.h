#ifndef __BSP_MODBUS_485_4_H
#define __BSP_MODBUS_485_4_H

#include "stm32f10x.h"

#define USART4_485_GPIO_RX_TX_CLK            RCC_APB2Periph_GPIOC
#define USART4_485_GPIO_RE_CLK               RCC_APB2Periph_GPIOC
#define USART4_485_USART_CLK                 RCC_APB1Periph_UART4
#define USART4_485_RX_PIN                    GPIO_Pin_11
#define USART4_485_TX_PIN                    GPIO_Pin_10
#define USART4_485_RE_PIN                    GPIO_Pin_12
#define USART4_485_RX_TX_GPIO_PORT           GPIOC
#define USART4_485_RE_GPIO_PORT              GPIOC

#define USART4_485_BAUDRATE                  9600
#define USART4_485                           UART4

/*÷–∂œœ‡πÿ*/
#define RS485_4_INT_IRQ                       UART4_IRQn
#define RS485_4_IRQHandler                    UART4_IRQHandler


#define RCC_4854GPIOClockCmd                 RCC_APB2PeriphClockCmd
#define RCC_485USART4ClockCmd                RCC_APB1PeriphClockCmd

void Usart4_485_init(void);
uint8_t * RS485_4_TryGetData(uint16_t *len);
void RS485_4_SendData(uint8_t *frame, uint16_t count);

#endif
