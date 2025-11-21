#include "bsp_adc1.h"

#include "stm32f10x.h"
#include <stdio.h>

// 初始化 ADC
void ADC1_Init_LowPower(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    ADC_InitTypeDef  ADC_InitStructure;

    // 时钟使能
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC | RCC_APB2Periph_ADC1, ENABLE);

    // 配置 PC2 为模拟输入
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;
    GPIO_Init(GPIOC, &GPIO_InitStructure);

    // 配置 ADC 时钟：低功耗建议 ~6 MHz (PCLK2/12)
    RCC_ADCCLKConfig(RCC_PCLK2_Div8);

    // ADC 配置
    ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;
    ADC_InitStructure.ADC_ScanConvMode = DISABLE;              // 单通道
    ADC_InitStructure.ADC_ContinuousConvMode = ENABLE;        // 连续转换
    ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None; // 软件触发
    ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
    ADC_InitStructure.ADC_NbrOfChannel = 1;
    ADC_Init(ADC1, &ADC_InitStructure);

    // 通道配置，采样时间长（239.5周期），低功耗+高精度
    ADC_RegularChannelConfig(ADC1, ADC_Channel_12, 1, ADC_SampleTime_239Cycles5);

    // 开启 ADC
    ADC_Cmd(ADC1, ENABLE);

    // 校准
    ADC_ResetCalibration(ADC1);
    while(ADC_GetResetCalibrationStatus(ADC1));
    ADC_StartCalibration(ADC1);
    while(ADC_GetCalibrationStatus(ADC1));

    // 启动连续转换
    ADC_SoftwareStartConvCmd(ADC1, ENABLE);
}

// 主循环读取 ADC 最新值
uint16_t ADC1_Read(void)
{
    // 连续模式下，EOC 可能一直为 SET，直接读取最新值
    return ADC_GetConversionValue(ADC1);
}

// 将 ADC 值转换为电压 (Vref = 3.3V)
float ADC1_ReadVoltage(void)
{
    uint16_t value = ADC1_Read();
    return (float)value * 3.3f / 4095.0f;
}


