#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "Serial.h"
#include <stdbool.h>
#include <string.h>

#define maxlen 1024

#define pSSID      "iPhone 111" //热点名称
#define pPassWord  "mnkj2&89" 
extern uint8_t flag;

char ESP8266_RX_Data[maxlen] = {0};//存放在sram中，1k等于1024个字节
uint8_t CheckFinish = 0;
int i  = 0; //表示进入中断次数

//初始化esp8266（usart3)
void ESP8266_Init(void)
{
		//开启时钟
		RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB,ENABLE);
	  RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3,ENABLE);
	
	  //GPIO初始化
		GPIO_InitTypeDef GPIO_InitStruct;
	  GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;
	  GPIO_InitStruct.GPIO_Pin = GPIO_Pin_10;
	  GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
	  GPIO_Init(GPIOB,&GPIO_InitStruct);
	
	  GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IPU;
	  GPIO_InitStruct.GPIO_Pin = GPIO_Pin_11;
	  GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
	  GPIO_Init(GPIOB,&GPIO_InitStruct);
	
	 //usart3初始化
	 USART_InitTypeDef USART_InitStruct;
	 USART_InitStruct.USART_BaudRate = 115200;
	 USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	 USART_InitStruct.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
	 USART_InitStruct.USART_Parity = USART_Parity_No;
	 USART_InitStruct.USART_StopBits = USART_StopBits_1;
	 USART_InitStruct.USART_WordLength = USART_WordLength_8b;
	 USART_Init(USART3,&USART_InitStruct);
	 
	 //中断配置输出
	 USART_ITConfig(USART3,USART_IT_RXNE,ENABLE);
	 USART_ITConfig(USART3,USART_IT_IDLE,ENABLE);//串口空闲了一段时间，说明一大帧数据接收结束
	 
	  //设置NVIC中断
	  NVIC_InitTypeDef NVIC_InitStructure; 
		NVIC_PriorityGroupConfig (NVIC_PriorityGroup_2);
		NVIC_InitStructure.NVIC_IRQChannel = USART3_IRQn;	 
		NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
		NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
		NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
		NVIC_Init(&NVIC_InitStructure);
		
		//使能usart
		USART_Cmd(USART3, ENABLE);
	}
   	 
	
void USART3_IRQHandler(void)
{
    uint8_t data;
    volatile uint32_t temp;

    // RXNE：每收到一个字节就触发
    if (USART_GetITStatus(USART3, USART_IT_RXNE) == SET)
    {
        data = (uint8_t)USART_ReceiveData(USART3);
        if (i < maxlen - 1)
        {
            ESP8266_RX_Data[i++] = data;
        }
        flag = data;  // 用于控制灯的指令识别
    }

    // IDLE：一帧数据后静默一段时间，说明发送完毕
    if (USART_GetITStatus(USART3, USART_IT_IDLE) == SET)
    {
        // 清除 IDLE 中断标志，必须的步骤
        temp = USART3->SR;
        temp = USART3->DR;

        CheckFinish = 1;  // 表示一帧接收完毕
   }
}


void Usart3_SendByte(uint8_t Byte)
{
	USART_SendData(USART3, Byte);
	while (USART_GetFlagStatus(USART3, USART_FLAG_TXE) == RESET);
}

void Usart3_SendArray(uint8_t *Array, uint16_t Length)
{
	uint16_t i;
	for (i = 0; i < Length; i ++)
	{
		Usart3_SendByte(Array[i]);
	}
}


/*    功能：用于发送esp8266命令
			参数：1.发送的命令 
						2.发送命令的响应1 
						3.发送命令的响应2
						4.发送命令后的等待时间
			 返回值：返回值为1，发送命令成功
							 返回值为0，发送命令失败
*/
bool ESP8266cmd_Send(char* cmd,char* reply1,char* reply2,u32 waittime)
{
	  bool val = false;
	 
	  //初始化数据,清空缓冲区
	  memset(ESP8266_RX_Data, 0, sizeof(ESP8266_RX_Data));
		CheckFinish = 0;
		i = 0;
	 
	 uint16_t length = strlen(cmd);
	 Usart3_SendArray((uint8_t*)cmd,length);
	 Usart3_SendArray((uint8_t*)"\r\n", 2);  // 添加回车换行,at指令需要
	 
   //不直接用延时，只要checkfinsh或者time>waittime立刻跳出循环，节省时间	
	 uint32_t time = 0;
	 while(CheckFinish == 0 && time<waittime)
	 {
			 Delay_ms(100);
			 time+=100;
	 }
	 
	  ESP8266_RX_Data[i] = '\0'; //补齐结束位
	 
	   // 没有需要匹配的回复
    if ((reply1 == NULL || *reply1 == 0) && (reply2 == NULL || *reply2 == 0))
    {
        val = true;
    }
    else if ((reply1 != NULL && *reply1 != 0) && (reply2 != NULL && *reply2 != 0))
    {
        val = (strstr(ESP8266_RX_Data, reply1) != NULL) || (strstr(ESP8266_RX_Data, reply2) != NULL);
    }
    else if (reply1 != NULL && *reply1 != 0)
    {
        val = (strstr(ESP8266_RX_Data, reply1) != NULL);
    }
    else if (reply2 != NULL && *reply2 != 0)
    {
        val = (strstr(ESP8266_RX_Data, reply2) != NULL);
    }
	  if(val == true)
		printf("收到数据：%s\r\n", ESP8266_RX_Data);
	  //初始化数据
		CheckFinish = 0;
		i = 0;
	 return val;
 }

//打印ip地址
 void Get_ip_address(void)
 {
			// 提取并打印 IP 地址
			char *ip_start = strstr(ESP8266_RX_Data, "+CIFSR:STAIP,\"");
			if (ip_start)
			{
					ip_start += strlen("+CIFSR:STAIP,\"");
					char ip[20] = {0};
					int j = 0;
					while (*ip_start != '"' && *ip_start != '\0' && j < sizeof(ip) - 1)
					{
							ip[j++] = *ip_start++;
					}
					ip[j] = '\0';
					printf("ESP8266 Local IP: %s\r\n", ip);
			}
			else
			{
					printf("Failed to get IP address!\r\n");
			}
}

//ESP8266开启透传模式
void ESP8266_StaTcpClient(void)
{
	 //初始化数据,清空缓冲区
	  memset(ESP8266_RX_Data, 0, sizeof(ESP8266_RX_Data));
	
	 // GPIO_SetBits (GPIOA, GPIO_Pin_5);
	
	printf("\r\nStarting to configure ESP8266....\r\n");
	
	//测试esp8266模块,等待测试成功
	while(!ESP8266cmd_Send("AT","OK",0,1000));
	
	//配置wifi模式，station模式,esp8266连入别人wifi
  ESP8266cmd_Send("AT+CWMODE=1", "OK", "no change",2500);
	
	//连接wifi
	char cmd[100];
  sprintf (cmd,"AT+CWJAP=\"%s\",\"%s\"",pSSID,pPassWord );// '\'是转义字符
  while(!ESP8266cmd_Send(cmd, "OK", NULL, 5000));
	
	//查询本地IP地址
	ESP8266cmd_Send("AT+CIFSR","OK",0,1000);
	Get_ip_address();
	
	//建立tcp多链接
	ESP8266cmd_Send("AT+CIPMUX=1","OK",0,1000);
	
	//建立tcp服务器
	ESP8266cmd_Send("AT+CIPSERVER=1,8288","OK",0,1000);
	
	printf("\r\n Finish the configuration of ESP8266\r\n");

}
