# 硬件设计

## 1. 设计约束

这个项目不是直接购买成品套件，而是在有限预算和没有老师带的情况下，从可以单独测试的模块开始搭系统。

核心约束：

- 使用熟悉的 STM32F103C8T6 和标准外设库。
- 电机、编码器、IMU、显示器和电源模块先独立验证，再组合。
- 第一版 PCB 使用现成模块座，不直接把裸 STM32、TB6612 和 MPU6050 芯片焊到板上。
- 板框控制在常见 `10 × 10 cm` 打样尺寸内。
- 所有大电流路径和逻辑电源必须清晰分开。

## 2. 系统框图

![硬件系统框图](../hardware/schematic/system-block-diagram.png)

```mermaid
flowchart LR
    Battery["3S battery<br/>11.1–12.6 V"] --> Fuse["External 5 A PTC"]
    Fuse --> Switch["Switch"]
    Switch --> TB["TB6612 VM"]
    Switch --> Buck["5 V buck IN+"]
    Buck --> MCU["C8T6 5 V"]
    Buck --> TB
    MCU -->|PA8/PA9 PWM<br/>PB12–PB15 direction| TB
    TB -->|AO1/AO2| MotorL["Left motor"]
    TB -->|BO1/BO2| MotorR["Right motor"]
    MotorL --> EncL["Encoder A/B"]
    MotorR --> EncR["Encoder A/B"]
    EncL --> MCU
    EncR --> MCU
    MCU -->|PB6/PB7| IMU["MPU6050"]
    MCU -->|PB8/PB9| OLED["OLED"]
```

## 3. 电源树

```text
3S battery
  ├─ BAT- ─────────────────────────────── GND
  └─ BAT+ -> external 5 A PTC -> switch
                                  ├─ TB6612 VM
                                  └─ 5 V buck IN+
                                        └─ OUT+ -> 5 V
                                             ├─ C8T6 5 V
                                             └─ TB6612 VCC

C8T6 3.3 V -> MPU6050 VCC
            -> OLED VCC
            -> left encoder VCC
            -> right encoder VCC
```

关键约束：

- TB6612 `VM` 接开关后的电池电压，`VCC` 固定接 5 V，两者绝不能短接。
- ST-Link 只使用 `SWDIO`、`SWCLK` 和 `GND`；不把它的 3.3 V 当作整车电源。
- 5 A PTC 放在电池正极和 PCB 输入之间。软件输出限幅不能替代保险丝。
- 电机功率线不经过面包板；面包板只用于信号和低电流测试。

台架阶段可以在不接电机功率的情况下，用 C8T6 的 USB 或 ST-Link 5V 给主控供电。整车阶段只使用 12V→5V 降压模块，避免 USB、ST-Link 和板载降压同时互相回灌。

## 4. 主要器件

| 功能 | 器件 | 选择原因 |
| --- | --- | --- |
| 主控 | STM32F103C8T6 Blue Pill | 已有开发板、资料多、TIM/GPIO 足够 |
| 姿态 | GY-521 / MPU6050 | 成本和资料平衡，适合学习 I2C 与姿态融合 |
| 驱动 | TB6612FNG 模块 | 双路 H 桥，3.3 V 逻辑兼容，接线直观 |
| 电机 | JGA25-370 12 V 280 rpm | 带 AB 相编码器，可学习闭环速度控制 |
| 显示 | 0.96" I2C OLED | 无需并口，能够显示角度、速度和状态 |
| 电源 | 3S 3000 mAh + 固定 5 V 降压 | 12 V 电机供电与 5 V 逻辑供电分离 |

## 5. 引脚分配

| 功能 | STM32 引脚 | 外设 | 网络 |
| --- | --- | --- | --- |
| 左 PWM | PA8 | TIM1_CH1 | `LEFT_PWM` |
| 左方向 | PB12/PB13 | GPIO | `LEFT_AIN1` / `LEFT_AIN2` |
| 右 PWM | PA9 | TIM1_CH2 | `RIGHT_PWM` |
| 右方向 | PB14/PB15 | GPIO | `RIGHT_BIN1` / `RIGHT_BIN2` |
| 驱动使能 | PB5 | GPIO | `STBY` |
| 左编码器 | PA0/PA1 | TIM2 Encoder TI12 | `LEFT_ENC_A/B` |
| 右编码器 | PA6/PA7 | TIM3 Encoder TI12 | `RIGHT_ENC_A/B` |
| MPU6050 | PB6/PB7 | I2C1 | `MPU_SCL/SDA` |
| OLED | PB8/PB9 | 软件 I2C | `OLED_SCL/SDA` |
| KEY1/KEY2 | PB1/PB11 | GPIO 内部上拉 | 按下接 GND |
| SWD | PA13/PA14 | SWD | `SWDIO/SWCLK` |

当前第一版 PCB 没有单独放置用户按键。台架阶段可以直接从 C8T6 排针引出 PB1/PB11。PA2/PA3 暂时保留，不接入应用代码。

编码器 A/B 输入启用 STM32 内部上拉，兼容模块的开漏输出；外部模块如已带上拉，也不会产生功能冲突。

## 6. 电机和编码器接口

每个电机使用 6P 接口。引脚顺序以 PCB 丝印和实际插头为准，不按线色猜。

| 针脚 | 功能 | 左侧网络 | 右侧网络 |
| --- | --- | --- | --- |
| 1 | 电机负 | `LEFT_MOTOR-` | `RIGHT_MOTOR-` |
| 2 | 编码器 GND | `GND` | `GND` |
| 3 | 编码器 A | `LEFT_ENC_A` | `RIGHT_ENC_A` |
| 4 | 编码器 B | `LEFT_ENC_B` | `RIGHT_ENC_B` |
| 5 | 编码器 3.3 V | `3V3` | `3V3` |
| 6 | 电机正 | `LEFT_MOTOR+` | `RIGHT_MOTOR+` |

电机焊盘需要比普通信号焊盘承受更大的电流和机械拉力。裸线焊完后必须用热熔胶或扎带做应力释放。

## 7. PCB 设计

- 板框约 `100 × 100 mm`，两层板。
- 元件全部放在顶层，采用模块排座，方便替换故障模块。
- 顶层完成 12 V、5 V、3.3 V、I2C 和电机功率布线，底层用于控制线、编码器和 GND。
- GND 在顶层、底层铺铜，并使用约 254 个 `0.305 mm` 过孔缝合。
- M3 安装孔使用 `3.2 mm` 非金属化孔。
- 电池和电机裸线焊盘使用通孔，不通过面包板承载电机电流。
- PTC 放在外部电池线束中，减少板内大电流路径。
- 用户按键和 SWD 诊断线可从 C8T6 排针外接。

PCB 预览和 Gerber 位于 [`hardware/pcb/`](../hardware/pcb/)。

## 8. 安全检查

上电前至少执行：

- 万用表检查 `12 V`、`5 V`、`3.3 V` 与 GND 不短路。
- 检查 TB6612 `VM` 和 `VCC` 没有短接。
- 检查所有模块共地。
- 空载测 5 V 降压输出，再接 C8T6。
- 第一次电机测试让轮子悬空，PWM 从小到大增加。
- 板子发热、电源反复重启或 3.3 V 掉压时立即断电。

详细事故分析见 [烧板事故复盘](burn_incident.md)。
