#include <stdio.h>
#include "bsp_usart4_485.h"
#include "bsp_systick.h"

void NVIC_RS485_Usart4_Configuration(void) {
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_0);
    NVIC_InitTypeDef NVIC_InitStructure;
    NVIC_InitStructure.NVIC_IRQChannel = RS485_4_INT_IRQ;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_Init(&NVIC_InitStructure);
}

void RS485_4_SetSendMode(void) {
    GPIO_SetBits(USART4_485_RE_GPIO_PORT, USART4_485_RE_PIN);  // DE = 1
}

void RS485_4_SetReceiveMode(void) {
    GPIO_ResetBits(USART4_485_RE_GPIO_PORT, USART4_485_RE_PIN);  // DE = 0
}

void Usart4_485_init(void) {
    // 时钟使能
    RCC_4854GPIOClockCmd(USART4_485_GPIO_RX_TX_CLK|USART4_485_GPIO_RE_CLK, ENABLE);
    RCC_485USART4ClockCmd(USART4_485_USART_CLK, ENABLE);

    // GPIO口配置
    GPIO_InitTypeDef GPIO_InitStructure;
    // rx
    GPIO_InitStructure.GPIO_Pin = USART4_485_RX_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(USART4_485_RX_TX_GPIO_PORT, &GPIO_InitStructure);

    // tx
    GPIO_InitStructure.GPIO_Pin = USART4_485_TX_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(USART4_485_RX_TX_GPIO_PORT, &GPIO_InitStructure);

    // re
    GPIO_InitStructure.GPIO_Pin = USART4_485_RE_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(USART4_485_RE_GPIO_PORT, &GPIO_InitStructure);

    // USART 配置
    USART_InitTypeDef USART_InitStructure;
    USART_InitStructure.USART_BaudRate = USART4_485_BAUDRATE;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Tx|USART_Mode_Rx;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_Init(USART4_485, &USART_InitStructure);
    // 使能USART
    USART_Cmd(USART4_485, ENABLE);

    // USART 中断配置
    USART_ITConfig(USART4_485, USART_IT_RXNE, ENABLE);

    // NVIC配置
    NVIC_RS485_Usart4_Configuration();

    // 控制485芯片进入接收模式
    GPIO_ResetBits(USART4_485_RE_GPIO_PORT, USART4_485_RE_PIN);
}

#define BUFFER_SIZE 256
#define RX_TIMEOUT 4 // 单位ms，超时阈值
static uint8_t rs485_rx_buffer0[BUFFER_SIZE];
static uint8_t rs485_rx_buffer1[BUFFER_SIZE];
static uint8_t *active_buf = rs485_rx_buffer0;
static uint8_t *process_buf = rs485_rx_buffer1;
static volatile uint16_t rs485_rx_index = 0;
static volatile uint8_t rs485_rx_complete = 0;
static volatile uint32_t last_485rx_time = 0;

void RS485_4_IRQHandler(void) {
    if(USART_GetITStatus(USART4_485, USART_IT_RXNE) != RESET) {
        uint16_t data = USART_ReceiveData(USART4_485);
        if (rs485_rx_index < BUFFER_SIZE) {
//            printf("rx %d, %x\n", rs485_rx_index, data);
            active_buf[rs485_rx_index++] = data;
        } else {
            printf("i++");
        }

        last_485rx_time = GetSysTickMs();  // 每次接收更新最后时间
        rs485_rx_complete = 0;

        USART_ClearITPendingBit(USART4_485, USART_IT_RXNE);
    }

}

uint8_t * RS485_4_TryGetData(uint16_t *len) {
    //printf("rx_i %d, com %d\n", rs485_rx_index, rs485_rx_complete);
    if (rs485_rx_index > 0 && !rs485_rx_complete) {
//        printf("t %d %d\n", GetSysTickMs(), GetSysTickMs() - last_485rx_time);
        if ((GetSysTickMs() - last_485rx_time) > RX_TIMEOUT) {
            
            USART_ITConfig(USART4_485, USART_IT_RXNE, DISABLE); // 关闭485中断

            // 交换缓冲区
            uint8_t *tmp = process_buf;
            process_buf = active_buf;
            active_buf = tmp;

            *len = rs485_rx_index;
            rs485_rx_index = 0;
            rs485_rx_complete = 1;
            USART_ITConfig(USART4_485, USART_IT_RXNE, ENABLE); // 打开485中断

//            printf("----\n");
            return process_buf;
        }
    }
    // printf("n \n");
    return NULL;
}

void RS485_4_SendByte(uint8_t byte) {
    USART_SendData(USART4_485, byte);
//    printf("s %x\n", byte);
    while (USART_GetFlagStatus(USART4_485, USART_FLAG_TXE) == RESET);  // 等待发送缓冲区空
}

void RS485_4_SendData(uint8_t *frame, uint16_t len) {

    RS485_4_SetSendMode();  // 切换到发送模式

    for (uint16_t i = 0; i < len; i++)
    {
        RS485_4_SendByte(frame[i]);
    }

    while (USART_GetFlagStatus(USART4_485, USART_FLAG_TC) == RESET);  // 等待发送完成

    RS485_4_SetReceiveMode();  // 切换回接收模式
}

