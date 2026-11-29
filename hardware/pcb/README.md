# PCB

## 设计参数

| 参数 | 值 |
| --- | --- |
| 板框 | 约 100 × 100 mm |
| 层数 | 2 |
| 板厚 | 1.6 mm |
| 外层铜厚 | 1 oz |
| 主控 | STM32F103C8T6 Blue Pill 模块座 |
| 驱动 | TB6612FNG 模块座 |
| IMU | GY-521 模块座 |
| 显示 | 1×4 OLED 接口 |
| 安装 | 4 × 3.2 mm 非金属化 M3 孔 |

## 文件

- `pcb-preview.png`：顶层红色、底层蓝色叠加预览。
- `top-copper.svg`：顶层铜皮、焊盘和钻孔。
- `bottom-copper.svg`：底层铜皮、焊盘和钻孔。
- `balance-car-gerber.zip`：制造候选 Gerber，包含 PTH、NPTH、阻焊和丝印。

## 电源和接口

- 电池通过外部 5 A PTC 后进入板上 H1。
- H1 正极进入开关公共端，开关输出为 `12V`，前往 TB6612 `VM` 和 5 V 降压输入。
- TB6612 `VCC`、C8T6 `5V` 和降压输出属于 `+5V`。
- MPU6050、OLED 和编码器使用 `3.3V`。
- 左右电机接口为 6P：`M- / GND / A / B / 3V3 / M+`。

## 打样前

- Gerber 必须重新运行 DRC 并确认 0 error。
- 核对最终板框不超过板厂优惠尺寸。
- 核对 M3 孔、电池焊盘和电机接口没有碰到板边。
- 确认接入的是最终版本 Gerber，而不是旧的中间版本。

Gerber 是设计记录；若后续修改 EasyEDA 工程，应重新导出并更新该文件。
