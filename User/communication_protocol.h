#ifndef __COMMUNICATION_PROTOCOL_H
#define __COMMUNICATION_PROTOCOL_H
#include <stdio.h>
#include "stm32f10x.h"

#define FLASH_SAVE_ADDR 0x0807F800 // flash×îºóÒ»Ò³

union union_data {
    uint16_t short_data;
    int int_data;
    float float_data;
};

struct frame {
    uint8_t slave;
    uint8_t func_code;
    uint8_t data_count;
    uint8_t* data;
    uint16_t reg_count;
    uint8_t addr[2];
};


typedef struct {
    // display_param
    volatile float rpm;
    volatile float torque;
    volatile float power;

    // average power
    volatile float avg_power;
    volatile float avg_period;
    
    // trend data (include rpm/torque/power)
    volatile uint16_t query_time; // 0: 5min; 1: 1 hour; 2: 24h
    volatile uint16_t query_type; // 0: torque; 1: power; 2: rpm
    volatile float qavg_torque;
    volatile float qavg_power;
    volatile float qavg_rpm;
    volatile float qavg_torque_points[60];
    volatile float qavg_power_points[60];
    volatile float qavg_rpm_points[60];

    // shaft params
    volatile float outside_diameter;
    volatile float inside_diameter;
    volatile float shear_modulus;
    volatile float elastic_modulus;
    volatile float poisson_ratio;
    volatile uint16_t rotation_direction; // 0: left; 1: right
    volatile uint16_t modulus_selection; // 0: shear; 1: elastic

    // measure_param
    volatile float sampling_frequency;
    volatile int average_time;
    volatile uint16_t average_method;
    volatile float verification_coefficient;
    volatile float k;
    volatile float zero_voltage;
    volatile uint16_t start_zero;
    volatile uint16_t stop_zero;
		
		// board voltage
		volatile float stator_v;
		volatile float rotator_v;
} rs485_params;

void Protocol_Init(void);
void Protocol_GetAndProcess485Data(void);
void Protocol_Get485Data(uint16_t addr, uint16_t *count, uint8_t *data);
void Protocol_Save485Data(uint16_t addr, uint8_t *data, uint16_t data_count);
void Protocol_Send485Data(struct frame *f);
void Protocol_Send4854Data(struct frame *f);
void Protocol_GetAndProcess24gData(void);
void temp_send24gdata(void);
void Protocol_StartSampling(void);
void Protocol_StopSampling(void);
void Protocol_SetSamplingFreq(uint16_t freq);
void communication_tick(void);
void data_transaction(void);
void set_sampling_frequency(void* data);
void Delay(__IO uint32_t nCount);
#endif

