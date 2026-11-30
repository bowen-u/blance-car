# Balance Robot

一台从电源、模块选型、PCB、固件到调参都自己完成的 STM32 两轮平衡车，并完整记录了原理、实验过程和烧板事故复盘。

> 这是一个正在持续迭代的学习型项目，不是“复制即可运行”的商业产品。当前已完成底层驱动、双电机与编码器台架测试、PCB 设计与下单，整车装配和 PID 实车调参将在 PCB 到货后继续。

![PCB copper preview](hardware/pcb/pcb-preview.png)

## 项目目标

- 用 **STM32F103C8T6 + 标准外设库** 完成分层固件，而不是把逻辑堆在 `main.c`。
- 自己解释并实现 MPU6050 读取、互补滤波、编码器测速、串级 PID 和安全状态机。
- 自己完成电源树、接口定义、两层 PCB、Gerber 检查与打样。
- 记录做错的地方，尤其是两次烧板事故，形成可复用的硬件检查清单。

## 当前状态

| 项目 | 状态 |
| --- | --- |
| MPU6050 I2C 读取与 OLED 显示 | 已通过 |
| TB6612 单电机 PWM/方向 | 已通过 |
| TIM 编码器模式与双电机测试 | 已通过 |
| 互补滤波角度输出 | 已通过 |
| 串级控制框架 | 已实现，等待实车调参 |
| PCB 设计、DRC、Gerber 检查 | 已完成，等待到货 |
| 整车平衡与速度控制 | 进行中 |

默认 PID 参数为 `0`，上电状态为 `DISARMED`。拿到整车后应按 [控制理论与调参](docs/control_theory.md) 的顺序逐步开启角度环和速度环。

## 系统结构

```mermaid
flowchart LR
    Battery["3S Li-ion<br/>11.1–12.6 V"] --> PTC["External 5 A PTC"]
    PTC --> Switch["Power switch"]
    Switch --> Driver["TB6612FNG"]
    Switch --> Buck["12 V → 5 V buck"]
    Buck --> MCU["STM32F103C8T6"]
    MCU -->|PWM + direction| Driver
    Driver --> MotorL["Left geared motor"]
    Driver --> MotorR["Right geared motor"]
    MotorL --> EncL["Quadrature encoder"]
    MotorR --> EncR["Quadrature encoder"]
    EncL --> MCU
    EncR --> MCU
    IMU["MPU6050"] -->|I2C1| MCU
    MCU -->|I2C| OLED["0.96-inch OLED"]
```

控制采用常见的串级结构：

```text
target speed
    -> speed PI (50 ms)
    -> target angle
    -> upright PD (10 ms)
    -> average PWM
    -> TB6612 -> motors
```

## 硬件摘要

| 子系统 | 选型 |
| --- | --- |
| 主控 | STM32F103C8T6 Blue Pill，72 MHz |
| 姿态传感器 | MPU6050 / GY-521，I2C1 |
| 电机驱动 | TB6612FNG 双路 H 桥 |
| 电机 | JGA25-370，12 V，280 rpm，21.3:1，AB 相编码器 |
| 轮子 | 65 mm，4 mm D 形轴 |
| 电源 | 3S 3000 mAh，XT30 放电，独立 DC 充电口 |
| 降压 | 固定 5 V 模块 |
| 显示 | 0.96 英寸 I2C OLED |
| PCB | 2 层，FR-4，1.6 mm，外层 1 oz |

完整引脚和电源树见 [硬件设计](docs/hardware_design.md)。

## 快速开始

1. 安装 Keil MDK5 和 STM32F1 器件包。
2. 打开 [`firmware/BalanceCar.uvprojx`](firmware/BalanceCar.uvprojx)。
3. 使用 ST-Link 连接 `SWDIO / SWCLK / GND` 下载；不要把 ST-Link 的 3.3 V 当作整车电源。
4. 先不接电机，确认 OLED 能显示、MPU6050 能被识别。
5. 按 [固件说明](firmware/README.md) 依次验证电机、编码器和 OLED。
6. 调试信息先通过 OLED 查看。

原始工程在整理进本仓库前已通过构建：

```text
Code=15638  RO-data=1854  RW-data=128  ZI-data=1688
0 Error(s), 0 Warning(s)
```

仓库重组后的 Keil 文件路径已做一致性检查；首次下载后仍建议在本地执行一次 `Rebuild`。

## 目录

```text
balance-robot/
├── README.md
├── docs/                 # 硬件、控制、机械和事故复盘
├── hardware/             # BOM、接口资料、PCB 预览与 Gerber
├── firmware/             # Keil 工程、应用层和驱动
├── tools/                # 仓库检查等辅助脚本
├── assets/               # README/演示素材
└── LICENSE
```

## 设计文档

- [硬件设计：方案、电源树和引脚](docs/hardware_design.md)
- [控制理论：滤波、串级 PID、状态机和调参](docs/control_theory.md)
- [设计思路合集：从感知到状态机的完整推理](docs/design_notes.md)
- [PID 学习笔记：单元测试、积分饱和与输出链路](docs/pid-learning-notes.md)
- [烧板事故复盘](docs/burn_incident.md)
- [机械结构与测量](docs/mechanical.md)
- [元器件清单](hardware/BOM.md)
- [固件编译与台架流程](firmware/README.md)
- [发布到 GitHub](PUBLISHING.md)

## 安全提示

- 第一次上电时让轮子悬空，手边保留立即断电条件。
- 12 V 只能接 TB6612 `VM` 和降压输入，不能接 `VCC`、5 V 或 3.3 V。
- 电池正极串接 5 A PTC；软件限幅不能替代保险丝。
- 电机堵转、板子发热、3.3 V 掉压或电源反复重启时立即断电。
- 先验证方向、编码器符号和传感器方向，再调 PID。

## 后续计划

- PCB 到货后完成电源分级上电和接口短路检查。
- 标定 MPU6050 安装方向、电机方向与编码器符号。
- 先调直立环 PD，再加入速度环 PI。
- 增加电压采样、低电量保护和更完整的故障记录。
- 补充整车照片、OLED 调试记录和调参视频。

## License

项目原创代码和文档使用 [MIT License](LICENSE)。`firmware/platform/` 中的 STM32 标准外设库与 CMSIS 文件保留各自原始版权和许可。
