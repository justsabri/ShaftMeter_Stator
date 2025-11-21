
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "ff.h"
#include "data_process.h"

#define PI 3.141592653589793f

volatile float g_zero_v = 0;
volatile float g_torque_factor = 0;
volatile float g_r_factor = 1/(3.3*2.07);
volatile float g_torque_r_factor = 0;

/** 
* voltage: 零位电压， V
*/
void set_zero_v(float voltage) {
    g_zero_v = voltage;
}

float calculate_g(float elastic_modulus, float poisson_ratio) {
    float g = elastic_modulus / (2 * (1 + poisson_ratio));
    return g;
}

/** 
* v_out: 应变片输出电压， V
* v_exc: 应变电桥激励电压, V
* g: G模量
* d_o: 轴外径, mm
* d_i: 轴内径, mm
* gf: 应变片灵敏度系数
* g_xmt: 发射极电压放大系数, 可以固定为128
* n: 活动臂阻数（全桥为4）
*/
void calculate_torque_factor(float v_out, float v_exc, float g, float d_o, float d_i, float gf, float g_xmt, int n, int rotation) {
    g_torque_factor = rotation * (v_out * PI * g * 4 * (d_o*d_o*d_o*d_o - d_i*d_i*d_i*d_i)) /
                            (v_exc * gf * n * 8000 * g_xmt * d_o);
    printf("g_f %f", g_torque_factor);
}

void calculate_torque_r_factor(float g, float d_o, float d_i, int rotation) {
    
    g_torque_r_factor = rotation * 2 * g * PI * (d_o*d_o*d_o*d_o - d_i*d_i*d_i*d_i) / d_o / 16;
    printf("g %f, do %f, di %f, r %d, f %f\n", g, d_o, d_i, rotation, g_torque_r_factor);
}


void calculate_r_factor(float v_ext, float k) {
    g_r_factor = 1 / (v_ext * k);
}
/** 
* v_out: 应变片输出电压， V
* ur
*/
float calculate_r(float v_out) {
    return (v_out - g_zero_v) * g_r_factor * 1000000;
}

/** 
* v_out: 应变片输出电压， V
*/
float calculate_v(float v_out) {
    return (v_out - g_zero_v) * 1000000;
}

/** 
* v_out: 应变片输出电压， V
*/
float calculate_torque(float v_out) {
//    return (v_out - g_zero_v) * g_torque_factor;
    float r = calculate_r(v_out);
    float t = r * g_torque_r_factor;
    printf("r %f, f %f, t %f\n", r, g_torque_r_factor, t);
    return t;
}

/** 
* torque: 扭矩，N*m
* rpm: 转速，r/s
*/
float calculate_power(float torque, float rpm) {
    return torque * 2 * PI *rpm / 60 / 1000;
}

void calculate_torque_factor_by_correct(float v_out, float v_exc, float g, float d_o, float d_i, float gf) {
    g_torque_factor = (v_out * PI * g * (d_o*d_o*d_o*d_o - d_i*d_i*d_i*d_i)) /
                            (v_exc * gf * 2 * d_o);
}

#define POWER_BUF_LEN 10  // 一组数据个数
float power_buffer[POWER_BUF_LEN];
volatile uint32_t power_buffer_index = 0;
#define WRITE_BUFFER_SIZE 1024
char write_buffer[WRITE_BUFFER_SIZE];
uint32_t write_index = 0;

void flush_buffer_to_sd(void) {
    if (write_index == 0) return;

    FIL file;
    UINT bw;

    f_open(&file, "1:/power_log.csv", FA_OPEN_ALWAYS | FA_WRITE);
    f_lseek(&file, f_size(&file));  // 定位到文件末尾
    f_write(&file, write_buffer, write_index, &bw);
    f_close(&file);

    write_index = 0;
}

void append_to_write_buffer(char *line) {
    uint32_t len = strlen(line);
    if (write_index + len >= WRITE_BUFFER_SIZE) {
        flush_buffer_to_sd();
    }
    memcpy(&write_buffer[write_index], line, len);
    write_index += len;
}

void save_data(float data) {
    power_buffer[power_buffer_index++] = data;
    if (power_buffer_index == POWER_BUF_LEN) {
        power_buffer_index = 0;
        
        char line[128];
        uint32_t timestamp = 0;
        int len = sprintf(line, "%u", timestamp);  // 时间戳
        for (int i = 0; i < POWER_BUF_LEN; i++) {
            len += sprintf(&line[len], ", %.2f", power_buffer[i]);  // 格式化每个功率值
        }
        line[len++] = '\r';
        line[len++] = '\n';
        line[len] = '\0';
        append_to_write_buffer(line);
    }
}

FRESULT f_read_line(FIL *fp, char *line, UINT max_len) {
    char ch;
    UINT br;
    UINT idx = 0;

    while (idx < max_len - 1) {
        FRESULT res = f_read(fp, &ch, 1, &br);
        if (res != FR_OK || br == 0) break;  // 读取出错或文件结束

        if (ch == '\n') break;              // 行结束
        if (ch == '\r') continue;           // 忽略\r（兼容Windows格式）

        line[idx++] = ch;
    }

    line[idx] = '\0';
    return FR_OK;
}

output_data result_data = {0};
output_data process_voltage_data(float voltage, float rpm) {
    result_data.rpm = rpm;
    result_data.torque = calculate_torque(voltage);
    result_data.power = calculate_power(result_data.torque, rpm);// calculate_v(voltage);

#ifdef SAVE_DATA_TO_SD
    save_data(data.power);
#endif

    return result_data;
}

last_average_value avg_value_table[3] = {0}; // 0: torque; 1: power; 2: rpm;
last_average_value avg_power_table = {0};

// 每秒调用一次
void sample_data(float data, uint8_t type) {
    if (type > 2) return;

    avg_value_table[type].data_sum += data;
    avg_value_table[type].data_cnt++;
}

float calc_avg(float *data, int len) {
	  if (len == 0) return 0;
    float sum = 0;
    for (int i = 0; i < len; ++i) sum += data[i];
    return sum / len;
}

static uint32_t minute_counter = 0;
static uint8_t is_running_26h = 0;

void every_minute_tick() {
    minute_counter++;
    for (uint32_t i = 0; i < 2; i++) {
        if (avg_value_table[i].data_cnt == 0) continue;

        last_average_value *avg = &avg_value_table[i];
        float avg_data = avg->data_sum / avg->data_cnt;
        avg->data_sum = 0;
        avg->data_cnt = 0;

        // 存入1分钟缓冲区
        avg->avg_1m[avg->idx_1m] = avg_data;
        avg->idx_1m = (avg->idx_1m + 1) % AVG1M_COUNT;


        // 每5分钟存入5分钟缓冲区
        if (minute_counter % 5 == 0) {
            avg->avg_5m[avg->idx_5m] = calc_avg(&(avg->avg_1m[(avg->idx_1m + AVG1M_COUNT - 5) % AVG1M_COUNT]), 5);
            avg->idx_5m = (avg->idx_5m + 1) % AVG5M_COUNT;
        }

        // 每10分钟存入10分钟缓冲区（过去7~26小时）
        if (minute_counter % 10 == 0) {
            avg->avg_10m[avg->idx_10m] = calc_avg(&avg->avg_1m[(avg->idx_1m + AVG1M_COUNT - 10) % AVG1M_COUNT], 10);
            avg->idx_10m = (avg->idx_10m + 1) % AVG10M_COUNT;
        }

        if (minute_counter >= 26 * 60) {
            minute_counter = 0; // 防止溢出
            is_running_26h = 1;
        }
    }

}

float get_avg_data_past_minutes(int minutes, uint8_t type) {
    if (minutes <= 0 || (minutes > minute_counter && is_running_26h == 0)) return 0.0f;
    if (type > 2) return -1.0f;
    float sum = 0.0f;
    int count = 0;
    last_average_value *avg = &avg_value_table[type];
    
    if (minutes <= 60) {
        // 最近1小时，用1分钟分辨率数据
        int points = minutes;
        for (int i = 0; i < points; ++i) {
            int index = (avg->idx_1m + AVG1M_COUNT - 1 - i + AVG1M_COUNT) % AVG1M_COUNT;
            sum += avg->avg_1m[index];
            count++;
        }
    } else if (minutes <= 360) {
        // 最近2~6小时，用5分钟分辨率数据
        int rem_1m = 60;  // 固定1小时用1分钟分辨率
        int rem_5m = (minutes - rem_1m) / 5;

        // 先取1分钟分辨率
        for (int i = 0; i < rem_1m; ++i) {
            int index = (avg->idx_1m + AVG1M_COUNT - 1 - i + AVG1M_COUNT) % AVG1M_COUNT;
            sum += avg->avg_1m[index];
            count++;
        }

        // 再取5分钟分辨率
        for (int i = 0; i < rem_5m; ++i) {
            int index = (avg->idx_5m + AVG5M_COUNT - 1 - i + AVG5M_COUNT) % AVG5M_COUNT;
            sum += avg->avg_5m[index];
            count++;
        }
    } else if (minutes <= 1560) {
        // 6~26小时：用10分钟分辨率
        int rem_1m = 60;
        int rem_5m = (360 - 60) / 5; // 固定300分钟用5分钟分辨率：60个点
        int rem_10m = (minutes - 360) / 10;

        // 1分钟分辨率部分
        for (int i = 0; i < rem_1m; ++i) {
            int index = (avg->idx_1m + AVG1M_COUNT - 1 - i + AVG1M_COUNT) % AVG1M_COUNT;
            sum += avg->avg_1m[index];
            count++;
        }

        // 5分钟分辨率部分
        for (int i = 0; i < rem_5m; ++i) {
            int index = (avg->idx_5m + AVG5M_COUNT - 1 - i + AVG5M_COUNT) % AVG5M_COUNT;
            sum += avg->avg_5m[index];
            count++;
        }

        // 10分钟分辨率部分
        for (int i = 0; i < rem_10m; ++i) {
            int index = (avg->idx_10m + AVG10M_COUNT - 1 - i + AVG10M_COUNT) % AVG10M_COUNT;
            sum += avg->avg_10m[index];
            count++;
        }
    } else {
        // 超过26小时
        return -1.0f; // 或者报错
    }

    return (count > 0) ? (sum / count) : 0.0f;
}

static uint16_t is_one_second_tick = 0;
static uint16_t is_one_minute_tick = 0;
void data_tick(){
    static uint32_t ticks = 0;
    ticks++;
    if (ticks % 1000 == 0) { // 1000ms
        is_one_second_tick = 1;
    }
    
    if (ticks == 60 * 1000) { // 1 min
        is_one_minute_tick = 1;
        ticks = 0;
    }
}

void cache_last_26h_data() {
    if (is_one_second_tick) {
        is_one_second_tick = 0;
        sample_data(result_data.torque, 0);
        sample_data(result_data.power, 1);
        sample_data(result_data.rpm, 2);
    }
    if (is_one_minute_tick) {
        is_one_minute_tick = 0;
        every_minute_tick();
    }
}
/*
// 每秒调用一次
void sample_power(float power) {
    power_sum += power;
    power_cnt++;
}

void every_minute_tick() {
    if (power_cnt == 0) return;

    float avg_power = power_sum / power_cnt;
    power_sum = 0;
    power_cnt = 0;

    // 存入1分钟缓冲区
    avg_power_table.avg_1m[avg_power_table.idx_1m] = avg_power;
    avg_power_table.idx_1m = (avg_power_table.idx_1m + 1) % AVG1M_COUNT;

    static int minute_counter = 0;
    minute_counter++;

    // 每5分钟存入5分钟缓冲区
    if (minute_counter % 5 == 0) {
        avg_power_table.avg_5m[avg_power_table.idx_5m] = calc_avg(&(avg_power_table.avg_1m[(avg_power_table.idx_1m + AVG1M_COUNT - 5) % AVG1M_COUNT]), 5);
        avg_power_table.idx_5m = (avg_power_table.idx_5m + 1) % AVG5M_COUNT;
    }

    // 每10分钟存入10分钟缓冲区（过去7~26小时）
    if (minute_counter % 10 == 0) {
        avg_power_table.avg_10m[avg_power_table.idx_10m] = calc_avg(&avg_power_table.avg_1m[(avg_power_table.idx_1m + AVG1M_COUNT - 10) % AVG1M_COUNT], 10);
        avg_power_table.idx_10m = (avg_power_table.idx_10m + 1) % AVG10M_COUNT;
    }

    if (minute_counter >= 26 * 60) {
        minute_counter = 0; // 防止溢出
    }
}

float get_avg_power_past_minutes(int minutes) {
    float sum = 0.0f;
    int count = 0;

    if (minutes <= 60) {
        // 最近1小时，用1分钟分辨率数据
        int points = minutes;
        for (int i = 0; i < points; ++i) {
            int index = (avg_power_table.idx_1m + AVG1M_COUNT - 1 - i + AVG1M_COUNT) % AVG1M_COUNT;
            sum += avg_power_table.avg_1m[index];
            count++;
        }
    } else if (minutes <= 360) {
        // 最近2~6小时，用5分钟分辨率数据
        int rem_1m = 60;  // 固定1小时用1分钟分辨率
        int rem_5m = (minutes - rem_1m) / 5;

        // 先取1分钟分辨率
        for (int i = 0; i < rem_1m; ++i) {
            int index = (avg_power_table.idx_1m + AVG1M_COUNT - 1 - i + AVG1M_COUNT) % AVG1M_COUNT;
            sum += avg_power_table.avg_1m[index];
            count++;
        }

        // 再取5分钟分辨率
        for (int i = 0; i < rem_5m; ++i) {
            int index = (avg_power_table.idx_5m + AVG5M_COUNT - 1 - i + AVG5M_COUNT) % AVG5M_COUNT;
            sum += avg_power_table.avg_5m[index];
            count++;
        }
    } else if (minutes <= 1560) {
        // 6~26小时：用10分钟分辨率
        int rem_1m = 60;
        int rem_5m = (360 - 60) / 5; // 固定300分钟用5分钟分辨率：60个点
        int rem_10m = (minutes - 360) / 10;

        // 1分钟分辨率部分
        for (int i = 0; i < rem_1m; ++i) {
            int index = (avg_power_table.idx_1m + AVG1M_COUNT - 1 - i + AVG1M_COUNT) % AVG1M_COUNT;
            sum += avg_power_table.avg_1m[index];
            count++;
        }

        // 5分钟分辨率部分
        for (int i = 0; i < rem_5m; ++i) {
            int index = (avg_power_table.idx_5m + AVG5M_COUNT - 1 - i + AVG5M_COUNT) % AVG5M_COUNT;
            sum += avg_power_table.avg_5m[index];
            count++;
        }

        // 10分钟分辨率部分
        for (int i = 0; i < rem_10m; ++i) {
            int index = (avg_power_table.idx_10m + AVG10M_COUNT - 1 - i + AVG10M_COUNT) % AVG10M_COUNT;
            sum += avg_power_table.avg_10m[index];
            count++;
        }
    } else {
        // 超过26小时
        return -1.0f; // 或者报错
    }

    return (count > 0) ? (sum / count) : 0.0f;
}
*/

