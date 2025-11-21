
#include "communication_protocol.h"
#include "bsp_usart_485.h"
#include "bsp_usart4_485.h"
#include "bsp_usart_24g.h"
#include <string.h>
#include <stddef.h>
#include "bsp_systick.h"
#include "data_process.h"
#include "bsp_rpm.h"
#include "bsp_adc1.h"

#define MODBUS_SLAVE_ADDR  0x01
#define MODBUS_MAX_DATA_LEN 128

void query_avg_power(void* data);
void query_avg_value(void* data);
void cal_g(void* data);
void cal_torque_factor(void* data);
void cal_zero_voltage(void* data);
void set_sampling_frequency(void* data);
void set_v(void* data);
void set_positive_or_negative(void* data);
void cal_r_factor(void* data);
void cal_torque_r_factor(void* data);

typedef enum {
    PARAM_TYPE_FLOAT,
    PARAM_TYPE_INT32,
    PARAM_TYPE_UINT16,
		PARAM_TYPE_FLOAT_P2,
    PARAM_TYPE_FLOAT_60,
	  PARAM_TYPE_FLOAT_P3,
} ParamType;

typedef struct {
    const char *name;
    ParamType type;
    size_t offset;
    uint16_t modbus_addr;
    uint8_t save_to_flash;  // 1 表示存储，0 表示不需要存储
    void (*handler_ptr)(void* data);
} ParamItem;

rs485_params all_params = {0};

ParamItem param_table[] = {
    { "torque",   PARAM_TYPE_FLOAT,   offsetof(rs485_params, torque),       0x0100, 0, NULL },
    { "power",   PARAM_TYPE_FLOAT,   offsetof(rs485_params, power),       0x0104, 0, NULL },
    { "rpm",   PARAM_TYPE_FLOAT,   offsetof(rs485_params, rpm),       0x0108, 0, NULL },
		{ "r_t_p",   PARAM_TYPE_FLOAT_P3,   offsetof(rs485_params, rpm),       0x0112, 0, NULL },
    { "avg_power",   PARAM_TYPE_FLOAT,   offsetof(rs485_params, avg_power),       0x0200, 0, NULL },
    { "avg_period",   PARAM_TYPE_FLOAT,   offsetof(rs485_params, avg_period),       0x0204, 0, query_avg_power },
    { "query_time",   PARAM_TYPE_UINT16,   offsetof(rs485_params, query_time),       0x0300, 0, query_avg_value },
    { "query_type",   PARAM_TYPE_UINT16,   offsetof(rs485_params, query_type),       0x0304, 0, query_avg_value },
    { "qavg_torque",   PARAM_TYPE_FLOAT,   offsetof(rs485_params, qavg_torque),       0x0308, 0, NULL },
    { "qavg_power",   PARAM_TYPE_FLOAT,   offsetof(rs485_params, qavg_power),       0x0312, 0, NULL },
    { "qavg_rpm",   PARAM_TYPE_FLOAT,   offsetof(rs485_params, qavg_rpm),       0x0316, 0, NULL },
//    { "qavg_torque_points",   PARAM_TYPE_FLOAT_60,   offsetof(rs485_params, qavg_torque_points),       0x0600, 0, NULL },
//    { "qavg_power_points",   PARAM_TYPE_FLOAT_60,   offsetof(rs485_params, qavg_power_points),       0x0700, 0, NULL },
//    { "qavg_rpm_points",   PARAM_TYPE_FLOAT_60,   offsetof(rs485_params, qavg_rpm_points),       0x0800, 0, NULL },
    { "outside_diameter",      PARAM_TYPE_FLOAT,   offsetof(rs485_params, outside_diameter),            0x0400, 1, cal_torque_r_factor },
    { "inside_diameter",      PARAM_TYPE_FLOAT,   offsetof(rs485_params, inside_diameter),            0x0404, 1, cal_torque_r_factor },
    { "shear_modulus",   PARAM_TYPE_FLOAT,   offsetof(rs485_params, shear_modulus),       0x0408, 1, cal_torque_r_factor },
    { "elastic_modulus",   PARAM_TYPE_FLOAT,   offsetof(rs485_params, elastic_modulus),       0x0412, 1, cal_g },
    { "poisson_ratio",   PARAM_TYPE_FLOAT,   offsetof(rs485_params, poisson_ratio),       0x0416, 1, cal_g },
    { "rotation_direction",   PARAM_TYPE_UINT16,   offsetof(rs485_params, rotation_direction),       0x0420, 1, cal_torque_r_factor },
    { "modulus_selection",   PARAM_TYPE_UINT16,   offsetof(rs485_params, modulus_selection),       0x0424, 1, NULL },
    { "sampling_frequency",   PARAM_TYPE_FLOAT,   offsetof(rs485_params, sampling_frequency),       0x0500, 1, set_sampling_frequency },
    { "average_time",   PARAM_TYPE_INT32,   offsetof(rs485_params, average_time),       0x0504, 0, NULL },
    { "average_method",   PARAM_TYPE_UINT16,   offsetof(rs485_params, average_method),       0x0508, 0, NULL },
    { "verification_coefficient",   PARAM_TYPE_FLOAT,   offsetof(rs485_params, verification_coefficient),       0x0512, 1, cal_r_factor },
    { "k",   PARAM_TYPE_FLOAT,   offsetof(rs485_params, k),       0x0516, 1, cal_r_factor },
    { "zero_voltage",   PARAM_TYPE_FLOAT,   offsetof(rs485_params, zero_voltage),       0x0520, 1, set_v },
    { "start_zero",   PARAM_TYPE_UINT16,   offsetof(rs485_params, start_zero),       0x0524, 0, cal_zero_voltage },
    { "stop_zero",   PARAM_TYPE_UINT16,   offsetof(rs485_params, stop_zero),       0x0528, 0, cal_zero_voltage },
		{ "board_v",   PARAM_TYPE_FLOAT_P2,   offsetof(rs485_params, stator_v),       0x0600, 0, NULL },
};

#define PARAM_PTR(p) ((void *)((uint8_t *)&all_params + (p)->offset))

ParamItem* get_param_by_modbus_addr(uint16_t addr)
{
    for (int i = 0; i < sizeof(param_table); i++) {
        ParamItem *p = &param_table[i];
//        printf("addr %x\n", p->modbus_addr);
        uint16_t reg_len = 1;  // 默认寄存器数
        if (p->type == PARAM_TYPE_FLOAT || p->type == PARAM_TYPE_INT32)
            reg_len = 2;
        if (addr >= p->modbus_addr && addr < p->modbus_addr + reg_len) {
//            printf("addr %x\n", addr);
            return p;
        }
    }
    return NULL;  // 没找到
}

void Delay(__IO uint32_t nCount)	 //简单的延时函数
{
	for(; nCount != 0; nCount--);
}

void Load_Params_From_Flash(rs485_params *params) {
    memcpy(params, (void *)FLASH_SAVE_ADDR, sizeof(rs485_params));
}

void Save_Params_To_Flash(rs485_params *params) {
    uint32_t *data = (uint32_t *)params;
    uint32_t addr = FLASH_SAVE_ADDR;

    FLASH_Unlock();
    FLASH_ErasePage(addr);

    for (uint32_t i = 0; i < sizeof(rs485_params) / 4; i++) {
        FLASH_ProgramWord(addr, data[i]);
        addr += 4;
    }

    FLASH_Lock();
}

void Protocol_Init() {
    SysTick_Init();
    Usart_485_init();
		Usart4_485_init();
    Usart_24G_init();

    // 从flash中读取参数
    Load_Params_From_Flash(&all_params);
//    cal_torque_factor(NULL);
    //TODO : cal other factor
    cal_r_factor(NULL);
    cal_torque_r_factor(NULL);
    set_v(NULL);

//    all_params.rpm = 0;
//    all_params.torque = 0;
//    all_params.power = 0;
//    all_params.k = 2.07;
//    all_params.verification_coefficient = 3.3;
}

uint16_t Protocol_CRC16(uint8_t *buf, uint16_t len)
{
    uint16_t crc = 0xFFFF;
    for (uint16_t i = 0; i < len; i++) {
        crc ^= buf[i];
        for (uint8_t j = 0; j < 8; j++) {
            if (crc & 0x0001)
                crc = (crc >> 1) ^ 0xA001;
            else
                crc >>= 1;
        }
    }
    return crc;
}

void Protocol_GetAndProcess485Data() {
    uint16_t len = 0;
    
    uint8_t * buf = RS485_TryGetData(&len);
    
    if (len < 8 || buf == NULL) {
        return;
    }
//    printf("%d\n", len);
    uint16_t crc_calc = Protocol_CRC16(buf, len - 2);
    uint16_t crc_recv = buf[len - 2] | (buf[len - 1] << 8);
//    printf("p2\n");
    if (crc_calc != crc_recv && len >= 8) {
        printf("CRC错误 %d %02x %02x %02x %02x %02x %02x %02x %02x, %x %x \n", len, buf[0], buf[1], buf[2], buf[3], buf[4], buf[5], buf[6], buf[7], crc_calc, crc_recv);
    } else if (buf[0] == MODBUS_SLAVE_ADDR) {
        uint8_t func = buf[1];
//        printf("CRC %d %02x %02x %02x %02x %02x %02x %02x %02x, %x %x \n", len, buf[0], buf[1], buf[2], buf[3], buf[4], buf[5], buf[6], buf[7], crc_calc, crc_recv);
        switch(func) {
            case 0x03:
            {
//                printf("Corr %02x %02x %02x %02x %02x %02x %02x %02x\n", buf[0], buf[1], buf[2], buf[3], buf[4], buf[5], buf[6], buf[7]);
//                uint16_t byte_count = (buf[5] | (buf[4] << 8)) * 2;
                uint16_t addr = buf[2] << 8 | buf[3];
                uint8_t data[MODBUS_MAX_DATA_LEN];
                uint16_t data_count = 0;
//                printf("返回 %d 字节\r\n", byte_count);
                Protocol_Get485Data(addr, &data_count, data);

                struct frame f;
                f.slave = MODBUS_SLAVE_ADDR;
                f.func_code = 0x03;
                f.data_count = data_count;
                f.data = data;
                Protocol_Send485Data(&f);
                break;
            }
            case 0x06:
            {
                uint16_t addr = buf[2] << 8 | buf[3];
                // uint16_t data = buf[5] | (buf[4] << 8);
                Protocol_Save485Data(addr, &buf[4], 2);
                
                struct frame f;
                f.slave = MODBUS_SLAVE_ADDR;
                f.func_code = 0x06;
                f.addr[0] = buf[2];
                f.addr[1] = buf[3];
                f.data_count = 2;
                f.data = &buf[4];
                Protocol_Send485Data(&f);
                break;
            }
            case 0x10:
            {
                uint16_t addr = buf[2] << 8 | buf[3];
                uint16_t reg_count = buf[5] | (buf[4] << 8);
                uint8_t data_count = buf[6];
//                printf("data %.2f\n", *(float*)&buf[7]);
                Protocol_Save485Data(addr, &buf[7], data_count);
                
                struct frame f;
                f.slave = MODBUS_SLAVE_ADDR;
                f.func_code = 0x10;
                f.addr[0] = buf[2];
                f.addr[1] = buf[3];
                f.reg_count = reg_count;
                Protocol_Send485Data(&f);
                break;
            }
            default:
                printf("unknown func code %x", func);

        }
    }
}

void Protocol_GetAndProcess4854Data() {
    uint16_t len = 0;
    
    uint8_t * buf = RS485_4_TryGetData(&len);
    
    if (len < 8 || buf == NULL) {
        return;
    }
//    printf("%d\n", len);
    uint16_t crc_calc = Protocol_CRC16(buf, len - 2);
    uint16_t crc_recv = buf[len - 2] | (buf[len - 1] << 8);
//    printf("p2\n");
    if (crc_calc != crc_recv && len >= 8) {
        printf("CRC错误 %d %02x %02x %02x %02x %02x %02x %02x %02x, %x %x \n", len, buf[0], buf[1], buf[2], buf[3], buf[4], buf[5], buf[6], buf[7], crc_calc, crc_recv);
    } else if (buf[0] == MODBUS_SLAVE_ADDR) {
        uint8_t func = buf[1];
//        printf("CRC %d %02x %02x %02x %02x %02x %02x %02x %02x, %x %x \n", len, buf[0], buf[1], buf[2], buf[3], buf[4], buf[5], buf[6], buf[7], crc_calc, crc_recv);
        switch(func) {
            case 0x03:
            {
//                printf("Corr %02x %02x %02x %02x %02x %02x %02x %02x\n", buf[0], buf[1], buf[2], buf[3], buf[4], buf[5], buf[6], buf[7]);
//                uint16_t byte_count = (buf[5] | (buf[4] << 8)) * 2;
                uint16_t addr = buf[2] << 8 | buf[3];
                uint8_t data[MODBUS_MAX_DATA_LEN];
                uint16_t data_count = 0;
//                printf("返回 %d 字节\r\n", byte_count);
                Protocol_Get485Data(addr, &data_count, data);

                struct frame f;
                f.slave = MODBUS_SLAVE_ADDR;
                f.func_code = 0x03;
                f.data_count = data_count;
                f.data = data;
                Protocol_Send4854Data(&f);
                break;
            }
            case 0x06:
            {
                uint16_t addr = buf[2] << 8 | buf[3];
                // uint16_t data = buf[5] | (buf[4] << 8);
                Protocol_Save485Data(addr, &buf[4], 2);
                
                struct frame f;
                f.slave = MODBUS_SLAVE_ADDR;
                f.func_code = 0x06;
                f.addr[0] = buf[2];
                f.addr[1] = buf[3];
                f.data_count = 2;
                f.data = &buf[4];
                Protocol_Send4854Data(&f);
                break;
            }
            case 0x10:
            {
                uint16_t addr = buf[2] << 8 | buf[3];
                uint16_t reg_count = buf[5] | (buf[4] << 8);
                uint8_t data_count = buf[6];
//                printf("data %.2f\n", *(float*)&buf[7]);
                Protocol_Save485Data(addr, &buf[7], data_count);
                
                struct frame f;
                f.slave = MODBUS_SLAVE_ADDR;
                f.func_code = 0x10;
                f.addr[0] = buf[2];
                f.addr[1] = buf[3];
                f.reg_count = reg_count;
                Protocol_Send4854Data(&f);
                break;
            }
            default:
                printf("unknown func code %x", func);

        }
    }
}

float Protocol_RegistersToFloat(uint8_t *float_bytes) {
    float result;
    memcpy(&result, float_bytes, sizeof(float));
    return result;
}

uint32_t Protocol_RegistersToInt(uint8_t *int_bytes) {
    uint32_t result;
    memcpy(&result, int_bytes, sizeof(uint32_t));
    return result;
}

void Protocol_FloatToRegisters(float value, uint8_t *float_bytes) {
    if (float_bytes == NULL)
        return;
    memcpy(float_bytes, &value, sizeof(float));
}

void swap_each_word_bytes(uint8_t *data, size_t len) {
    if (len % 2 != 0) return;  // 必须是偶数个字节

    for (size_t i = 0; i < len; i += 2)
    {
        uint8_t temp = data[i];
        data[i] = data[i + 1];
        data[i + 1] = temp;
    }
}

void Protocol_Get485Data(uint16_t addr, uint16_t *count, uint8_t *data) {
    if (data == NULL)
        return;
    ParamItem* p = get_param_by_modbus_addr(addr);
//		printf("get485 %d %p %d 0x%x\n", addr, p, p->type, p->modbus_addr);
    if (p == NULL)
        return;
    switch (p->type) {
        case PARAM_TYPE_FLOAT:
            *count = 4;
            memcpy(data, PARAM_PTR(p), *count);
//            printf("485 %.2f\r\n", *(float *)PARAM_PTR(p));
            // 大小端转换  0xA 0xB 0xC 0xD 转换为 0xB 0xA 0xD 0xC
            swap_each_word_bytes(data, *count);
            break;
        case PARAM_TYPE_INT32:
            *count = 4;
            memcpy(data, PARAM_PTR(p), *count);
//            printf("485 %d\r\n", *(int32_t *)PARAM_PTR(p));
            // 大小端转换  0xA 0xB 0xC 0xD 转换为 0xB 0xA 0xD 0xC
            swap_each_word_bytes(data, *count);
            break;
        case PARAM_TYPE_UINT16:
            *count = 2;
            memcpy(data, PARAM_PTR(p), *count);
//            printf("485 %u\r\n", *(uint16_t *)PARAM_PTR(p));
            // 大小端转换  0xA 0xB 转换为 0xB 0xA
            swap_each_word_bytes(data, *count);
            break;
        case PARAM_TYPE_FLOAT_60:
            *count = 4 * 60;
            memcpy(data, PARAM_PTR(p), *count);
//            printf("%u\r\n", *(uint16_t *)PARAM_PTR(p));
            // 大小端转换  0xA 0xB 转换为 0xB 0xA
            swap_each_word_bytes(data, *count);
            break;
				case PARAM_TYPE_FLOAT_P3:
            *count = 4 * 3;
            memcpy(data, PARAM_PTR(p), *count);
//            printf("%u\r\n", *(uint16_t *)PARAM_PTR(p));
            // 大小端转换  0xA 0xB 转换为 0xB 0xA
            swap_each_word_bytes(data, *count);
            break;
				case PARAM_TYPE_FLOAT_P2:
            *count = 4 * 2;
						printf("count %d %p %p\n ", *count, PARAM_PTR(p), &all_params.stator_v);
            memcpy(data, PARAM_PTR(p), *count);
//            printf("%u\r\n", *(uint16_t *)PARAM_PTR(p));
            // 大小端转换  0xA 0xB 转换为 0xB 0xA
            swap_each_word_bytes(data, *count);
						printf("copy done");
            break;
        default:
            break;
    }
}

void Protocol_Save485Data(uint16_t addr, uint8_t *data, uint16_t data_count) {
    if (data == NULL)
        return;
    ParamItem* p = get_param_by_modbus_addr(addr);
    if (p == NULL)
        return;

    uint8_t temp[data_count];
    for (size_t i = 0; i < data_count; i++)
    {
        temp[i] = data[i];
    }

    swap_each_word_bytes(temp, data_count);
    memcpy(PARAM_PTR(p), temp, data_count);

    if (p->save_to_flash)
        Save_Params_To_Flash(&all_params);

    if (p->handler_ptr) {
        p->handler_ptr((void*)&addr);
    }
    
    switch (p->type) {
        case PARAM_TYPE_FLOAT:
            printf("do %f\n", all_params.outside_diameter);
            printf("%.2f\r\n", *(float *)PARAM_PTR(p));
            // 大小端转换  0xA 0xB 0xC 0xD 转换为 0xB 0xA 0xD 0xC

            break;
        case PARAM_TYPE_INT32:

            printf("%d\r\n", *(int32_t *)PARAM_PTR(p));
            // 大小端转换  0xA 0xB 0xC 0xD 转换为 0xB 0xA 0xD 0xC
//            swap_each_word_bytes(data, *count);
            break;
        case PARAM_TYPE_UINT16:

            printf("%u\r\n", *(uint16_t *)PARAM_PTR(p));
            // 大小端转换  0xA 0xB 转换为 0xB 0xA
//            swap_each_word_bytes(data, *count);
            break;
        default:
            break;
    }
}

void Protocol_Send485Data(struct frame *f) {
    uint8_t frame[256];  // 注意长度限制
    uint16_t len = 0;
    uint16_t crc = 0;
    switch(f->func_code) {
        case 0x03:
            frame[0] = f->slave;
            frame[1] = f->func_code;
            frame[2] = f->data_count;
            for (int i = 0; i < f->data_count; i++) {
                frame[3 + i] = f->data[i];
            }
            len = 3 + f->data_count;
            crc = Protocol_CRC16(frame, len);
            frame[len++] = crc & 0xFF;
            frame[len++] = (crc >> 8) & 0xFF;
            break;
        case 0x06:
            frame[0] = f->slave;
            frame[1] = f->func_code;
            frame[2] = f->addr[0];
            frame[3] = f->addr[1];
            for (int i = 0; i < f->data_count; i++) {
                frame[4 + i] = f->data[i];
            }
            len = 4 + f->data_count;
            crc = Protocol_CRC16(frame, len);
            frame[len++] = crc & 0xFF;
            frame[len++] = (crc >> 8) & 0xFF;
            break;
        case 0x10:
            frame[0] = f->slave;
            frame[1] = f->func_code;
            frame[2] = f->addr[0];
            frame[3] = f->addr[1];
            frame[4] = (f->reg_count >> 8) & 0xFF;
            frame[5] = f->reg_count & 0xFF;
            crc = Protocol_CRC16(frame, 6);
            frame[6] = crc & 0xFF;
            frame[7] = (crc >> 8) & 0xFF;
            len = 8;
            break;
        default:
            break;
    }
//    printf("send %x %x %x %x %x %x %x %x\n", frame[0], frame[1], frame[2], frame[3], frame[4], frame[5], frame[6], frame[7]);
    RS485_SendData(frame, len);
}

void Protocol_Send4854Data(struct frame *f) {
    uint8_t frame[256];  // 注意长度限制
    uint16_t len = 0;
    uint16_t crc = 0;
    switch(f->func_code) {
        case 0x03:
            frame[0] = f->slave;
            frame[1] = f->func_code;
            frame[2] = f->data_count;
            for (int i = 0; i < f->data_count; i++) {
                frame[3 + i] = f->data[i];
            }
            len = 3 + f->data_count;
            crc = Protocol_CRC16(frame, len);
            frame[len++] = crc & 0xFF;
            frame[len++] = (crc >> 8) & 0xFF;
            break;
        case 0x06:
            frame[0] = f->slave;
            frame[1] = f->func_code;
            frame[2] = f->addr[0];
            frame[3] = f->addr[1];
            for (int i = 0; i < f->data_count; i++) {
                frame[4 + i] = f->data[i];
            }
            len = 4 + f->data_count;
            crc = Protocol_CRC16(frame, len);
            frame[len++] = crc & 0xFF;
            frame[len++] = (crc >> 8) & 0xFF;
            break;
        case 0x10:
            frame[0] = f->slave;
            frame[1] = f->func_code;
            frame[2] = f->addr[0];
            frame[3] = f->addr[1];
            frame[4] = (f->reg_count >> 8) & 0xFF;
            frame[5] = f->reg_count & 0xFF;
            crc = Protocol_CRC16(frame, 6);
            frame[6] = crc & 0xFF;
            frame[7] = (crc >> 8) & 0xFF;
            len = 8;
            break;
        default:
            break;
    }
//    printf("send %x %x %x %x %x %x %x %x\n", frame[0], frame[1], frame[2], frame[3], frame[4], frame[5], frame[6], frame[7]);
    RS485_4_SendData(frame, len);
}

void query_avg_power(void* data) {
    all_params.avg_power = get_avg_data_past_minutes(all_params.avg_period*60, 1);
}

void query_avg_value(void* data) {
    static uint16_t flag = 0;
    uint16_t addr = 0;
    if (data)
        addr = *(uint16_t*)data;
    if (addr == 0x3000) {
        flag |= 0x1;
    } else if (addr == 0x3004) {
        flag |= 0x2;
    }
    
    if (flag == 0x3) {
        int minutes = 0;
        switch(all_params.query_time) {
            case 0:
                minutes = 5;
                break;
            case 1:
                minutes = 60;
                break;
            case 2:
                minutes = 60*24;
                break;
        }
        float avg = get_avg_data_past_minutes(minutes, all_params.query_type);
        switch(all_params.query_type) {
            case 0:
                all_params.qavg_torque = avg;
                break;
            case 1:
                all_params.qavg_power = avg;
                break;
            case 2:
                all_params.qavg_rpm = avg;
                break;
        }
    }
}

void cal_g(void* data) {
    if (all_params.elastic_modulus != 0 && all_params.poisson_ratio != 0) {
        all_params.shear_modulus = calculate_g(all_params.elastic_modulus, all_params.poisson_ratio);
        cal_torque_r_factor(NULL);
    }
}

void cal_torque_factor(void* data) {
    float v_out = 1.0f;
    float v_exc = all_params.verification_coefficient != 0? all_params.verification_coefficient : 3.3;
    float g =  all_params.modulus_selection == 0 ? all_params.shear_modulus : calculate_g(all_params.elastic_modulus, all_params.poisson_ratio);
    float d_o = all_params.outside_diameter;
    float d_i = all_params.inside_diameter;
    float gf = all_params.k;
    float g_xmt = 128;
    int n = 4;
    int rotation = all_params.rotation_direction == 0 ? 1 : -1;
    printf("gf %f", gf);
    calculate_torque_factor(v_out, v_exc, g, d_o, d_i, gf, g_xmt, n, rotation);
}

void cal_r_factor(void* data) {
    float v_exc = all_params.verification_coefficient != 0? all_params.verification_coefficient : 3.3;
    calculate_r_factor(v_exc, all_params.k);
}

void cal_torque_r_factor(void* data) {
    float g =  all_params.modulus_selection == 0 ? all_params.shear_modulus : calculate_g(all_params.elastic_modulus, all_params.poisson_ratio);
    float d_o = all_params.outside_diameter/1000;
    float d_i = all_params.inside_diameter/1000;
    int rotation = all_params.rotation_direction == 0 ? 1 : -1;
    calculate_torque_r_factor(g, d_o, d_i, rotation);
    
}
void set_positive_or_negative(void* data) {
//    all_params.rotation_direction = all_params.rotation_direction == 0 ? 1 : -1;
}

typedef struct {
    float sum;
    uint32_t count;
    uint16_t start;
} voltage_cal;

static voltage_cal zero_v = {0};
void cal_zero_voltage(void* data) {
    if (all_params.start_zero == 1) {
        zero_v.start = 1;
    }
    if (all_params.stop_zero == 1) {
        zero_v.start = 0;
        all_params.start_zero = 0;
        all_params.stop_zero = 0;
        all_params.zero_voltage = zero_v.count == 0? 0 : zero_v.sum / zero_v.count;
        set_zero_v(all_params.zero_voltage/1000);
        Save_Params_To_Flash(&all_params);
        zero_v.sum = 0;
        zero_v.count = 0;
    }
}

void set_v(void* data) {
    set_zero_v(all_params.zero_voltage/1000);
}

static uint16_t is_rotator_connected = 0;
static voltage_cal avg_v = {0};
void sum_voltage(float current_v) {
    avg_v.sum += current_v;
    avg_v.count++;
    if (zero_v.start == 1) {
        zero_v.sum += current_v;
        zero_v.count++;
    }
    
    // 转子心跳信号
    is_rotator_connected = 1;
}

static uint16_t is_one_second_tick = 0;
static uint16_t is_100ms_tick = 0;
void communication_tick(){
    static uint32_t ticks = 0;
    ticks++;
		if (ticks % 100 == 0) {
				is_100ms_tick = 1;
		}
    if (ticks == 1000) { // 1000ms
        is_one_second_tick = 1;
        ticks = 0;
    }
}

void update_board_voltage() {
		if (is_100ms_tick) {
				is_100ms_tick = 0;
			  all_params.stator_v = ADC1_ReadVoltage();
				printf("board v %f\n", all_params.stator_v);
		}
}
static output_data display_data = {0};
void cal_data_per_second() {
    if (is_one_second_tick) {
        is_one_second_tick = 0;
        float v = 0;
        if (avg_v.count != 0) {
            v = avg_v.sum / avg_v.count;
            avg_v.sum = 0;
            avg_v.count = 0;
        }

        display_data = process_voltage_data(v / 1000, getRpm());
        all_params.rpm = display_data.rpm; //  calculate_r(v/1000);
        all_params.torque = display_data.torque / 1000;
        all_params.power = display_data.power;
        printf("v %f mv, r %f\n", v, all_params.rpm);
        // 转子心跳信号处理
        if (is_rotator_connected == 1) {
            is_rotator_connected = 0;
        } else {
            Protocol_SetSamplingFreq(all_params.sampling_frequency);
            Delay(0xFFFFF);
            Protocol_StartSampling();
        }
    }
}

void set_sampling_frequency(void* data) {
    float freq = all_params.sampling_frequency != 0 ? all_params.sampling_frequency : 50;
    Protocol_StopSampling();
    Delay(0xFFFFF);
    Protocol_SetSamplingFreq(freq);
    Delay(0xFFFFF);
    Protocol_StartSampling();
}

void Protocol_GetAndProcess24gData() {
    uint16_t len = 0;
    uint8_t * buf = USART_24G_TryGetData(&len);
    if (len < 6 || buf == NULL)
        return;

    uint16_t crc_calc = Protocol_CRC16(buf, len - 2);
    uint16_t crc_recv = buf[len - 2] | (buf[len - 1] << 8);

    if (crc_calc != crc_recv) {
        printf("CRC错误 %d, %x %x\n", len, crc_calc, crc_recv);
        return;
    } else {
//        printf("CRC %d, %x %x\n", len, crc_calc, crc_recv);
    }
    if (buf[0] == 0x32 && buf[1] == 0x33) {
        if (buf[2] == 0x04) { // board voltage
					  float board_voltage = Protocol_RegistersToFloat(&buf[3]);
					  all_params.rotator_v = board_voltage;
						printf("rotator v %f\n", all_params.rotator_v);
				} else if (buf[2] == 0x05) { // 应变或电压数据
            float cur_voltage = Protocol_RegistersToFloat(&buf[3]);
            sum_voltage(cur_voltage); //display_data.rpm;
            printf("v %f\n", cur_voltage);
						if (len > 9) {
								float board_voltage = Protocol_RegistersToFloat(&buf[7]);
								all_params.rotator_v = board_voltage;
								printf("rotator v %f\n", all_params.rotator_v);
						}
        } else if (buf[2] == 0x06) {
            if (buf[3] == 0x00) {  // 分频指令应答数据，暂不处理
                printf("data:0x00\n");
            } else if (buf[3] == 0x01) {
                if (buf[4] == 0x03) {  // 采样开始命令应答数据，暂不处理
                    printf("data:0103\n");
                } else if (buf[4] == 0x04) { // 采样结束命令应答数据，暂不处理
                    printf("data:0104\n");
                }
            }
        }
    }
}

void temp_send24gdata() {
    uint8_t frame[9] = {0x32, 0x33, 0x06, 0x00, 0x05, 0x02, 0x00, 0x94, 0x61};
    USART_24G_SendData(frame, 9);
}

void Protocol_StartSampling() {
    uint8_t frame[9] = {0x32, 0x33, 0x06, 0x01, 0x03, 0x00, 0x01, 0x00, 0x00};
    uint16_t crc = Protocol_CRC16(frame, 7);
    frame[7] = crc & 0xFF;
    frame[8] = (crc >> 8) & 0xFF;
    USART_24G_SendData(frame, 9);
}

void Protocol_StopSampling() {
    uint8_t frame[9] = {0x32, 0x33, 0x06, 0x01, 0x04, 0x00, 0x01, 0x00, 0x00};
    uint16_t crc = Protocol_CRC16(frame, 7);
    frame[7] = crc & 0xFF;
    frame[8] = (crc >> 8) & 0xFF;
    USART_24G_SendData(frame, 9);
}

void Protocol_SetSamplingFreq(uint16_t freq) {
    uint8_t frame[9] = {0x32, 0x33, 0x06, 0x00, 0x05, 0x02, 0x00, 0x94, 0x61};
    uint16_t div = 19200 / freq;
    frame[5] = (div >> 8) & 0xFF;
    frame[6] = div & 0xFF;
    uint16_t crc = Protocol_CRC16(frame, 7);
    frame[7] = crc & 0xFF;
    frame[8] = (crc >> 8) & 0xFF;
    USART_24G_SendData(frame, 9);
}

void data_transaction() {
    Protocol_GetAndProcess24gData();
    Protocol_GetAndProcess485Data();
		Protocol_GetAndProcess4854Data();

		update_board_voltage();
    cal_data_per_second();
    cache_last_26h_data();
}


