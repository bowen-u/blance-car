#include "stm32f10x.h"
#include "system_stm32f10x.h"
#include "OLED.h"
#include "KEY.h"
#include "control.h"
#include "encoder.h"

volatile uint32_t g_sys_ms = 0;

static int32_t RoundToInt(float value)
{
    if (value >= 0.0f)
    {
        return (int32_t)(value + 0.5f);
    }
    return (int32_t)(value - 0.5f);
}

static void Display_Init(void)
{
    OLED_Clear();
    OLED_ShowString(1, 1, "BALANCE");
    OLED_ShowString(2, 1, "A:");
    OLED_ShowString(3, 1, "L:");
    OLED_ShowString(3, 8, "R:");
    OLED_ShowString(4, 1, "P:");
}

static void Display_Update(void)
{
    int32_t angle = RoundToInt(Control_GetAngle());
    int32_t pwm = RoundToInt(Control_GetPwm());
    int32_t left = RoundToInt(Encoder_GetLeftRpm());
    int32_t right = RoundToInt(Encoder_GetRightRpm());
    ControlState_t state = Control_GetState();

    OLED_ShowSignedNum(2, 3, angle, 3);
    OLED_ShowSignedNum(3, 3, left, 4);
    OLED_ShowSignedNum(3, 10, right, 4);
    OLED_ShowSignedNum(4, 3, pwm, 3);

    if (state == CONTROL_ARMED)
    {
        OLED_ShowString(1, 9, "ARMED ");
    }
    else if (state == CONTROL_FAULT)
    {
        OLED_ShowString(1, 9, "FAULT ");
    }
    else
    {
        OLED_ShowString(1, 9, "DISARM");
    }
}

int main(void)
{
    uint32_t last_10ms;
    uint32_t last_50ms;
    uint32_t last_display;

    OLED_Init();//通电将屏幕点亮
    KEY_Init();//安装按钮准备接收指令
    Control_Init();//将所有核心部门通电，初始化电机驱动，启动编码器，唤醒mpu6050传感器，并将pid所有参数清零
    Display_Init();//在oled上画好表格，如A代表角度，L代表左轮速度的固定字样

    SysTick_Config(SystemCoreClock / 1000U);//开启1ms的系统定时器，从此单片机内部有一个手表g_sys_ms每过一毫秒就加一

    last_10ms = g_sys_ms;
    last_50ms = g_sys_ms;
    last_display = g_sys_ms;

    Display_Update();//刚上电先刷新一次屏幕，让人看到初始状态

    while (1)
    {
        uint32_t now = g_sys_ms;

        if ((uint32_t)(now - last_10ms) >= 10U)//读姿态并执行直立内环；输入是速度环给出的目标角度，输出是平均 PWM
        {
            last_10ms = now;
            Control_HandleKey(KEY_Scan10ms());//先读取按键状态，然后处理按键指令
            Control_Tick10ms();//执行直立环核心任务，读姿态，滤波，算pwm，输出给电机
        }

        if ((uint32_t)(now - last_50ms) >= 50U)
        {
            last_50ms = now;
            Control_Tick50ms();//到50ms执行速度环，读编码器，算速度，给出目标角度
        }

        if ((uint32_t)(now - last_display) >= 200U)
        {
            last_display = now;
            Display_Update();//到了200ms将oled的数字更新一次
        }
    }
}
//main()
// │
// ├─【初始化阶段】
// │   ├─ OLED_Init()          // 初始化屏幕引脚、清屏
// │   ├─ KEY_Init()           // 初始化按键GPIO
// │   ├─ Control_Init()       // 初始化所有硬件与核心控制
// │   │   ├─ Motor_Init()       // 电机PWM、方向引脚、STBY
// │   │   ├─ Encoder_Init()     // 编码器定时器 (TIM2/TIM3)
// │   │   ├─ MPU6050_Init()     // 传感器I2C通信、唤醒
// │   │   └─ Filter_Init()      // 互补滤波初始化 (零点校准)
// │   ├─ Display_Init()       // 屏幕UI布局 (印上 "A:", "L:" 等)
// │   ├─ SysTick_Config()     // 启动1ms系统滴答定时器 (开启g_sys_ms)
// │   └─ Display_Update()     // 第一次刷新屏幕
// │
// └─【主循环阶段: while(1)】
//     ├─ 获取当前时间: now = g_sys_ms
//     │
//     ├─ [任务A] if (now - last_10ms >= 10)
//     │   ├─ KEY_Scan10ms()         // 按键消抖与读取
//     │   ├─ Control_HandleKey()    // 状态机切换 (待机/运行/故障)
//     │   └─ Control_Tick10ms()     // ★ 核心高频任务
//     │       ├─ MPU6050_Getdata()    // 读取加速度、角速度
//     │       ├─ Filter_Update()      // 互补滤波算出精准倾角
//     │       ├─ PID_Update(直立环)   // 算直立PWM
//     │       └─ Motor_Set()          // 将PWM输出给TB6612
//     │
//     ├─ [任务B] if (now - last_50ms >= 50)
//     │   └─ Control_Tick50ms()     // ★ 策略低频任务
//     │       ├─ Encoder_Update()     // 读取左右轮脉冲算出RPM
//     │       └─ PID_Update(速度环)   // 算出目标倾角(交给10ms任务)
//     │
//     └─ [任务C] if (now - last_display >= 200)
//         └─ Display_Update()       // OLED刷新数字(耗时操作放最后)
