#ifndef __CONTROL_H
#define __CONTROL_H

#include "stm32f10x.h"

typedef enum
{
    CONTROL_DISARMED = 0,
    CONTROL_ARMED = 1,
    CONTROL_FAULT = 2
} ControlState_t;

void Control_Init(void);
void Control_HandleKey(uint8_t key);
void Control_Tick10ms(void);
void Control_Tick50ms(void);

ControlState_t Control_GetState(void);
float Control_GetAngle(void);
float Control_GetGyroRate(void);
float Control_GetPwm(void);
float Control_GetTargetAngle(void);

#endif
