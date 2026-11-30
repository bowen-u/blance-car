# 文档索引

| 文档 | 内容 |
| --- | --- |
| [hardware_design.md](hardware_design.md) | 器件选择、电源树、引脚、接口和 PCB 决策 |
| [control_theory.md](control_theory.md) | 互补滤波、串级 PID、状态机、安全保护和调参顺序 |
| [design_notes.md](design_notes.md) | 按模块整理的设计理由、公式、周期与工程防坑点 |
| [pid-learning-notes.md](pid-learning-notes.md) | PID 单元测试、积分饱和、条件抗饱和和 PWM 映射的学习记录 |
| [burn_incident.md](burn_incident.md) | 两次烧板事故、根因分析和新检查流程 |
| [mechanical.md](mechanical.md) | 实测尺寸、双层结构、重心和 IMU 安装 |

这些文档记录的是设计推理和实验过程，不代表所有参数已经通过整车验证。当前固件默认 PID 增益为 0，待 PCB 到货后继续调参。
