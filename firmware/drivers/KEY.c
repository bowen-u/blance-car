#include "KEY.h"

void KEY_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_1 | GPIO_Pin_11;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStruct);
}

/*
 * This is a non-blocking scan for a 10 ms control loop.
 * Return 1 on KEY1 press edge, 2 on KEY2 press edge.
 * The keys are active-low because the pins use internal pull-ups.
 */
uint8_t KEY_Scan10ms(void)
{
    static uint8_t last_key1 = 1;
    static uint8_t last_key2 = 1;
    uint8_t key1;
    uint8_t key2;
    uint8_t result = 0;

    key1 = (uint8_t)GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_1);
    key2 = (uint8_t)GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_11);

    if ((last_key1 != 0U) && (key1 == 0U))
    {
        result = 1;
    }
    else if ((last_key2 != 0U) && (key2 == 0U))
    {
        result = 2;
    }

    last_key1 = key1;
    last_key2 = key2;

    return result;
}
