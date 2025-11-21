#include "stm32f10x.h"
#include "bsp_watchdog.h"

/*
* 支持范围大约在 几毫秒 ~ 30秒（受限于 LSI 和寄存器位宽）
*/

#define LSI_FREQ    40000   // 假设 LSI ≈ 40kHz，最好用实测值替换

// 可选的预分频因子，对应标准库宏
static const uint16_t IWDG_PrescalerTable[] = {4, 8, 16, 32, 64, 128, 256};
static const uint8_t  IWDG_PrescalerEnum[]  = {
    IWDG_Prescaler_4, IWDG_Prescaler_8, IWDG_Prescaler_16,
    IWDG_Prescaler_32, IWDG_Prescaler_64, IWDG_Prescaler_128, IWDG_Prescaler_256
};

// 自动配置 IWDG：输入期望超时时间 (ms)，自动算合适的分频与重载值
void IWDG_Config(uint32_t timeout_ms)
{
    uint16_t best_rlr = 0x0FFF;   // 默认最大
    uint8_t  best_pr  = IWDG_Prescaler_256;
    uint32_t min_error = 0xFFFFFFFF;

		RCC_APB1PeriphClockCmd(RCC_APB1Periph_BKP | RCC_APB1Periph_PWR, ENABLE);
		PWR_BackupAccessCmd(ENABLE);   // 允许访问备份域

    // 遍历所有预分频因子，寻找最接近期望值的组合
    for (int i = 0; i < 7; i++)
    {
        uint32_t presc = IWDG_PrescalerTable[i];

        // 计算理论需要的 RLR
        uint32_t rlr = (uint32_t)(((uint64_t)timeout_ms * LSI_FREQ) / (presc * 1000)) - 1;

        if (rlr > 0x0FFF) rlr = 0x0FFF; // 限制最大值

        // 计算实际超时时间
        uint32_t real_ms = ((rlr + 1) * presc * 1000) / LSI_FREQ;

        // 计算误差
        uint32_t error = (real_ms > timeout_ms) ? (real_ms - timeout_ms) : (timeout_ms - real_ms);

        if (error < min_error)
        {
            min_error = error;
            best_rlr = (uint16_t)rlr;
            best_pr  = IWDG_PrescalerEnum[i];
        }
    }

    // 开启 LSI
    RCC_LSICmd(ENABLE);
    while(RCC_GetFlagStatus(RCC_FLAG_LSIRDY) == RESET);

    // 允许写寄存器
    IWDG_WriteAccessCmd(IWDG_WriteAccess_Enable);

    // 设置分频与重载
    IWDG_SetPrescaler(best_pr);
    IWDG_SetReload(best_rlr);

    // 立即重载
    IWDG_ReloadCounter();

    // 启动看门狗
    IWDG_Enable();
}

