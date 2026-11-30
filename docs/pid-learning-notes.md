# 平衡车 PID 学习与控制设计说明

> 本文记录对当前固件中通用 PID、串级控制、积分限幅和保护机制的理解。
> 正式代码结构见 [control_theory.md](control_theory.md) 和 [design_notes.md](design_notes.md)。

## 1. PID 的基本输入与内部状态

PID 不会自己产生实际值。每次调用 `PID_Update()` 时，控制器都需要两个外部输入：

- `Target`：目标值。
- `Actual`：传感器或估计器给出的实际值。

当前通用 PID 的计算：

```text
Error = Target - Actual
Out = Kp × Error
    + Ki × ErrorInt
    - Kd × (Actual - Actual1)
```

代码默认调用周期固定，因此 PID 函数内部没有额外接收 `dt`。角度环每 10ms 调用一次，速度环每 50ms 调用一次。

| 状态量 | 含义 |
| --- | --- |
| `ErrorInt` | 历史和误差，即积分项 |
| `Actual1` | 上一拍实际值 |
| `Error0` | 当前误差 |
| `Error1` | 上一次误差 |
| `Out` | 当前控制输出 |

## 2. 平衡车中的串级结构

速度环是外环，直立角度环是内环：

```text
目标速度 0
   ↓
速度环 PI，每 50ms
   ↓
目标角度 target_angle
   ↓
直立环 PD，每 10ms
   ↓
平均 PWM
   ↓
TB6612
   ↓
电机
```

两个环通过一个变量连接：

```text
speed_pid.Out → target_angle → angle_pid.Target
```

速度环不直接控制电机，它只决定车身应该向前或向后倾斜多少度。角度环才负责产生 PWM。

## 3. 当前代码中的对应位置

### 3.1 速度外环

`Control_Tick50ms()` 执行：

```c
Encoder_Update();
average_speed = (Encoder_GetLeftRpm() + Encoder_GetRightRpm()) * 0.5f;
speed_pid.Target = 0.0f;
speed_pid.Actual = average_speed;
PID_Update(&speed_pid);
target_angle = ClampFloat(speed_pid.Out, -8.0f, 8.0f);
```

| 变量 | 含义 |
| --- | --- |
| `average_speed` | 左右轮平均 RPM |
| `speed_pid.Target` | 目标速度，目前固定为 0 |
| `speed_pid.Actual` | 实际平均速度 |
| `speed_pid.Out` | 期望的目标倾角 |
| `target_angle` | 速度环交给角度环的目标角度 |

### 3.2 角度内环

`Control_Tick10ms()` 执行：

```c
MPU6050_Getdata(&data);
Filter_Update(&filter, &data, 0.01f);
angle_pid.Target = target_angle;
angle_pid.Actual = filter.angle;
PID_Update(&angle_pid);
average_pwm = ClampFloat(angle_pid.Out, -60.0f, 60.0f);
Motor_Set((int16_t)average_pwm, (int16_t)average_pwm);
```

| 变量 | 含义 |
| --- | --- |
| `target_angle` | 速度环给出的目标角度 |
| `filter.angle` | IMU 和互补滤波给出的实际角度 |
| `angle_pid.Error0` | 目标角度减当前角度 |
| `angle_pid.Out` | 直立环计算出的有符号 PWM 控制量 |
| `average_pwm` | 最终交给左右电机的平均 PWM |

## 4. PID 单元测试与积分限幅

单独测试 PID 时，不需要真实电机。测试程序按时间顺序提供 `Target` 和 `Actual`，检查 `ErrorInt` 和 `Out` 是否与手算一致。

### 4.1 纯 P 测试

条件：

```text
Kp=1, Ki=0, Kd=0, Target=0
Actual: 10 → 5 → 2
```

| 次数 | Error0 | Out |
| ---: | ---: | ---: |
| 1 | -10 | -10 |
| 2 | -5 | -5 |
| 3 | -2 | -2 |

### 4.2 积分限幅测试

条件：

```text
Target=10, Actual=0
Kp=1, Ki=1, Kd=0
ErrorIntMax=5
```

| 次数 | Error0 | ErrorInt | Out |
| ---: | ---: | ---: | ---: |
| 1 | 10 | 5 | 15 |
| 2 | 10 | 5 | 15 |
| 3 | 10 | 5 | 15 |
| 4 | 10 | 5 | 15 |
| 5 | 10 | 5 | 15 |

如果第六次 `Actual=15`：

```text
Error0 = 10 - 15 = -5
ErrorInt = 5 - 5 = 0
Out = -5
```

### 4.3 没有积分限幅的情况

同样五次 `Actual=0` 且不限制积分，则：

```text
ErrorInt = 50
```

第六次 `Actual=15`：

```text
Error0 = -5
ErrorInt = 45
Out = -5 + 45 = 40
```

虽然实际值已经超过目标，输出仍然为正，控制器不能及时反向纠正。这就是积分饱和造成的超调、刹车延迟和振荡。

## 5. 三类限幅不能互相替代

| 限幅类型 | 作用 |
| --- | --- |
| 积分限幅 | 限制控制器内部累积的历史误差 |
| 输出限幅 | 限制这一拍最终控制量 |
| PWM 限幅 | 限制定时器和驱动能执行的范围 |

当前实际参数：

```text
角度环积分范围：[-300, +300]
速度环积分范围：[-100, +100]
角度环输出范围：[-60, +60]
速度环目标角度范围：[-8°, +8°]
Motor_Set 二次限幅：[-99, +99]
TIM1 ARR：99
```

输出限幅不能替代积分限幅，因为最终输出被截断后，内部积分仍可能继续增大。

## 6. 更合理的条件抗积分饱和

仅在输出饱和后永久停止积分并不完整。正确条件应是：

> 输出已经饱和，并且新误差还想继续加深同一方向的饱和时，暂停积分。

伪代码：

```c
OutUnsaturated = Kp * Error0
               + Ki * (ErrorInt + Error0)
               - Kd * (Actual - Actual1);

if ((OutUnsaturated > OutMax && Error0 > 0.0f) ||
    (OutUnsaturated < OutMin && Error0 < 0.0f))
{
    /* Freeze integration while error pushes further into saturation. */
}
else
{
    ErrorInt += Error0;
    /* Apply ErrorIntMin/ErrorIntMax afterwards. */
}
```

当实际值冲过目标、误差开始反向时，必须允许积分减小，否则控制器无法退出饱和。

当前代码使用的是简单限幅：

```c
ErrorInt += Error0;
ErrorInt = clamp(ErrorInt, ErrorIntMin, ErrorIntMax);
```

条件积分是后续改进项，不属于当前已实现算法。

## 7. PID 输出到 PWM

当前路径：

```text
angle_pid.Out
  → average_pwm 限制 ±60
  → Motor_Set
  → Motor_Limit 限制 ±99
  → 正负号选择 IN1/IN2 方向
  → 绝对值写入 CCR1/CCR2
```

假设：

```text
angle_pid.Out = -42
```

则负号选择电机反向，绝对值 `42` 写入比较寄存器；`ARR=99`，近似占空比为 42%。

PID 值不能直接交给 PWM 的原因：

1. CCR 只能接受非负数。
2. CCR 不能超过 ARR。
3. 负号必须转换为方向 GPIO。
4. 电机存在静摩擦死区。
5. 最大占空比需要受限。
6. PWM 限幅不等于电流保护。

## 8. 状态机的保护作用

| 状态 | 行为 |
| --- | --- |
| `DISARMED` | 上电默认，STBY 低，电机不动作 |
| `ARMED` | 执行闭环控制 |
| `FAULT` | 角度超过 ±35°，停止电机并关闭 STBY |

状态机主要防止：

- 上电瞬间意外转动。
- 摔倒后电机持续旋转。
- 未按键就发力。
- 角度异常后继续输出。

状态机不能替代 PTC、电源防反接、过流保护和温度保护。当前 TB6612 没有软件电流采样。

## 9. 本轮学习结论

1. PID 需要外部提供 `Target` 和 `Actual`，不会自行产生反馈。
2. 单元测试通过人为提供 `Actual` 序列验证公式和内部状态。
3. 闭环仿真需要额外的假电机或假车身模型。
4. 串级 PID 中，速度环在外、角度环在内。
5. 积分限幅限制历史误差，输出限幅限制最终控制量。
6. 输出限幅不能阻止内部积分饱和。
7. 条件抗饱和应在误差继续加深饱和时暂停积分。
8. PWM、状态机和硬件保护分别位于不同层级，不能互相替代。
