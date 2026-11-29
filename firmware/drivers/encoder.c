#include "encoder.h"

/* 11 lines x 21.3 reduction x 4 (quadrature) */
#define ENCODER_COUNTS_PER_REV     (11.0f * 21.3f * 4.0f)
#define ENCODER_DT                 0.05f
#define ENCODER_LEFT_SIGN          1.0f
#define ENCODER_RIGHT_SIGN         1.0f//用于解决电机/编码器接反的问题（推车看数据正负）

static int16_t left_delta;
static int16_t right_delta;
static float left_rpm;
static float right_rpm;

static int16_t Encoder_ReadDelta(TIM_TypeDef *TIMx)
{
    int16_t value = (int16_t)TIM_GetCounter(TIMx);
    TIM_SetCounter(TIMx, 0U);
    return value;
}//读取逻辑：读 TIMx->CNT 的值，然后立刻清零，得到 50ms 内的增量

void Encoder_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStruct;
    TIM_ICInitTypeDef TIM_ICInitStruct;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2 | RCC_APB1Periph_TIM3, ENABLE);

    /* PA0/PA1: left encoder, PA6/PA7: right encoder */
    /* Internal pull-ups also support open-drain encoder outputs. */
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_6 | GPIO_Pin_7;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStruct);

    TIM_TimeBaseStruct.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStruct.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseStruct.TIM_Period = 65535;
    TIM_TimeBaseStruct.TIM_Prescaler = 0;
    TIM_TimeBaseStruct.TIM_RepetitionCounter = 0;

    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStruct);
    TIM_EncoderInterfaceConfig(TIM2, TIM_EncoderMode_TI12,
                               TIM_ICPolarity_Rising, TIM_ICPolarity_Rising);
    TIM_ICStructInit(&TIM_ICInitStruct);
    TIM_ICInitStruct.TIM_Channel = TIM_Channel_1;
    TIM_ICInitStruct.TIM_ICFilter = 15;
    TIM_ICInit(TIM2, &TIM_ICInitStruct);
    TIM_ICInitStruct.TIM_Channel = TIM_Channel_2;
    TIM_ICInit(TIM2, &TIM_ICInitStruct);
    TIM_SetCounter(TIM2, 0U);
    TIM_Cmd(TIM2, ENABLE);

    TIM_TimeBaseInit(TIM3, &TIM_TimeBaseStruct);
    TIM_EncoderInterfaceConfig(TIM3, TIM_EncoderMode_TI12,
                               TIM_ICPolarity_Rising, TIM_ICPolarity_Rising);
    TIM_ICInitStruct.TIM_Channel = TIM_Channel_1;
    TIM_ICInit(TIM3, &TIM_ICInitStruct);
    TIM_ICInitStruct.TIM_Channel = TIM_Channel_2;
    TIM_ICInit(TIM3, &TIM_ICInitStruct);
    TIM_SetCounter(TIM3, 0U);
    TIM_Cmd(TIM3, ENABLE);
}

void Encoder_Update(void)
{
    left_delta = (int16_t)(Encoder_ReadDelta(TIM2) * ENCODER_LEFT_SIGN);
    right_delta = (int16_t)(Encoder_ReadDelta(TIM3) * ENCODER_RIGHT_SIGN);

    left_rpm = ((float)left_delta / ENCODER_COUNTS_PER_REV) / ENCODER_DT * 60.0f;//测速公式RPM = (脉冲差 / 总CPR) / 0.05s * 60。
    right_rpm = ((float)right_delta / ENCODER_COUNTS_PER_REV) / ENCODER_DT * 60.0f;
}

float Encoder_GetLeftRpm(void)
{
    return left_rpm;
}

float Encoder_GetRightRpm(void)
{
    return right_rpm;
}

int16_t Encoder_GetLeftDelta(void)
{
    return left_delta;
}

int16_t Encoder_GetRightDelta(void)
{
    return right_delta;
}
