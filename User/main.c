/**
  ******************************************************************************
  * @file    Project/STM32F10x_StdPeriph_Template/main.c 
  * @author  MCD Application Team
  * @version V3.5.0
  * @date    08-April-2011
  * @brief   Main program body
  ******************************************************************************
  * @attention
  *
  * THE PRESENT FIRMWARE WHICH IS FOR GUIDANCE ONLY AIMS AT PROVIDING CUSTOMERS
  * WITH CODING INFORMATION REGARDING THEIR PRODUCTS IN ORDER FOR THEM TO SAVE
  * TIME. AS A RESULT, STMICROELECTRONICS SHALL NOT BE HELD LIABLE FOR ANY
  * DIRECT, INDIRECT OR CONSEQUENTIAL DAMAGES WITH RESPECT TO ANY CLAIMS ARISING
  * FROM THE CONTENT OF SUCH FIRMWARE AND/OR THE USE MADE BY CUSTOMERS OF THE
  * CODING INFORMATION CONTAINED HEREIN IN CONNECTION WITH THEIR PRODUCTS.
  *
  * <h2><center>&copy; COPYRIGHT 2011 STMicroelectronics</center></h2>
  ******************************************************************************
  */  

/* Includes ------------------------------------------------------------------*/
#include "stm32f10x.h"
#include <stdio.h>
#include "bsp_usart_485.h"
#include "communication_protocol.h"
#include "bsp_rpm.h"
#include "ff.h"
#include "bsp_key.h"
#include "hw_config.h" 
#include "usb_lib.h"
#include "usb_pwr.h"
#include "bsp_watchdog.h"
#include "bsp_adc1.h"

/**
  ******************************************************************************
  *                              定义变量
  ******************************************************************************
  */
FATFS fs;													/* FatFs文件系统对象 */
FIL fnew;													/* 文件对象 */
FRESULT res_sd;                /* 文件操作结果 */
UINT fnum;            					  /* 文件成功读写数量 */
BYTE ReadBuffer[1024]={0};        /* 读缓冲区 */
BYTE WriteBuffer[] =              /* 写缓冲区*/
"欢迎使用野火STM32 开发板 今天是个好日子，新建文件系统测试文件\r\n";
BYTE workbuf[512];  // 分配 512 字节工作缓冲区

/* Private functions ---------------------------------------------------------*/

void USART3_Init(uint32_t baudrate);
void USART3_SendByte(uint8_t data);

void USB_MSC_Configuration(void)
{
    Set_System();
    Set_USBClock();
    USB_Interrupts_Config();
    USB_Init();
}

void Fatfs_Init() {
    //在外部SD卡挂载文件系统，文件系统挂载时会对SDIO设备初始化
	res_sd = f_mount(&fs,"1:",1);
	printf("f_mount success");
/*----------------------- 格式化测试 ---------------------------*/  
	/* 如果没有文件系统就格式化创建创建文件系统 */
	if(res_sd == FR_NO_FILESYSTEM)
	{
		printf("》SD卡还没有文件系统，即将进行格式化...\r\n");
    /* 格式化 */
        MKFS_PARM opt = {
            .fmt = FM_FAT32,         // 明确指定 FAT32
            .n_fat = 1,
            .align = 0,
            .n_root = 0,
            .au_size = 0             // 自动分配单元
        };
		res_sd=f_mkfs("1:", &opt, workbuf, sizeof(workbuf));							
		
		if(res_sd == FR_OK)
		{
			printf("》SD卡已成功格式化文件系统。\r\n");
      /* 格式化后，先取消挂载 */
			res_sd = f_mount(NULL,"1:",1);			
      /* 重新挂载	*/			
			res_sd = f_mount(&fs,"1:",1);
		}
		else
		{
			printf("《《格式化失败。》》\r\n");
			while(1);
		}
	}
  else if(res_sd!=FR_OK)
  {
    printf("！！SD卡挂载文件系统失败。(%d)\r\n",res_sd);
    printf("！！可能原因：SD卡初始化不成功。\r\n");
		while(1);
  }
  else
  {
    printf("》文件系统挂载成功，可以进行读写测试\r\n");
  }
  
/*----------------------- 文件系统测试：写测试 -----------------------------*/
	/* 打开文件，如果文件不存在则创建它 */
	printf("\r\n****** 即将进行文件写入测试... ******\r\n");	
	res_sd = f_open(&fnew, "1:FatFs读写测试文件.txt",FA_CREATE_ALWAYS | FA_WRITE );
	if ( res_sd == FR_OK )
	{
		printf("》打开/创建FatFs读写测试文件.txt文件成功，向文件写入数据。\r\n");
    /* 将指定存储区内容写入到文件内 */
		res_sd=f_write(&fnew,WriteBuffer,sizeof(WriteBuffer),&fnum);
    if(res_sd==FR_OK)
    {
      printf("》文件写入成功，写入字节数据：%d\n",fnum);
      printf("》向文件写入的数据为：\r\n%s\r\n",WriteBuffer);
    }
    else
    {
      printf("！！文件写入失败：(%d)\n",res_sd);
    }    
		/* 不再读写，关闭文件 */
    f_close(&fnew);
	}
	else
	{	
		printf("！！打开/创建文件失败。\r\n");
	}
	
/*------------------- 文件系统测试：读测试 ------------------------------------*/
	printf("****** 即将进行文件读取测试... ******\r\n");
	res_sd = f_open(&fnew, "1:FatFs读写测试文件.txt", FA_OPEN_EXISTING | FA_READ); 	 
	if(res_sd == FR_OK)
	{
		printf("》打开文件成功。\r\n");
		res_sd = f_read(&fnew, ReadBuffer, sizeof(ReadBuffer), &fnum); 
    if(res_sd==FR_OK)
    {
      printf("》文件读取成功,读到字节数据：%d\r\n",fnum);
      printf("》读取得的文件数据为：\r\n%s \r\n", ReadBuffer);	
    }
    else
    {
      printf("！！文件读取失败：(%d)\n",res_sd);
    }		
	}
	else
	{
		printf("！！打开文件失败。\r\n");
	}
	/* 不再读写，关闭文件 */
	f_close(&fnew);	
  
	/* 不再使用文件系统，取消挂载文件系统 */
//	f_mount(NULL,"1:",1);
}

#define SOFT_DELAY() Delay(0xFFFFF);

void IWDG_ResetCounterRecord(void) {
   if (RCC_GetFlagStatus(RCC_FLAG_IWDGRST) != RESET) {
       // IWDG ????
       uint16_t count = BKP_ReadBackupRegister(BKP_DR1);
       count++;
       BKP_WriteBackupRegister(BKP_DR1, count);
			 printf("watchdog count %d", count);
			 // ??????,??????
			 RCC_ClearFlag();
	 }
}

uint16_t IWDG_GetResetCount(void) {
   return BKP_ReadBackupRegister(BKP_DR1);
}

/**
  * @brief  Main program.
  * @param  None
  * @retval None
  */
int main(void)
{
//    SystemInit();
    /* Add your application code here
     */
    USART3_Init(115200);
    printf("11\n");
    Protocol_Init();
    
    Rpm_Tim_Init();
		ADC1_Init_LowPower();
    printf("11STM32 printf test.\n");
    SOFT_DELAY();
    set_sampling_frequency(NULL);
    printf("\r\n****** 这是一个SD卡 文件系统实验 ******\r\n");
	
	  IWDG_Config(10000); // 10s
		IWDG_ResetCounterRecord();
		printf("count %d\n", IWDG_GetResetCount());
//    SOFT_DELAY();
    
//    USB_MSC_Configuration();
    
    
//    temp_send24gdata();
//  /* Infinite loop */
    while (1)
    {
        data_transaction();
//        getRpm();
				 // wei gou
        IWDG_ReloadCounter();
				// printf("board v %f\n", ADC1_ReadVoltage());

    }
}

// USART3 初始化函数
void USART3_Init(uint32_t baudrate) {

    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;

    // 开启 USART3 和 GPIOA 时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE);

    // 配置 TX 引脚
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP; // 复用推挽
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    // 配置 RX 引脚
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING; // 浮空输入
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    // re
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_12;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    // 配置 USART3
    USART_InitStructure.USART_BaudRate = baudrate;                      // 波特率
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;         // 数据位 8
    USART_InitStructure.USART_StopBits = USART_StopBits_1;              // 停止位 1
    USART_InitStructure.USART_Parity = USART_Parity_No;                 // 无校验位
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;     // 开启接收和发送
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None; // 无硬件流控
    USART_Init(USART3, &USART_InitStructure);

    // 启用 USART3
    USART_Cmd(USART3, ENABLE);
    
    // 控制485芯片进入接收模式
    GPIO_ResetBits(GPIOB, GPIO_Pin_12);
}

// USART3 发送单字节函数
void USART3_SendByte(uint8_t data) {
    while (USART_GetFlagStatus(USART3, USART_FLAG_TXE) == RESET); // 等待发送缓冲区为空
    USART_SendData(USART3, data); // 发送数据
}

// 重定向标准输出流到 USART1
int fputc(int ch, FILE *f) {
    // 调试输出，查看是否进入 fputc
    GPIO_SetBits(GPIOB, GPIO_Pin_12); // 发送模式
    USART3_SendByte((uint8_t)ch);    // 发送数据
    while (USART_GetFlagStatus(USART3, USART_FLAG_TC) == RESET); // 等待发送完成
    GPIO_ResetBits(GPIOB, GPIO_Pin_12); // 接收模式
    return ch;
}

// 如果使用 newlib，需实现 _write 函数
int _write(int fd, char *ptr, int len) {
    GPIO_SetBits(GPIOB, GPIO_Pin_12); // 发送模式
    for (int i = 0; i < len; i++) {
        USART3_SendByte(ptr[i]);
    }
    while (USART_GetFlagStatus(USART3, USART_FLAG_TC) == RESET); // 等待发送完成
    GPIO_ResetBits(GPIOB, GPIO_Pin_12); // 接收模式
    return len;
}
/******************* (C) COPYRIGHT 2011 STMicroelectronics *****END OF FILE****/
