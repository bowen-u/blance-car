#ifndef __FILTER_H
#define __FILTER_H

#include "mpu6050.h"

typedef struct
{
    float angle;
    float gyro_rate;
    float gyro_bias;
    float alpha;
    uint8_t initialized;
} Filter_t;

void Filter_Init(Filter_t *filter, float alpha);
void Filter_SetGyroBias(Filter_t *filter, float bias);
void Filter_Update(Filter_t *filter, const MPU6050_Data_t *data, float dt);

#endif
