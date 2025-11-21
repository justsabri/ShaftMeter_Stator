#ifndef __BSP_DS3231_H
#define __BSP_DS3231_H

#include "stm32f10x.h"

#define IIC_DS3231_SCL          GPIO_Pin_6
#define IIC_DS3231_SDA          GPIO_Pin_7
#define IIC_DS3231_GPIO_PORT    GPIOB
#define IIC_DS3231_RCC_CLOCK    RCC_APB2Periph_GPIOB

#define SCL_H         IIC_DS3231_GPIO_PORT->BSRR = IIC_DS3231_SCL  
#define SCL_L         IIC_DS3231_GPIO_PORT->BRR  = IIC_DS3231_SCL   
         
#define SDA_H         IIC_DS3231_GPIO_PORT->BSRR = IIC_DS3231_SDA  
#define SDA_L         IIC_DS3231_GPIO_PORT->BRR  = IIC_DS3231_SDA  
      
#define SCL_read      IIC_DS3231_GPIO_PORT->IDR  & IIC_DS3231_SCL  
#define SDA_read      IIC_DS3231_GPIO_PORT->IDR  & IIC_DS3231_SDA

typedef struct 
{
	u8	hour;
	u8	min;
	u8	sec;			
	u32 w_year;
	u8  w_month;
	u8  w_date;
	u8  week;		
	u8	temper_H;
	u8	temper_L;
}Calendar_OBJ;

void DS3231_Init(void);
void Get_DS3231_Time(void);      
//u8 RTC_Get_Week(u16 year,u8 month,u8 day);
void Set_DS3231_Time(u8 syear,u8 smon,u8 sday,u8 hour,u8 min,u8 sec,u8 week);//…Ë÷√ ±º‰

#endif

