#include "stm32f10x.h"                  // Device header
#include "SG90.h"

/*
 *==============================================================================
 * 函数名称：TIM3_CH3_PWM_Init
 * 函数功能：初始化定时器3的PWM通道3 (PB0)
 * 输入参数：period：自动重装载值；prescaler：预分频系数
 * 返回值：无
 * 备  注：无
 *==============================================================================
 */
void TIM3_CH3_PWM_Init(u16 period, u16 prescaler)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
    TIM_OCInitTypeDef TIM_OCInitStructure;
    GPIO_InitTypeDef GPIO_InitStructure;

    // 开启时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);

    // 配置 PB0 为复用推挽输出
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    // 定时器基本配置
    TIM_TimeBaseInitStructure.TIM_Period = period - 1;     
    TIM_TimeBaseInitStructure.TIM_Prescaler = prescaler - 1;
    TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM3, &TIM_TimeBaseInitStructure);

    // 配置 PWM 模式
    TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;

    // 初始占空比：500us（对应 0°）
    TIM_OCInitStructure.TIM_Pulse = 500;   
    TIM_OC3Init(TIM3, &TIM_OCInitStructure);

    TIM_OC3PreloadConfig(TIM3, TIM_OCPreload_Enable);
    TIM_ARRPreloadConfig(TIM3, ENABLE);

    TIM_Cmd(TIM3, ENABLE);
}

/* 设定角度值 */
void set_Angle(float angle)
{
    int servo_temp;

    if (angle > 180)
        angle = 180;
    else if (angle < 0)
        angle = 0;

    // 0°: 500us, 180°: 2500us
    servo_temp = (angle / 180.0f) * 2000 + 500;

    // 控制高电平时间，控制 sg90 舵机旋转角度 (CH3 → PB0)
    TIM_SetCompare3(TIM3, servo_temp);
}