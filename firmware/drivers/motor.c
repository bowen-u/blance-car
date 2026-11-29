#include "motor.h"

#define MOTOR_PWM_MAX 99

static int16_t Motor_Limit(int16_t value)
{
    if (value > MOTOR_PWM_MAX)
    {
        return MOTOR_PWM_MAX;
    }
    if (value < -MOTOR_PWM_MAX)
    {
        return -MOTOR_PWM_MAX;
    }
    return value;
	}//将电机的值限制即软件限幅

static uint16_t Motor_Abs(int16_t value)
{
    return (uint16_t)((value < 0) ? -value : value);
}//将pwm的值取绝对值，pwm占空比只能是正数

void Motor_Init(void)//配置pwm输出和编码器读取电机转速
{
    GPIO_InitTypeDef GPIO_InitStruct;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStruct;
    TIM_OCInitTypeDef TIM_OCInitStruct;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB |
                           RCC_APB2Periph_TIM1, ENABLE);

    /* PA8/PA9: TIM1 CH1/CH2 PWM */
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_8 | GPIO_Pin_9;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStruct);

    /* PB12~PB15: direction, PB5: STBY */
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_5 | GPIO_Pin_12 | GPIO_Pin_13 |
                               GPIO_Pin_14 | GPIO_Pin_15;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStruct);

    TIM_TimeBaseStruct.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStruct.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseStruct.TIM_Period = 99;
    TIM_TimeBaseStruct.TIM_Prescaler = 35;   /* 72MHz / 36 / 100 = 20kHz 超出人耳的频率范围*/
    TIM_TimeBaseStruct.TIM_RepetitionCounter = 0;
    TIM_TimeBaseInit(TIM1, &TIM_TimeBaseStruct);

    TIM_OCStructInit(&TIM_OCInitStruct);
    TIM_OCInitStruct.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStruct.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OCInitStruct.TIM_Pulse = 0;

    TIM_OC1Init(TIM1, &TIM_OCInitStruct);
    TIM_OC1PreloadConfig(TIM1, TIM_OCPreload_Enable);
    TIM_OC2Init(TIM1, &TIM_OCInitStruct);
    TIM_OC2PreloadConfig(TIM1, TIM_OCPreload_Enable);

    TIM_ARRPreloadConfig(TIM1, ENABLE);
    TIM_CtrlPWMOutputs(TIM1, ENABLE);
    TIM_Cmd(TIM1, ENABLE);

	Motor_Stop();//上电保护
    Motor_Enable(0);
}

void Motor_Enable(uint8_t enable)
{
    if (enable)
    {
        GPIO_SetBits(GPIOB, GPIO_Pin_5);
    }
    else
    {
        GPIO_ResetBits(GPIOB, GPIO_Pin_5);
    }
}

void Motor_Set(int16_t left, int16_t right)
{
    left = Motor_Limit(left);
    right = Motor_Limit(right);//先进行限幅操作

    if (left > 0)
    {
        GPIO_SetBits(GPIOB, GPIO_Pin_12);
        GPIO_ResetBits(GPIOB, GPIO_Pin_13);
    }
    else if (left < 0)
    {
        GPIO_ResetBits(GPIOB, GPIO_Pin_12);
        GPIO_SetBits(GPIOB, GPIO_Pin_13);
    }
    else
    {
        GPIO_ResetBits(GPIOB, GPIO_Pin_12 | GPIO_Pin_13);
    }

    if (right > 0)
    {
        GPIO_SetBits(GPIOB, GPIO_Pin_14);
        GPIO_ResetBits(GPIOB, GPIO_Pin_15);
    }
    else if (right < 0)
    {
        GPIO_ResetBits(GPIOB, GPIO_Pin_14);
        GPIO_SetBits(GPIOB, GPIO_Pin_15);
    }
    else
    {
        GPIO_ResetBits(GPIOB, GPIO_Pin_14 | GPIO_Pin_15);
    }

    TIM_SetCompare1(TIM1, Motor_Abs(left));
    TIM_SetCompare2(TIM1, Motor_Abs(right));
}

void Motor_Stop(void)
{
    TIM_SetCompare1(TIM1, 0);
    TIM_SetCompare2(TIM1, 0);
    GPIO_ResetBits(GPIOB, GPIO_Pin_12 | GPIO_Pin_13 |
                           GPIO_Pin_14 | GPIO_Pin_15);
}
