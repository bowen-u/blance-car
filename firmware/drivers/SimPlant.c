#include "SimPlant.h"

/*
 * 模拟一个带静摩擦和负载的一阶直流电机。
 *
 * pwm = 100 时，理想空载转速约 120 rpm。
 * 死区：|pwm| < 4 时电机不转。
 * 负载：正转时减 8 rpm，反转时加 8 rpm。
 * 时间常数：0.35 s，速度不会瞬间跟上。
 */

#define SIM_GAIN        1.2f
#define SIM_DEADZONE    4.0f
#define SIM_LOAD        8.0f
#define SIM_TIME_CONST  0.35f
#define SIM_MAX_SPEED   150.0f

static float sim_speed;

void SimPlant_Init(void)
{
    sim_speed = 0.0f;
}

float SimPlant_Step(float pwm, float dt)
{
    float drive = pwm;
    float plant_target = 0.0f;

    if (drive > 100.0f)
    {
        drive = 100.0f;
    }
    if (drive < -100.0f)
    {
        drive = -100.0f;
    }

    if ((drive > -SIM_DEADZONE) && (drive < SIM_DEADZONE))
    {
        drive = 0.0f;
    }

    if (drive > 0.0f)
    {
        plant_target = drive * SIM_GAIN;
        if (plant_target > SIM_LOAD)
        {
            plant_target -= SIM_LOAD;
        }
        else
        {
            plant_target = 0.0f;
        }
    }
    else if (drive < 0.0f)
    {
        plant_target = drive * SIM_GAIN;
        if (plant_target < -SIM_LOAD)
        {
            plant_target += SIM_LOAD;
        }
        else
        {
            plant_target = 0.0f;
        }
    }

    sim_speed += (plant_target - sim_speed) * dt / SIM_TIME_CONST;

    if (sim_speed > SIM_MAX_SPEED)
    {
        sim_speed = SIM_MAX_SPEED;
    }
    if (sim_speed < -SIM_MAX_SPEED)
    {
        sim_speed = -SIM_MAX_SPEED;
    }

    return sim_speed;
}
