#include <stdio.h>
#include "bsp_usart_485.h"
#include "bsp_systick.h"

void NVIC_RS485_Usart_Configuration(void) {
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_0);
    NVIC_InitTypeDef NVIC_InitStructure;
    NVIC_InitStructure.NVIC_IRQChannel = RS485_INT_IRQ;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_Init(&NVIC_InitStructure);
}

void RS485_SetSendMode(void) {
    GPIO_SetBits(USART_485_RE_GPIO_PORT, USART_485_RE_PIN);  // DE = 1
}

void RS485_SetReceiveMode(void) {
    GPIO_ResetBits(USART_485_RE_GPIO_PORT, USART_485_RE_PIN);  // DE = 0
}

void Usart_485_init(void) {
    // 时钟使能
    RCC_485GPIOClockCmd(USART_485_GPIO_RX_TX_CLK|USART_485_GPIO_RE_CLK, ENABLE);
    RCC_485USARTClockCmd(USART_485_USART_CLK, ENABLE);

    // GPIO口配置
    GPIO_InitTypeDef GPIO_InitStructure;
    // rx
    GPIO_InitStructure.GPIO_Pin = USART_485_RX_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(USART_485_RX_TX_GPIO_PORT, &GPIO_InitStructure);

    // tx
    GPIO_InitStructure.GPIO_Pin = USART_485_TX_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(USART_485_RX_TX_GPIO_PORT, &GPIO_InitStructure);

    // re
    GPIO_InitStructure.GPIO_Pin = USART_485_RE_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(USART_485_RE_GPIO_PORT, &GPIO_InitStructure);

    // USART 配置
    USART_InitTypeDef USART_InitStructure;
    USART_InitStructure.USART_BaudRate = USART_485_BAUDRATE;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Tx|USART_Mode_Rx;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_Init(USART_485, &USART_InitStructure);
    // 使能USART
    USART_Cmd(USART_485, ENABLE);

    // USART 中断配置
    USART_ITConfig(USART_485, USART_IT_RXNE, ENABLE);

    // NVIC配置
    NVIC_RS485_Usart_Configuration();

    // 控制485芯片进入接收模式
    GPIO_ResetBits(USART_485_RE_GPIO_PORT, USART_485_RE_PIN);
}

#define BUFFER_SIZE 256
#define RX_TIMEOUT 4 // 单位ms，超时阈值
uint8_t rs485_rx_buffer0[BUFFER_SIZE];
uint8_t rs485_rx_buffer1[BUFFER_SIZE];
uint8_t *active_buf = rs485_rx_buffer0;
uint8_t *process_buf = rs485_rx_buffer1;
volatile uint16_t rs485_rx_index = 0;
volatile uint8_t rs485_rx_complete = 0;
volatile uint32_t last_485rx_time = 0;

void RS485_IRQHandler(void) {
    if(USART_GetITStatus(USART_485, USART_IT_RXNE) != RESET) {
        uint16_t data = USART_ReceiveData(USART_485);
        if (rs485_rx_index < BUFFER_SIZE) {
//            printf("rx %d, %x\n", rs485_rx_index, data);
            active_buf[rs485_rx_index++] = data;
        } else {
            printf("i++");
        }

        last_485rx_time = GetSysTickMs();  // 每次接收更新最后时间
        rs485_rx_complete = 0;

        USART_ClearITPendingBit(USART_485, USART_IT_RXNE);
    }

}

uint8_t * RS485_TryGetData(uint16_t *len) {
    //printf("rx_i %d, com %d\n", rs485_rx_index, rs485_rx_complete);
    if (rs485_rx_index > 0 && !rs485_rx_complete) {
//        printf("t %d %d\n", GetSysTickMs(), GetSysTickMs() - last_485rx_time);
        if ((GetSysTickMs() - last_485rx_time) > RX_TIMEOUT) {
            
            USART_ITConfig(USART_485, USART_IT_RXNE, DISABLE); // 关闭485中断

            // 交换缓冲区
            uint8_t *tmp = process_buf;
            process_buf = active_buf;
            active_buf = tmp;

            *len = rs485_rx_index;
            rs485_rx_index = 0;
            rs485_rx_complete = 1;
            USART_ITConfig(USART_485, USART_IT_RXNE, ENABLE); // 打开485中断

//            printf("----\n");
            return process_buf;
        }
    }
    // printf("n \n");
    return NULL;
}

void RS485_SendByte(uint8_t byte) {
    USART_SendData(USART_485, byte);
//    printf("s %x\n", byte);
    while (USART_GetFlagStatus(USART_485, USART_FLAG_TXE) == RESET);  // 等待发送缓冲区空
}

void RS485_SendData(uint8_t *frame, uint16_t len) {

    RS485_SetSendMode();  // 切换到发送模式

    for (uint16_t i = 0; i < len; i++)
    {
        RS485_SendByte(frame[i]);
    }

    while (USART_GetFlagStatus(USART_485, USART_FLAG_TC) == RESET);  // 等待发送完成

    RS485_SetReceiveMode();  // 切换回接收模式
}

