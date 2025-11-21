#ifndef __DATA_PROCESS_H
#define __DATA_PROCESS_H

#include "stm32f10x.h"

//#define SAVE_DATA_TO_SD 1

typedef struct {
    float torque;
    float power;
    float rpm;
} output_data;

#define AVG1M_COUNT 60   // 最近1小时，每分钟一次
#define AVG5M_COUNT 60   // 过去2~6小时，每5分钟一次
#define AVG10M_COUNT 120 // 过去7~26小时，每10分钟一次

typedef struct {
    float avg_1m[AVG1M_COUNT];     // 每分钟1个
    float avg_5m[AVG5M_COUNT];     // 每5分钟1个
    float avg_10m[AVG10M_COUNT];   // 每10分钟1个

    uint8_t idx_1m;
    uint8_t idx_5m;
    uint8_t idx_10m;
    
    float data_sum;
    uint16_t data_cnt;
} last_average_value;

float calculate_g(float elastic_modulus, float poisson_ratio);
void calculate_torque_factor(float v_out, float v_exc, float g, float d_o, float d_i, float gf, float g_xmt, int n, int rotation);
void calculate_torque_factor_by_correct(float v_out, float v_exc, float g, float d_o, float d_i, float gf);
void save_data(float data);
output_data process_voltage_data(float voltage, float rpm);
void set_zero_v(float voltage);
void data_tick(void);
float get_avg_data_past_minutes(int minutes, uint8_t type);
void cache_last_26h_data(void);
float calculate_r(float v_out);
float calculate_v(float v_out);
void calculate_r_factor(float v_ext, float k);
void calculate_torque_r_factor(float g, float d_o, float d_i, int rotation);
#endif

