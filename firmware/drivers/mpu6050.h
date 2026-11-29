#ifndef __MPU6050_H
#define __MPU6050_H

#include "stm32f10x.h"

typedef struct
{
    int16_t accel_x;
    int16_t accel_y;
    int16_t accel_z;
    int16_t gyro_x;
    int16_t gyro_y;
    int16_t gyro_z;
} MPU6050_Data_t;

void MPU6050_Init(void);
void MPU6050_WriteReg(uint8_t reg, uint8_t data);
uint8_t MPU6050_ReadReg(uint8_t reg);
int16_t MPU6050_ReadInt16(uint8_t reg);
void MPU6050_Getdata(MPU6050_Data_t *pData);

#endif
