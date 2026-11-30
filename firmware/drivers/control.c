#include "control.h"
#include "motor.h"
#include "encoder.h"
#include "mpu6050.h"
#include "MPU6050_REG.h"
#include "filter.h"
#include "pid.h"
#include <math.h>

#define CONTROL_TILT_LIMIT       35.0f
#define CONTROL_TARGET_ANGLE_MAX 8.0f

static PID_t angle_pid =
{
    .Kp = 0.0f,
    .Ki = 0.0f,
    .Kd = 0.0f,
    .OutMax = 60.0f,
    .OutMin = -60.0f,
    .OutOffset = 0.0f,
    .ErrorIntMax = 300.0f,
    .ErrorIntMin = -300.0f
};

static PID_t speed_pid =
{
    .Kp = 0.0f,
    .Ki = 0.0f,
    .Kd = 0.0f,
    .OutMax = CONTROL_TARGET_ANGLE_MAX,
    .OutMin = -CONTROL_TARGET_ANGLE_MAX,
    .OutOffset = 0.0f,
    .ErrorIntMax = 100.0f,
    .ErrorIntMin = -100.0f
};

static Filter_t filter;
static ControlState_t state = CONTROL_DISARMED;
static float target_angle = 0.0f;
static float average_pwm = 0.0f;

static float ClampFloat(float value, float min_value, float max_value)
{
    if (value > max_value)
    {
        return max_value;
    }
    if (value < min_value)
    {
        return min_value;
    }
    return value;
}

static void Control_ResetControllers(void)
{
    PID_Init(&angle_pid);
    PID_Init(&speed_pid);
    target_angle = 0.0f;
    average_pwm = 0.0f;
}

void Control_Init(void)
{
    MPU6050_Data_t data;
    float gyro_sum = 0.0f;
    uint16_t i;

    Motor_Init();//唤醒电机
    Encoder_Init();//架好测速仪，读取电机的转速前置条件
    MPU6050_Init();//唤醒姿态传感器
    Filter_Init(&filter, 0.98f);//启动滤波算法

    /*
     * Calibrate only when the sensor answers. The timeout-protected MPU6050
     * driver returns 0 instead of hanging forever if the sensor is missing.
     */
    if (MPU6050_ReadReg(MPU6050_WHO_AM_I) == 0x68U)//通过读寄存器确认传感器的好坏
    {
        for (i = 0U; i < 200U; i++)
        {
            MPU6050_Getdata(&data);
            gyro_sum += (float)data.gyro_y;
        }//如果传感器在就读两百次求平均值
        Filter_SetGyroBias(&filter, gyro_sum / 200.0f);//零漂校准
    }

    Control_ResetControllers();
    state = CONTROL_DISARMED;
    Motor_Stop();
    Motor_Enable(0);//初始安全状态，pid清零，状态机设为disarmed，断电tb6612，车绝对不动
}

void Control_HandleKey(uint8_t key)
{
    if (key != 1U)//当按键按下（key==1U）时，负责切换状态：
    {
        return;
    }

    if (state == CONTROL_FAULT)
    {
        state = CONTROL_DISARMED;
        Control_ResetControllers();
        Motor_Stop();
        Motor_Enable(0);
    }//如果当前是 FAULT（故障摔倒了）：切回 DISARMED（重新待命）
    else if (state == CONTROL_DISARMED)
    {
        Control_ResetControllers();
        state = CONTROL_ARMED;
        Motor_Enable(1);
	}
//    如果当前是 DISARMED（待命）,· 先 Control_ResetControllers()（把所有 PID 的积分清零）。
//  · 然后切到 ARMED（运行）。
//  · 最后 Motor_Enable(1) 开启驱动，准备发力。
    else
    {
        state = CONTROL_DISARMED;
        Motor_Stop();
        Motor_Enable(0);
    } //如果当前是 ARMED（运行中）：按下按键直接切回 DISARMED，PWM 清零并关闭 STBY。
}

void Control_Tick10ms(void)//读取实时倾角；输入是速度环给出的目标角度，输出是平均 PWM
{
    MPU6050_Data_t data;

    MPU6050_Getdata(&data);
    Filter_Update(&filter, &data, 0.01f);//读 MPU6050 原始数据 -> 丢给滤波算法算出当前角度。

    if ((state == CONTROL_ARMED) &&
        (fabsf(filter.angle) > CONTROL_TILT_LIMIT))
    {
        state = CONTROL_FAULT;
        Motor_Stop();
        Motor_Enable(0);
    }

    if (state == CONTROL_ARMED)
    {
        angle_pid.Target = target_angle;
        angle_pid.Actual = filter.angle;
        PID_Update(&angle_pid);
        average_pwm = ClampFloat(angle_pid.Out, -60.0f, 60.0f);
        Motor_Set((int16_t)average_pwm, (int16_t)average_pwm);
    }
//	干活（直立环）：如果状态正常（ARMED）：
//  · 直立环目标角度 = target_angle（这是速度环给的）。
//  · 直立环实际角度 = filter.angle（传感器读的）。
//  · PID_Update() 算出力（PWM）。
//  · ClampFloat 把力限制在 ±60 以内。 Motor_Set() 把力发给左右电机。
    else
    {
        average_pwm = 0.0f;
        Motor_Stop();
    }//安全检查：如果车处于 ARMED 状态，且角度大于 35度（CONTROL_TILT_LIMIT），立马判死刑：切到 FAULT，电机断电。
}

void Control_Tick50ms(void)//速度环调度室（50ms 低频）

{
    float average_speed;

    Encoder_Update();//算出左右轮平均 RPM。

    if (state == CONTROL_ARMED)
    {
        average_speed = (Encoder_GetLeftRpm() + Encoder_GetRightRpm()) * 0.5f;
        speed_pid.Target = 0.0f;
        speed_pid.Actual = average_speed;
        PID_Update(&speed_pid);
        target_angle = ClampFloat(speed_pid.Out,
                                  -CONTROL_TARGET_ANGLE_MAX,
                                  CONTROL_TARGET_ANGLE_MAX);
    }
//	如果状态正常（ARMED）：
//  · 速度环目标 = 0.0f（目前只做原地平衡）。
//  · 速度环实际 = 平均 RPM。
//  · PID_Update() 算出该倾斜多少度去追速度。
//  · ClampFloat 把角度限制在 ±8度内（CONTROL_TARGET_ANGLE_MAX）。
//  · 把算出的结果，赋值给 target_angle
    else
    {
        target_angle = 0.0f;
    }
}

ControlState_t Control_GetState(void)
{
    return state;
}

float Control_GetAngle(void)
{
    return filter.angle;
}

float Control_GetGyroRate(void)
{
    return filter.gyro_rate;
}

float Control_GetPwm(void)
{
    return average_pwm;
}

float Control_GetTargetAngle(void)
{
    return target_angle;
}
//【上电初始化】
//Control_Init()
// ├─ Motor_Init() 等底层初始化
// ├─ if(MPU6050_ReadReg == 0x68)  // 硬件自检
// │   └─ 循环200次读数据 -> Filter_SetGyroBias() // 零漂校准
// └─ Control_ResetControllers() // PID清零，状态设为DISARMED

//【按键交互】
//Control_HandleKey()
// ├─ DISARMED -> ARMED: 先 Reset 清积分 -> 开 STBY
// └─ FAULT/ARMED -> DISARMED: 关 STBY

//【10ms 核心极速任务】
//Control_Tick10ms()
// ├─ MPU6050_Getdata() -> Filter_Update() // 算出当前倾角
// ├─ if (倾角 > 35度) -> state = FAULT; 电机断电
// └─ if (state == ARMED)
//     ├─ angle_pid.Target = target_angle // 目标来自 50ms 任务
//     ├─ PID_Update(直立环)             // 算 PWM
//     └─ Motor_Set()                    // 驱动电机

//【50ms 策略低频任务】
//Control_Tick50ms()
// ├─ Encoder_Update()                  // 测速
// └─ if (state == ARMED)
//     ├─ speed_pid.Target = 0           // 目前目标是不动
//     ├─ PID_Update(速度环)             // 算出该倾斜多少度
//     └─ target_angle = Clamp(...)      // 赋给 10ms 任务用（这就是串级！）
