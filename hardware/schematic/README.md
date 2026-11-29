# 原理图与接口

第一版 PCB 是“模块载板”，不是把 STM32、TB6612 和 MPU6050 裸芯片直接集成到板上。这样可以先验证系统逻辑，模块损坏时也更容易替换。

## 文件

- [system-block-diagram.png](system-block-diagram.png)：电源、控制和信号关系图。
- [system-block-diagram.svg](system-block-diagram.svg)：可编辑矢量版本。
- 完整 EasyEDA 工程未放进仓库，避免公开账号或在线工程元数据。
- PCB 网络和连接定义见 [../docs/hardware_design.md](../../docs/hardware_design.md)。

## 关键连接

```text
Battery+ -> external 5A PTC -> switch -> TB6612 VM
                                      -> 5V buck IN+
5V buck OUT+ -> C8T6 5V, TB6612 VCC
C8T6 3.3V -> MPU6050, OLED, left/right encoder VCC
```

电机接口每侧 6P：

```text
1: Motor-
2: GND
3: Encoder A
4: Encoder B
5: 3V3
6: Motor+
```

PCB 的下单/制造文件位于 [../pcb/](../pcb/)。
