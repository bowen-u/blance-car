#ifndef __ENCODER_H
#define __ENCODER_H

#include "stm32f10x.h"

void Encoder_Init(void);
void Encoder_Update(void);
float Encoder_GetLeftRpm(void);
float Encoder_GetRightRpm(void);
int16_t Encoder_GetLeftDelta(void);
int16_t Encoder_GetRightDelta(void);

#endif
