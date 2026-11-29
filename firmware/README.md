# Firmware

STM32F103C8T6 标准外设库工程，使用 Keil MDK5 构建。

## 目录

```text
firmware/
├── BalanceCar.uvprojx
├── Core/
│   ├── main.c
│   ├── stm32f10x_it.c
│   └── stm32f10x_conf.h
├── drivers/
│   ├── control.c
│   ├── PID.c
│   ├── filter.c
│   ├── mpu6050.c
│   ├── motor.c
│   ├── encoder.c
│   ├── OLED.c
│   └── KEY.c
├── platform/
│   ├── start/       # CMSIS 与启动文件
│   └── library/     # STM32F10x 标准外设库
├── RTE/
└── DebugConfig/
```

## 编译环境

- Keil MDK5
- Arm Compiler 6（开发时验证版本为 V6.24）
- STM32F1xx Device Family Pack
- Target：`STM32F103C8`

打开 `BalanceCar.uvprojx`，执行 `Rebuild`。

整理前原始工程的构建结果：

```text
Code=15638  RO-data=1854  RW-data=128  ZI-data=1688
0 Error(s), 0 Warning(s)
```

本仓库已经验证 `uvprojx` 中的所有相对文件路径都存在；首次打开后请执行一次 `Rebuild` 确认。

## 下载

ST-Link 与 C8T6：

```text
SWDIO -> PA13
SWCLK -> PA14
GND   -> GND
```

不要用 ST-Link 的 3.3 V 给整车供电。整车逻辑电源来自 12 V 降压后的 5 V。

## 任务调度

| 周期 | 任务 |
| --- | --- |
| 1 ms | `SysTick` 增加 `g_sys_ms` |
| 10 ms | 按键、MPU6050、互补滤波、直立环、电机输出 |
| 50 ms | 编码器测速、速度环 |
| 200 ms | OLED 刷新 |

## 上电状态

- 默认 `DISARMED`，TB6612 `STBY` 保持低电平。
- 第一次按 KEY1：清零控制器并进入 `ARMED`。
- 再次按 KEY1：停止电机并回到 `DISARMED`。
- 角度绝对值超过 35°：进入 `FAULT`，关闭 STBY。
- `FAULT` 下按 KEY1：清除故障，回到 `DISARMED`。

默认 PID 参数都是 0，因此 `ARMED` 后也不会因为未调参而立即猛冲。

第一版 PCB 没有独立按键座，台架时可把 KEY1 外部接到 `PB1`，另一端接 GND。

## 台架顺序

1. 只接 OLED 和 MPU6050，确认倾角方向和噪声。
2. 只接一个电机，轮子悬空，从很小 PWM 开始验证方向。
3. 手转电机，确认编码器正负号和每圈计数。
4. 两个电机同时验证，但先不安装底盘。
5. 检查 `STBY`、`FAULT` 和 OLED 状态。
6. 最后才开启角度环和速度环参数。

详细过程见 [从零设计文档](../docs/control_theory.md) 和 [烧板事故复盘](../docs/burn_incident.md)。

## 当前限制

- 第一版不包含转向环。
- PA2/PA3 当前保留，不接入应用代码。
- 没有电压采样与低电量保护。
- 当前使用互补滤波，Mahony 属于后续升级项。
- PID 参数必须在实车安装方向和编码器符号确认后重新调试。
