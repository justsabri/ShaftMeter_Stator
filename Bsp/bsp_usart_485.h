#ifndef __BSP_MODBUS_485_H
#define __BSP_MODBUS_485_H

#include "stm32f10x.h"

#define USART_485_GPIO_RX_TX_CLK            RCC_APB2Periph_GPIOA
#define USART_485_GPIO_RE_CLK               RCC_APB2Periph_GPIOC
#define USART_485_USART_CLK                 RCC_APB1Periph_USART2
#define USART_485_RX_PIN                    GPIO_Pin_3
#define USART_485_TX_PIN                    GPIO_Pin_2
#define USART_485_RE_PIN                    GPIO_Pin_1
#define USART_485_RX_TX_GPIO_PORT           GPIOA
#define USART_485_RE_GPIO_PORT              GPIOA

#define USART_485_BAUDRATE                  9600
#define USART_485                           USART2

/*÷–∂œœ‡πÿ*/
#define RS485_INT_IRQ                       USART2_IRQn
#define RS485_IRQHandler                    USART2_IRQHandler


#define RCC_485GPIOClockCmd                 RCC_APB2PeriphClockCmd
#define RCC_485USARTClockCmd                RCC_APB1PeriphClockCmd

void Usart_485_init(void);
uint8_t * RS485_TryGetData(uint16_t *len);
void RS485_SendData(uint8_t *frame, uint16_t count);

#endif
