#include <stdio.h>
#include "bsp_rpm.h"
#include "bsp_systick.h"

void Rpm_Hall_Exit_Config() {
    GPIO_InitTypeDef GPIO_InitStructure;
    RPM_HALL_RCC_GPIO_CLOCK_CMD(RPM_HALL_RCC_GPIO_CLOCK,ENABLE);
    
    GPIO_InitStructure.GPIO_Pin = RPM_HALL_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(RPM_HALL_PORT, &GPIO_InitStructure);
    
    // 连接 EXTI1 到 PC1
    GPIO_EXTILineConfig(RPM_HALL_GPIO_PORTSOURCE, RPM_HALL_GPIO_PINSOURCE);
    
    EXTI_InitTypeDef EXTI_InitStructure;
    EXTI_InitStructure.EXTI_Line = RPM_HALL_EXIT_LINE;
    EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising;  // 或下降沿
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);

    NVIC_InitTypeDef NVIC_InitStructure;
    NVIC_InitStructure.NVIC_IRQChannel = RPM_HALL_EXIT_IRQ;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

void Rpm_Tim_GPIO_Init() {
#ifdef USE_EXTERNAL_CLK

    GPIO_InitTypeDef GPIO_InitStructure;
    RPM_MASTER_TIM_RCC_GPIO_CLOCK_CMD(RPM_MASTER_TIM_RCC_GPIO_CLOCK,ENABLE);
    
    GPIO_InitStructure.GPIO_Pin = RPM_MASTER_TIM_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(RPM_MASTER_TIM_PORT, &GPIO_InitStructure);
#else

#endif
}

void Rpm_Tim_Mode_Init() {
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    TIM_ICInitTypeDef TIM_ICInitStruct;
    
    RPM_TIM_RCC_CLOCK_CMD(RPM_MASTER_TIM_RCC_CLOCK | RPM_SLAVE_TIM_RCC_CLOCK,ENABLE);
    
    TIM_DeInit(RPM_MASTER_TIM);
#ifdef USE_EXTERNAL_CLK
    TIM_TIxExternalClockConfig(RPM_MASTER_TIM,
        TIM_TIxExternalCLK1Source_TI1,   // 使用 TI1（PA0）作为时钟输入
        TIM_ICPolarity_Rising,           // 上升沿有效
        0);                              // 输入滤波（0表示无）
    TIM_TimeBaseStructure.TIM_Prescaler = (uint16_t)(GENERAL_RPM_TIM_Prescaler / 9 - 1);//例如prescaler=72;			//预分频系数为72-1，这样计数器时钟为72MHz/72 = 1MHz。注意：预分频系数取值范围为1-65535
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;	//设置时钟分割
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;	//设置计数器模式为向上计数模式
    TIM_TimeBaseStructure.TIM_Period = GENERAL_RPM_TIM_Period-1;		//设置计数溢出大小，每计period个数就产生一个更新事件
    TIM_TimeBaseInit(RPM_MASTER_TIM,&TIM_TimeBaseStructure);			//将配置应用到TIM4中
    TIM_ARRPreloadConfig(RPM_MASTER_TIM, DISABLE);					//禁止ARR预装载缓冲器
#else
    TIM_InternalClockConfig(RPM_MASTER_TIM);							//采用内部时钟给TIM提供时钟源
    TIM_TimeBaseStructure.TIM_Prescaler = (uint16_t)(GENERAL_RPM_TIM_Prescaler-1);//例如prescaler=72;			//预分频系数为72-1，这样计数器时钟为72MHz/72 = 1MHz。注意：预分频系数取值范围为1-65535
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;	//设置时钟分割
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;	//设置计数器模式为向上计数模式
    TIM_TimeBaseStructure.TIM_Period = GENERAL_RPM_TIM_Period-1;		//设置计数溢出大小，每计period个数就产生一个更新事件
    TIM_TimeBaseInit(RPM_MASTER_TIM,&TIM_TimeBaseStructure);			//将配置应用到TIM4中
    TIM_ARRPreloadConfig(RPM_MASTER_TIM, DISABLE);					//禁止ARR预装载缓冲器
#endif
    // 输出更新事件作为 TRGO
    TIM_SelectOutputTrigger(RPM_MASTER_TIM, TIM_TRGOSource_Update);
    
    TIM_ICInitStruct.TIM_Channel =  TIM_Channel_1;
    TIM_ICInitStruct.TIM_ICSelection = TIM_ICSelection_DirectTI;
    TIM_ICInitStruct.TIM_ICPrescaler = TIM_ICPSC_DIV1;
    TIM_ICInitStruct.TIM_ICFilter = 0x00;     
    TIM_ICInitStruct.TIM_ICPolarity = TIM_ICPolarity_Rising;
    TIM_ICInit(RPM_MASTER_TIM, & TIM_ICInitStruct);


    TIM_DeInit(RPM_SLAVE_TIM);
    TIM_TimeBaseStructure.TIM_Prescaler = 0;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseStructure.TIM_Period = 0xFFFF;
    TIM_TimeBaseInit(RPM_SLAVE_TIM, &TIM_TimeBaseStructure);
    // 作为从设备，外部时钟模式1，触发源为 ITR1（TIM2 的 TRGO）
    TIM_SelectInputTrigger(RPM_SLAVE_TIM, TIM_TS_ITR1);
    TIM_SelectSlaveMode(RPM_SLAVE_TIM, TIM_SlaveMode_External1);
}

void Rpm_Hall_NVIC_Init() {

}

void Rpm_Tim_NVIC_Init() {
    NVIC_InitTypeDef NVIC_InitStructure;
    // 配置TIM中断	
    NVIC_InitStructure.NVIC_IRQChannel = RPM_TIM_IRQn;      	// 选择中断通道
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;	// 抢占式中断优先级设置为0
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;		// 响应式中断优先级设置为0
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			// 中断使能
    NVIC_Init(&NVIC_InitStructure);							// 配置中断
}

void Rpm_Tim_Init() {

    Rpm_Hall_Exit_Config();
    Rpm_Tim_GPIO_Init();
    Rpm_Tim_Mode_Init();
    Rpm_Tim_NVIC_Init();

    TIM_ClearFlag(RPM_MASTER_TIM, TIM_FLAG_Update/* |TIM_IT_CC1 */);					//清除溢出中断标志
    TIM_ITConfig(RPM_MASTER_TIM,TIM_IT_Update/* |TIM_IT_CC1,ENABLE */, ENABLE);				//开启TIM2的中断
    TIM_Cmd(RPM_MASTER_TIM, ENABLE);
    TIM_Cmd(RPM_SLAVE_TIM, ENABLE);
}

#define RPM_WINDOW_SIZE 8
#define PPR 1 //转动一圈脉冲个数

typedef struct {
    volatile uint32_t last_tick;
    volatile uint32_t last_ovf;
    uint32_t rpm_buffer[RPM_WINDOW_SIZE];
    uint8_t rpm_index;
    uint8_t rpm_count;
    volatile float rpm_avg;
//    uint32_t last_update_ms;
} RPMSensor_t;

volatile RPMSensor_t rpm_sensor = {0};

void update_rpm(float new_rpm)
{
    rpm_sensor.rpm_avg = new_rpm;
    return;
    // 替换旧值
    rpm_sensor.rpm_buffer[rpm_sensor.rpm_index] = new_rpm;

    // 更新索引
    rpm_sensor.rpm_index = (rpm_sensor.rpm_index + 1) % RPM_WINDOW_SIZE;

    // 更新有效数量（前N次填满）
    if (rpm_sensor.rpm_count < RPM_WINDOW_SIZE)
        rpm_sensor.rpm_count++;

    // 重新计算平均
    float sum = 0;
    for (uint8_t i = 0; i < rpm_sensor.rpm_count; i++) {
        sum += rpm_sensor.rpm_buffer[i];
    }
    rpm_sensor.rpm_avg = rpm_sensor.rpm_count == 0 ? new_rpm : sum / rpm_sensor.rpm_count;
}

void RPM_TIM_IRQHandler() {

    if ( TIM_GetITStatus( RPM_MASTER_TIM, TIM_IT_Update) != RESET ) {
        TIM_ClearITPendingBit(RPM_MASTER_TIM , TIM_IT_Update);
			  uint16_t count = RPM_SLAVE_TIM->CNT;
			  if (count < rpm_sensor.last_ovf) {
					  count += 65536;
				}
        if(RPM_SLAVE_TIM->CNT - rpm_sensor.last_ovf > RPM_MAX_COUNT - 1) { // 超过 6s 未检测到第二次脉冲，则清零
            rpm_sensor.rpm_avg = 0.0;
            rpm_sensor.last_ovf = count;
//            printf("%d %d\n", GetSysTickMs(), RPM_MAX_COUNT);
        }
    }

//    if ( TIM_GetITStatus( RPM_MASTER_TIM, TIM_IT_CC1) != RESET ) {
//        TIM_ClearITPendingBit(RPM_MASTER_TIM, TIM_IT_CC1);

//        // 获取组合时间戳（伪 32 位 CNT）
//        uint16_t low = TIM_GetCapture1(RPM_MASTER_TIM);
//        uint16_t high = RPM_SLAVE_TIM->CNT;
//        uint32_t now = ((uint32_t)high << 16) | low;
//        rpm_sensor.last_ovf = high;
//        // 计算间隔 ticks
//        uint32_t diff = now - rpm_sensor.last_tick;
//        rpm_sensor.last_tick = now;

//        // 计算转速（单位 RPM）
//        if (diff > 0) {
//            float rpm = (60.0 * GENERAL_RPM_TIM_CLK) / (diff * PPR);
//            update_rpm(rpm);
//        }
//    }

}

//static uint32_t read_tim_now_safe(volatile TIM_TypeDef *low_tim, volatile TIM_TypeDef *high_tim) {
//    uint32_t high1, high2, low;
//    do {
//        high1 = high_tim->CNT;
//        low   = low_tim->CNT;
//        high2 = high_tim->CNT;
//    } while (high1 != high2);

//    return (uint32_t)high2 * (uint32_t)GENERAL_RPM_TIM_Period + (uint32_t)low;
//}

void RPM_HALL_EXIT_IRQHandler() {
    if ( EXTI_GetITStatus(RPM_HALL_EXIT_LINE) != RESET ) {
        EXTI_ClearITPendingBit(RPM_HALL_EXIT_LINE);

        // 获取组合时间戳（伪 32 位 CNT）
				uint32_t high1, high2, low;
				do {
						high1 = RPM_SLAVE_TIM->CNT;
						low   = RPM_MASTER_TIM->CNT;
						high2 = RPM_SLAVE_TIM->CNT;
				} while (high1 != high2);
        uint32_t now = (uint32_t)high2 * GENERAL_RPM_TIM_Period + low;
        rpm_sensor.last_ovf = high2;
        // 计算间隔 ticks
        uint32_t diff = 0;
        if (now >= rpm_sensor.last_tick) {
            diff = now - rpm_sensor.last_tick;
        } else {
            // 回绕处理（不必要但有时为了可读性加上）
            diff = (UINT32_MAX -rpm_sensor.last_tick + 1) + now;
        }
        printf("high %d, low %d, diff %d\n", high2, low, diff);
        rpm_sensor.last_tick = now;
        
        // 计算转速（单位 RPM）
        if (diff > 0) {
            float rpm = (60.0 * GENERAL_RPM_TIM_CLK) / (diff * PPR);
            update_rpm(rpm);
        }
    }
}

float getRpm() {
//    printf("rpm %.4f\n", rpm_sensor.rpm_avg);
    return rpm_sensor.rpm_avg;
}

