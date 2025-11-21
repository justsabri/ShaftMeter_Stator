
#include "bsp_ds3231.h"
#include "bsp_systick.h"

void I2C_GPIO_Config(void)  
{  
    GPIO_InitTypeDef  GPIO_InitStructure;   
           
    RCC_APB2PeriphClockCmd(IIC_DS3231_RCC_CLOCK ,ENABLE);  
           
    //初始化SCL管脚  
    GPIO_InitStructure.GPIO_Pin =  IIC_DS3231_SCL;  
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;  
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;    
    GPIO_Init(IIC_DS3231_GPIO_PORT, &GPIO_InitStructure);  
           
    //初始化SDA管脚  
    GPIO_InitStructure.GPIO_Pin =  IIC_DS3231_SDA;  
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;  
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;  
    GPIO_Init(IIC_DS3231_GPIO_PORT, &GPIO_InitStructure);  
} 

/**************************************************************************  
 * 函数名: void I2C_delay(void) 
 * 描述  : 短暂延时 
 * 输入  : 无 
 * 输出  : 无 
 * 说明  : 内部定义的i可以优化速度，经测试最低到5还能写入 
***************************************************************************/  
static void I2C_delay(void)  
{     
    u8 i=5;   
    while(i)   
    {   
        i--;   
    }   
} 


/************************************************************************** 
 * 函数名: void I2C_Start(void)
 * 描述  : 起始信号 
 * 输入  : 无 
 * 输出  : 无 
 * 说明  :  
***************************************************************************/
void I2C_Start(void)
{
	SCL_H;	I2C_delay();
	SDA_H;	I2C_delay();
	SDA_L;	I2C_delay();
	SCL_L;	I2C_delay();
}


/************************************************************************** 
 * 函数名: I2C_Stop(void)
 * 描述  : 终止信号 
 * 输入  : 无 
 * 输出  : 无 
 * 说明  :  
***************************************************************************/
void I2C_Stop(void)
{
	SDA_L;	I2C_delay();
	SCL_H;	I2C_delay();
	SDA_H;	I2C_delay();
}


/************************************************************************** 
 * 函数名: void I2C_Ack(void) 
 * 描述  : 应答信号 
 * 输入  : 无 
 * 输出  : 无 
 * 说明  :  
***************************************************************************/ 
void I2C_Ack(void)  
{     
    SCL_L;  I2C_delay();  
    SDA_L;  I2C_delay();  
    SCL_H;  I2C_delay();  
    SCL_L;  I2C_delay();  
} 


/**************************************************************************
 * 函数名: void I2C_NoAck(void) 
 * 描述  : 无应答信号 
 * 输入  : 无 
 * 输出  : 无 
 * 说明  :  
***************************************************************************/
void I2C_NoAck(void)  
{     
    SCL_L;  I2C_delay();  
    SDA_H;  I2C_delay();  
    SCL_H;  I2C_delay();  
    SCL_L;  I2C_delay();  
}  


/**************************************************************************
 * 函数名: u8 I2C_WaitAck(void)
 * 描述  : 等待应答信号 
 * 输入  : 无 
 * 输出  : TRUE : 有应答 
           FALSE : 无应答 
 * 说明  :  
***************************************************************************/
u8 I2C_WaitAck(void)     
{  
	u8 ucErrTime=0;
    SCL_L;  I2C_delay();  
    SDA_H;  I2C_delay();  
    SCL_H;  I2C_delay();  
    while(SDA_read)  
    {  
        ucErrTime++;
		if(ucErrTime>250)
		{
			I2C_Stop();
			return 0;
		}
    }  
    SCL_L;  
    return 1;  
}  


/**************************************************************************  
 * 函数名: void I2C_SendByte(u8 SendByte)  
 * 描述  : 发送一个字节 
 * 输入  : SendByte : 字节数据 
 * 输出  : 无 
 * 说明  : 数据从高位到低位 
***************************************************************************/
void I2C_SendByte(u8 SendByte)   
{  
    u8 i=8;  
    while(i--)  
    {  
        SCL_L;  
        I2C_delay();
		
        if(SendByte & 0x80)  
            SDA_H;    
        else  
            SDA_L;     
        SendByte<<=1;  
        I2C_delay(); 
		
        SCL_H;  
        I2C_delay();  
    }  
    SCL_L;  
} 


/************************************************************************** 
 * 函数名: u8 I2C_ReceiveByte(void)  
 * 描述  : 读取一个字节 
 * 输入  : 无  
 * 输出  : 字节数据 
 * 说明  : ReceiveByte : 数据从高位到低位 
***************************************************************************/ 
u8 I2C_ReceiveByte(void)    
{   
    u8 i=8;  
    u8 ReceiveByte=0;  
           
    SDA_H;                
    while(i--)  
    {  
        ReceiveByte<<=1;        
        SCL_L;  
        I2C_delay();  
        SCL_H;
        I2C_delay();      
        if(SDA_read)  
        {  
            ReceiveByte|=0x01;  
        }  
    }  
    SCL_L;  
    return ReceiveByte;  
}

void delay_ms(u16 nms) {
    uint32_t dest = GetSysTickMs() + nms;
    while(GetSysTickMs() < dest);  // 后续需要考虑systick溢出的情况
}

Calendar_OBJ calendar;

#define DS3231_WriteAddress		0xD0   
#define DS3231_ReadAddress		0xD1
//bcd转hex
u8 BCD2HEX(u8 val)
{
    u8 i;
    i= val&0x0f;
    val >>= 4;
    val &= 0x0f;
    val *= 10;
    i += val;
    
    return i;
}


u16 B_BCD(u8 val)
{
	u8 i,j,k;
	i=val/10;
	j=val%10;
	k=j+(i<<4);
	return k;
}


void DS3231_WR_Byte(u8 addr,u8 bytedata)
{
	I2C_Start();
	I2C_SendByte(DS3231_WriteAddress);
	I2C_WaitAck();
	I2C_SendByte(addr);
	I2C_WaitAck();
	I2C_SendByte(bytedata);
	I2C_WaitAck();
	I2C_Stop();
}	


u8 DS3231_RD_Byte(u8 addr)
{
	u8 Dat=0;
  
	I2C_Start();
	I2C_SendByte(DS3231_WriteAddress);
	I2C_WaitAck();
	I2C_SendByte(addr);
	I2C_WaitAck();
	I2C_Start();
	I2C_SendByte(DS3231_ReadAddress);
	I2C_WaitAck();
	Dat=I2C_ReceiveByte();
	I2C_Stop();
	
	return Dat;
} 

//ds3231初始化函数
void DS3231_Init(void)
{
	I2C_GPIO_Config();
	DS3231_WR_Byte(0x0e,0);
	delay_ms(2); 
    DS3231_WR_Byte(0x0f,0x0);
	delay_ms(2); 
}

//DS3231初始化设置函数（ 年 月 日 时 分 秒 周）
void Set_DS3231_Time(u8 yea,u8 mon,u8 da,u8 hou,u8 min,u8 sec,u8 week)
{
	u8 temp=0;
  
	temp=B_BCD(yea);
	DS3231_WR_Byte(0x06,temp);  
	temp=B_BCD(mon);
	DS3231_WR_Byte(0x05,temp);  
	temp=B_BCD(da);
	DS3231_WR_Byte(0x04,temp); 
	temp=B_BCD(hou);
	DS3231_WR_Byte(0x02,temp); 
	temp=B_BCD(min);
	DS3231_WR_Byte(0x01,temp);  
	temp=B_BCD(sec);
	DS3231_WR_Byte(0x00,temp);
	temp=B_BCD(week);
	DS3231_WR_Byte(0x03,temp);
}

void Get_DS3231_Time(void)
{
	calendar.w_year=DS3231_RD_Byte(0x06);  
	calendar.w_year=BCD2HEX(calendar.w_year);

	calendar.w_month=DS3231_RD_Byte(0x05); 
	calendar.w_month=BCD2HEX(calendar.w_month);

	calendar.w_date=DS3231_RD_Byte(0x04);  
	calendar.w_date=BCD2HEX(calendar.w_date);
	 
	calendar.hour=DS3231_RD_Byte(0x02); 
	calendar.hour&=0x3f;                   
	calendar.hour=BCD2HEX(calendar.hour);

	calendar.min=DS3231_RD_Byte(0x01);
	calendar.min=BCD2HEX(calendar.min);

	calendar.sec=DS3231_RD_Byte(0x00);
	calendar.sec=BCD2HEX(calendar.sec);
	
	calendar.week=DS3231_RD_Byte(0x03);
	calendar.week=BCD2HEX(calendar.week);
	
	DS3231_WR_Byte(0x0e,0x20);
	calendar.temper_H=DS3231_RD_Byte(0x11);
	calendar.temper_L=(DS3231_RD_Byte(0x12)>>6)*25;
}

