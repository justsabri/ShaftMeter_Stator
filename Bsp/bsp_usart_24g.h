#ifndef __BSP_MODBUS_24G_H
#define __BSP_MODBUS_24G_H

#include "stm32f10x.h"

#define USART_24G_GPIO_RX_TX_CLK         RCC_APB2Periph_GPIOA
#define USART_24G_USART_CLK              RCC_APB2Periph_USART1
#define USART_24G_TX_PIN                 GPIO_Pin_9
#define USART_24G_RX_PIN                 GPIO_Pin_10
#define USART_24G_RX_TX_GPIO_PORT        GPIOA

#define USART_24G_BAUDRATE               115200
#define USART_24G                        USART1

/*÷–∂œœ‡πÿ*/
#define USART_24G_INT_IRQ                USART1_IRQn
#define USART_24G_IRQHandler             USART1_IRQHandler

#define RCC_24GGPIOClockCmd              RCC_APB2PeriphClockCmd
#define RCC_24GUSARTClockCmd             RCC_APB2PeriphClockCmd

void Usart_24G_init(void);
uint8_t * USART_24G_TryGetData(uint16_t *len);
void USART_24G_SendData(uint8_t *frame, uint16_t len);

#endif
