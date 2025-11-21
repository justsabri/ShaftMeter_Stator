#include <stdio.h>
#include "bsp_usart_24g.h"
#include "bsp_systick.h"

void NVIC_Usart_24G_Configuration(void) {
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_0);
    NVIC_InitTypeDef NVIC_InitStructure;
    NVIC_InitStructure.NVIC_IRQChannel = USART_24G_INT_IRQ;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_Init(&NVIC_InitStructure);
}

void Usart_24G_init(void) {
    // 时钟使能
    RCC_24GGPIOClockCmd(USART_24G_GPIO_RX_TX_CLK, ENABLE);
    RCC_24GUSARTClockCmd(USART_24G_USART_CLK, ENABLE);

    // GPIO口配置
    GPIO_InitTypeDef GPIO_InitStructure;
    // rx
    GPIO_InitStructure.GPIO_Pin = USART_24G_RX_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(USART_24G_RX_TX_GPIO_PORT, &GPIO_InitStructure);

    // tx
    GPIO_InitStructure.GPIO_Pin = USART_24G_TX_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(USART_24G_RX_TX_GPIO_PORT, &GPIO_InitStructure);

    // USART 配置
    USART_InitTypeDef USART_InitStructure;
    USART_InitStructure.USART_BaudRate = USART_24G_BAUDRATE;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Tx|USART_Mode_Rx;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_Init(USART_24G, &USART_InitStructure);
    // 使能USART
    USART_Cmd(USART_24G, ENABLE);

    // USART 中断配置
    USART_ITConfig(USART_24G, USART_IT_RXNE, ENABLE);

    // NVIC配置
    NVIC_Usart_24G_Configuration();
}

#define BUFFER_SIZE 256
#define RX_TIMEOUT 1 // 单位ms，超时阈值
uint8_t rx_buffer_24g[BUFFER_SIZE];
uint8_t buffer_copy_24g[BUFFER_SIZE];
volatile uint16_t rx_index_24g = 0;
volatile uint8_t rx_complete_24g = 0;
volatile uint32_t last_24grx_time = 0;

void USART_24G_IRQHandler(void) {
    if(USART_GetITStatus(USART_24G, USART_IT_RXNE) != RESET) {
        // printf("22\n");
        uint16_t data = USART_ReceiveData(USART_24G);
        if (rx_index_24g < BUFFER_SIZE) {
//            printf("rx %d, %x\n", rx_index_24g, data);
            rx_buffer_24g[rx_index_24g++] = data;
        }

        last_24grx_time = GetSysTickMs();  // 每次接收更新最后时间
        rx_complete_24g = 0;
//        if (data == '\n') {
//            rx_index_24g = 0;
//            printf("usart all data is %s \n", rx_buffer_24g);
//        }
        // printf("usart data is %d \n", data);
        // printf("2222\n");
        USART_ClearITPendingBit(USART_24G, USART_IT_RXNE);
    }

}

uint8_t * USART_24G_TryGetData(uint16_t *len) {
    if (rx_index_24g > 0 && !rx_complete_24g) {
//        printf("be %d, %d\n", GetSysTickMs(), last_24grx_time);
        if ((GetSysTickMs() - last_24grx_time) > RX_TIMEOUT) {
//            printf("%d, %d\n", GetSysTickMs(), last_24grx_time);
            USART_ITConfig(USART_24G, USART_IT_RXNE, DISABLE); // 关闭24g中断
            uint16_t l = rx_index_24g;
            for (uint16_t i = 0; i < l; i++) {
//                printf("d %x\n", rx_buffer_24g[i]);
                buffer_copy_24g[i] = rx_buffer_24g[i];
            }
            rx_complete_24g = 1;
            rx_index_24g = 0;
            USART_ITConfig(USART_24G, USART_IT_RXNE, ENABLE); // 打开24g中断

            *len = l;
            return buffer_copy_24g;
        }
    }
    return NULL;
}

void USART_24G_SendByte(uint8_t byte) {
    USART_SendData(USART_24G, byte);
//    printf("s %x\n", byte);
    while (USART_GetFlagStatus(USART_24G, USART_FLAG_TXE) == RESET);  // 等待发送缓冲区空
}

void USART_24G_SendData(uint8_t *frame, uint16_t len) {

    for (uint16_t i = 0; i < len; i++)
    {
        USART_24G_SendByte(frame[i]);
    }

    while (USART_GetFlagStatus(USART_24G, USART_FLAG_TC) == RESET);  // 等待发送完成

}
