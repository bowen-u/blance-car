#include "filter.h"
#include <math.h>

void Filter_Init(Filter_t *filter, float alpha)
{
    filter->angle = 0.0f;
    filter->gyro_rate = 0.0f;
    filter->gyro_bias = 0.0f;
    filter->alpha = alpha;
    filter->initialized = 0U;
}

void Filter_SetGyroBias(Filter_t *filter, float bias)
{
    filter->gyro_bias = bias;
}

void Filter_Update(Filter_t *filter, const MPU6050_Data_t *data, float dt)
{
    float acc_angle;
    float predicted_angle;

    /* +/-2000 dps scale = 16.4 LSB/dps */
    filter->gyro_rate = ((float)data->gyro_y - filter->gyro_bias) / 16.4f;//原始数据减去零漂再除以量程系数就得到了真正的°/s

    /*
     * X forward, Y wheel axis, Z up.
     * Pitch is around Y. The negative sign matches the reference mounting;
     * flip this if the car leans in the opposite direction.
     */
    acc_angle = -atan2f((float)data->accel_x, (float)data->accel_z) * 57.2957795f;//用重力分解算出角度

    if (!filter->initialized)
    {
        filter->angle = acc_angle;
        filter->initialized = 1U;
        return;
    }//上电保护

    predicted_angle = filter->angle + filter->gyro_rate * dt;
    filter->angle = filter->alpha * predicted_angle
                  + (1.0f - filter->alpha) * acc_angle;
//互补滤波·
    if (filter->angle > 90.0f)
    {
        filter->angle = 90.0f;
    }
    if (filter->angle < -90.0f)
    {
        filter->angle = -90.0f;
    }
}
