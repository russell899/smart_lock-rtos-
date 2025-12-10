#include "stm32f10x.h"  // Device header
#include "SG90.h"
#include "key.h"
#include "Delay.h"
#include "FreeRTOS.H"
#include "task.h"
#include "OLED.h"
#include "RC522.h"
#include "RC522_Ins.h"
#include "event_groups.h"
#include "Serial.h"
#include "usart2.h"
#include "ESP8266.h"
#include "AS608.h"
#include "spi.h"
#include <stdio.h>

extern uint8_t Card_Num[5]; //declear extern varable is not allow to have initiation value

/* define each task parameter, like priority, stacksize, and handler*/
//start task
#define START_TASK_PRIO   1
#define START_STK_SIZE    512
TaskHandle_t  StartTask_Handler;
void start_task(void* pvParameters);

//RC_TASK
#define RC522_TASK_PRIO    2
#define RC522_STK_SIZE     256
TaskHandle_t  RC522Task_Handler;
void RC522_task(void* pvParameters);

//AS608_TASK
#define AS608_TASK_PRIO    2
#define AS608_STK_SIZE     512
TaskHandle_t AS608_Task_Handler;
void AS608_task(void* pvParameters);

//ESP8266_Task
//#define ESP8266_TASK_PRIO   2
//#define ESP8266_STK_SIZE    512
//TaskHandle_t ESP8266_Task_Handler;
//void ESP8266_task(void* pvParameters);

//servo_Task
#define SERVO_TASK_PRIO      3
#define SERVO_STK_SIZE       256
TaskHandle_t SERVO_Task_Handler;
void SERVO_task(void* pvParameters);

//EventGroup
EventGroupHandle_t Event_Handler = NULL;
#define EVENT1   (0x01<<0)
#define EVENT2   (0x01<<1)
//#define EVENT3   (0x01<<2)

void Suspend_servo(void);
u8 err;
uint8_t flag;

int main(void)
{
	/*initialial func*/
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2); 
	//NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);
	SystemInit();
	Serial_Init();
	USART2_Init(57600);
	//printf("RC522 task successfully created\r\n");
//	ESP8266_Init();
	TIM3_CH3_PWM_Init(20000,72);
	set_Angle(0);
  MYSPI_Init();
	//OLED_Init();
	RC522_Init();
	AS608_Init();
  //Beep_Init();
//	ESP8266_StaTcpClient();
	AS608_add_fingerprint();
	
	//create the start task
	xTaskCreate( (TaskFunction_t) start_task,           // 函数指针, 任务函数
                (const char *) "start_task",          // 任务的名字
                (uint16_t    )START_STK_SIZE,         // 栈大小,单位为word,10表示40字节
                (void*       )NULL,                   // 调用任务函数时传入的参数
                (UBaseType_t) START_TASK_PRIO,        // 优先级
                (TaskHandle_t *)&StartTask_Handler);   // 任务句柄, 以后使用它来操作这个任务
	vTaskStartScheduler();
}

//start_task_function
void start_task(void* pvParameters)
{
	 taskENTER_CRITICAL();           //进入临界区
	 BaseType_t xReturn;
	
	 //create RC_522 task
		xReturn = xTaskCreate( (TaskFunction_t) RC522_task,         // 函数指针, 任务函数
                (const char *) "RC522_task",          // 任务的名字
                (uint16_t    )RC522_STK_SIZE,         // 栈大小,单位为word,10表示40字节
                (void*       )NULL,                   // 调用任务函数时传入的参数
                (UBaseType_t) RC522_TASK_PRIO,        // 优先级
                (TaskHandle_t *)&RC522Task_Handler);  // 任务句柄, 以后使用它来操作这个任务
	  if(xReturn == pdPASS)
		printf("RC522 task successfully created\r\n");
								
		//create AS608 task
		xReturn = xTaskCreate( (TaskFunction_t) AS608_task,         // 函数指针, 任务函数
                (const char *) "AS608_task",          // 任务的名字
                (uint16_t    )AS608_STK_SIZE,         // 栈大小,单位为word,10表示40字节
                (void*       )NULL,                   // 调用任务函数时传入的参数
                (UBaseType_t) AS608_TASK_PRIO,        // 优先级
                (TaskHandle_t *)&AS608_Task_Handler);  // 任务句柄, 以后使用它来操作这个任务
		if(xReturn == pdPASS)
		printf("AS608 task successfully created\r\n");
								
//		//create ESP8266 task
//		xReturn = xTaskCreate( (TaskFunction_t) ESP8266_task,         // 函数指针, 任务函数
//                (const char *) "ESP8266_task",          // 任务的名字
//                (uint16_t    )ESP8266_STK_SIZE,         // 栈大小,单位为word,10表示40字节
//                (void*       )NULL,                   // 调用任务函数时传入的参数
//                (UBaseType_t) ESP8266_TASK_PRIO,        // 优先级
//                (TaskHandle_t *)&ESP8266_Task_Handler);  // 任务句柄, 以后使用它来操作这个任务
//	  if(xReturn == pdPASS)
//		printf("ESP8266 task successfully created\r\n");
								
		//servo task
		xReturn = xTaskCreate( (TaskFunction_t) SERVO_task,         // 函数指针, 任务函数
                (const char *) "SERVO_task",          // 任务的名字
                (uint16_t    )SERVO_STK_SIZE,         // 栈大小,单位为word,10表示40字节
                (void*       )NULL,                   // 调用任务函数时传入的参数
                (UBaseType_t) SERVO_TASK_PRIO,        // 优先级
                (TaskHandle_t *)&SERVO_Task_Handler);  // 任务句柄, 以后使用它来操作这个任务
		if(xReturn == pdPASS)
		printf("Servo task successfully created\r\n");
								
		Event_Handler = xEventGroupCreate();
		if(NULL!=Event_Handler)
		printf("EventGroupHandler successfully created\r\n");
		
		vTaskDelete(NULL);
		taskEXIT_CRITICAL();
}
		
		
void RC522_task(void* pvParameters)
{
		while(1)
		{
			//if the card is correct
			printf("开始验证卡\r\n");
			if(shibieka() == 1)
			{
				 printf("successfully indentify the card \r\n");
				 xEventGroupSetBits(Event_Handler,EVENT1);
			}
			else 
			{
				err++;
				 printf("failed identify the card num\r\n");
				Suspend_servo();
			}
		  vTaskDelay(100);
		}
}
	
void AS608_task(void* pvParameters)
{
   while(1)
	 {
		 if(CheckFingerPrint() == 1)
		 {
			  printf("successfully identify the fingerprint\r\n");
			 xEventGroupSetBits(Event_Handler,EVENT2);
		 }
		 else
		 {
			  err++;
				printf("failed identify the fingerprint\r\n");
				Suspend_servo();
		 }
		   vTaskDelay(100);
		}
}

//void ESP8266_task(void* pvParameters)
//{
//	 while(1)
//	 {
//		 switch(flag)
//		 {
//			  case 'a': xEventGroupSetBits(Event_Handler,EVENT3);
//			  printf("successfully run instrcution\r\n");
//			  break;
//		 }
//		 vTaskDelay(100);
//		}
//}

void SERVO_task(void* pvParameters)
{
	 volatile EventBits_t r_event;
	 while(1)
	 {
		  r_event = xEventGroupWaitBits(Event_Handler,EVENT1|EVENT2,pdTRUE,pdFALSE,portMAX_DELAY);
		  
		  if((r_event&EVENT1) || (r_event&EVENT2))
			{
				 printf("open servo\r\n");
				 set_Angle(180);
				 Delay_ms(1000);
				 //vTaskDelay(pdMS_TO_TICKS(800));
				 set_Angle(0);
				 Delay_ms(1000);
				//vTaskDelay(pdMS_TO_TICKS(800));
				 err = 0;
			}
			 vTaskDelay(100);
		}
}

void Suspend_servo(void)
{
	printf("ERRO:%d",err);
	if(err == 3)
	{
		vTaskSuspend(SERVO_Task_Handler);
    TIM_Cmd(TIM3, DISABLE);
		printf("servo task suspend\r\n");
	}
}
