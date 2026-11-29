# Drivers and Control Modules

| 模块 | 职责 | 对外接口 |
| --- | --- | --- |
| `mpu6050.c` | 硬件 I2C1、寄存器读写、超时恢复、六轴数据 | `MPU6050_Init/Getdata/ReadReg` |
| `filter.c` | 上电零偏校准、互补滤波、倾角输出 | `Filter_Init/Update` |
| `motor.c` | TIM1 双路 PWM、方向 GPIO、STBY | `Motor_Enable/Set/Stop` |
| `encoder.c` | TIM2/TIM3 编码器模式、RPM 计算 | `Encoder_Update/Get*Rpm` |
| `PID.c` | 通用位置式 PID、积分限幅、微分先行 | `PID_Init/Update` |
| `control.c` | 状态机、直立环、速度环 | `Control_Tick10ms/50ms` |
| `OLED.c` | PB8/PB9 I2C OLED | `OLED_*` |
| `KEY.c` | 非阻塞按键边沿检测 | `KEY_Scan10ms` |
| `SimPlant.c` | PID 桌面仿真辅助 | 不参与实车控制 |

## 分层原则

- 驱动层只处理寄存器、GPIO、定时器和总线时序。
- 算法层不知道具体引脚，只接收测量值和输出控制量。
- `control.c` 组合各模块，但不直接配置寄存器。
- `main.c` 只负责初始化、时间调度和显示。

## 重要参数

- PWM：`20 kHz`
- PWM 次级限幅：`±99`（对应 ARR=99）
- 编码器：`11 × 21.3 × 4 ≈ 937.2 count/rev`
- IMU 量程：`±2000 °/s`、`±16 g`
- 互补滤波系数：`alpha = 0.98`
- 直立环：`10 ms`
- 速度环：`50 ms`
- 目标角度限幅：`±8°`
- 平均 PWM 限幅：`±60`
- 倾倒保护：`±35°`
