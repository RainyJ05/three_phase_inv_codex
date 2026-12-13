# F280039C 三相逆变器

工程使用 CCS、C2000Ware 5.02 和 CLA2。上电时三相桥臂由 ePWM Trip Zone 封锁，默认开环，50 Hz，相电压峰值 6 V，电流设定初值 0 A。闭环启动前先设置电流。按键 1 和串口共用启停控制。

## 串口控制

SCIB 使用 GPIO22 发送、GPIO23 接收，115200 波特，8-N-1。每行一条 ASCII 命令，以 CR 或 LF 结束，大小写不限。参数是十进制非负数。非法命令、超范围值和超过 47 字符的行会被忽略，原设定保持不变。发送方向保留 VOFA+ JustFloat 六通道二进制数据，依次为三相电流和三相相电压，最高约 200 帧/秒，无文本回显。

| 命令 | 作用 |
| --- | --- |
| `MODE OPEN` | 开环。按实测母线电压归一化，默认 SVPWM。可在 `user/control_shared.h` 将 `OPEN_LOOP_MODULATION` 设为 `OPEN_LOOP_MODULATION_SPWM` |
| `MODE CVCC` | 电压外环、电流内环。实测电流超过设定时锁存切入恒流 |
| `MODE CC` | 直接使用恒流闭环，q 轴给定，d 轴给定为零 |
| `V 4.0` | 设置相电压有效值，接受 0–25 V，适用于 OPEN 和 CVCC 电压环 |
| `I 0.5` | 设置相电流有效值，接受 0–8 A，作为 CVCC 的限流值和 CC 的目标值 |
| `START` | 采样有效且已完成中性占空比更新后允许输出。重复启动不清除限流状态 |
| `STOP` | 封锁三相输出，取消启动请求 |

示例按顺序发送，数值仅展示命令格式。

```text
STOP
MODE CVCC
V 4.0
I 0.5
START
```

CLA 以每帧的 `sqrt(id² + iq²) / √2` 估算平衡正弦相电流有效值。该判据对瞬态和噪声敏感，未做整周期积分。超限当拍旁路电压外环，保留相位和电流环积分。电流回落后继续恒流，再发 `MODE CVCC` 或停机后重启可重新进入恒压。若仍超限会再次切换。开环不执行软件限流。恒流时电压指令不构成过压保护，轻载或断载可能使电压升高。串口范围是软件限制，实际输出受母线、负载和硬件额定值限制。

## 控制与采样

- `three_phase_inv_main.c` 在 ADCB SOC3 转换结束中断中读取 A/B/C 共 10 个结果。ADCC SOC1 的 ADCIN1 用作直流母线，SOC2 的 ADCIN2 暂只保存原始码。
- 母线换算暂按 `ADC码 × 3.0 / 4096 × 24.696682`，不再使用固定 24 V。外部基准 3.0 V、分压倍率、相电流零点 2252.8 码和灵敏度 50 mV/A、线电压倍率 33.649 均需实板校准。当前线电压采用差分换算，无附加偏置项。
- `user/function.c` 在 CLA 空闲时提交采样和参数。母线低于暂定的 5 V、母线满码、SOC 或 ADCINT 溢出、上次 CLA 任务仍忙时封锁输出。故障解除后需重新启动。运行中可观察 `AdcBusFault`、`AdcSocOverflowCount`、`AdcInterruptOverflowCount`、`ClaTaskOverrunCount`。
- `user/control_cla.cla` 的 Task 1 完成 dq 变换、PI、矢量限幅、调制和三相 CMPA 更新。电感、电阻、电容和 PI 参数为待验证初值。可观察 `g_controlMailbox.activeMode`、`currentLimitActive` 和 `measuredCurrentRms`。
- CLA 代码在 LS6/7，数据、常量和共享区在 LS4。Flash 启动先复制代码和常量。CCS 四套配置使用 F28003x 的 CLA 数学库和 ROM 符号库。仓库内 Flash 和 RAM 外设及构建文件快照已按文本同步，未运行 SysConfig 或构建工具。

## ADC 时序静态检查

在工程根目录运行 `python tools/check_adc_timing.py`。脚本检查时钟配置、两份外设快照、SOC 列表、采样窗、触发、ADC 中断源和 PWM 装载时机。依据 [TI F280039C 数据手册 SPRSP61C](https://www.ti.com/lit/ds/symlink/tms320f280039c.pdf) 第 6.13.3.2.1 节和表 6-19。

SYSCLK 为 120 MHz，ADCCLK 为 60 MHz。三组 ePWM 同时启动，上下计数，TBPRD 为 3000，载波 20 kHz。ePWM1 在零点、周期点各触发一次 SOCA，三相 CMPA 也在这两处装载。相邻触发间隔 25 µs。各 ADC 并行工作，每通道采样窗 50 SYSCLK，即 416.67 ns。相邻 SOC 的转换间隔计 21 SYSCLK，末次结果锁存计 23 SYSCLK。

| 模块 | SOC 数 | 从首个采样窗开始到末次 EOC | 末次结果锁存 |
| --- | ---: | ---: | ---: |
| ADCA | 3 | 213 周期 | 215 周期，1.792 µs |
| ADCB | 4 | 284 周期 | 286 周期，2.383 µs |
| ADCC | 3 | 213 周期 | 215 周期，1.792 µs |

最慢序列仍余 2714 SYSCLK，约 22.617 µs。ADCB 的末次结果在晚中断标志后 2 个 SYSCLK 锁存，ISR 先读 ADCA 再读 ADCB。静态预算未扣触发传播、CPU 响应和 CLA 运行时间。模拟输入阻抗及 RC 建立时间也须另行核验，尤其是设有 100 Ω 和 1000 pF 的 ADCB SOC0。

本次未编译、链接、烧录或上板验证。首次带功率前需在隔离、低压和限流条件下核对硬件保护、采样校准、传感器位置、相序、死区、PWM 极性、环路稳定性和最坏执行时间。
