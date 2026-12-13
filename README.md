# F280039C 三相逆变器工程学习指南

这份说明按“先看运行流程，再读算法，最后看芯片配置”的顺序介绍工程。建议第一次阅读时打开 CCS 工程，并对照下面的源码文件。

> 本工程包含功率变换控制代码。电压、电流比例和控制器参数尚需实物校准。首次带功率运行须由熟悉电力电子安全的人员，在隔离、低压、限流条件下进行。

## 一、工程要做什么

目标芯片为 TI TMS320F280039C。程序生成三相互补 PWM，并提供三种输出方式。

- OPEN 根据给定电压产生 50 Hz 波形，不根据输出电压反馈自动修正。
- CVCC 闭合电压调节环，由电流环驱动 PWM。电流超过设定值时转到恒流状态。
- CC 以设定电流作为目标值。

串口和按键都可以启停输出。母线电压来自 ADC 实测值，控制计算交由 CLA 执行。

### 先认识这些缩写

| 名称 | 在这个工程里的作用 |
|---|---|
| CPU / C28x | 执行主循环、外设中断、通信和保护判断的主处理器 |
| CLA | 与 CPU 协同工作的控制加速器，运行每次采样都要做的数学计算 |
| ADC | 把电流、电压模拟量转换成数字采样值 |
| ePWM | 生成三相互补 PWM。比较值 CMPA 决定占空比 |
| SCI / SCIB | UART 串口。接收文本命令，发送 VOFA+ 数据 |
| SOC | ADC 的一个采样转换槽。每个 SOC 有自己的输入通道和采样时间 |
| ADCINT1 | ADC 中断标志。本工程中由 ADCB SOC3 完成转换时触发 CPU 中断 |
| id、iq | 把交流正弦量变换到旋转坐标系后的两个分量，方便 PI 调节 |
| RMS / 峰值 | 正弦量有效值与峰值满足 峰值 = RMS × √2 |

## 二、从哪里开始读

建议按下面顺序阅读。

1. three_phase_inv_main.c：初始化、主循环和 ADC 中断。
2. user/function.c：CPU 怎样把新采样和设定值交给 CLA，以及输出怎样启停。
3. user/control_shared.h：CPU 和 CLA 共用的数据结构。
4. user/control_cla.cla：控制算法和 PWM 占空比计算。
5. user/serial_control.c：串口文本怎样变成设定值。
6. user/vofa.c：串口 FIFO、中断和环形缓冲区。
7. c2000.syscfg、CPU1_FLASH/syscfg/board.c：外设设置怎样生成。
8. 28003x_generic_flash_lnk.cmd、28003x_generic_ram_lnk.cmd：CPU 与 CLA 程序存放在哪块存储器。
9. tools/check_adc_timing.py：ADC 时序静态核查的假设和计算。

## 三、一轮控制是怎样运行的

    ePWM1 计数到零点或周期点
            │ SOCA
            ▼
    ADCA、ADCB、ADCC 并行采样 10 个 SOC
            │ ADCB SOC3 完成，产生 ADCINT1
            ▼
    CPU 的 INT_myADCB_1_ISR
      读取采样值 → 换算单位 → 检查 ADC/母线状态
            │ Control_SubmitSample()
            ▼
    共享采样缓冲区 AdcConvert[]
    共享邮箱 g_controlMailbox（设定值和状态）
            │ CLA_forceTasks(CLA1_BASE, CLA_TASKFLAG_1)
            ▼
    CLA Task 1
      坐标变换 → PI → 限幅 → 调制 → 更新三相 CMPA
            │ CMPA shadow 在 ePWM 零点或周期点装载
            └─────────────────────────────── 回到新一轮采样

**有两个不同的触发。**

- ePWM1 的 SOCA 是 ADC 的硬件触发源，要求 ADC 开始转换。
- CLA Task 1 配置为软件触发。CPU 处理中断并提交当前帧后，由 CLA_forceTasks() 启动 CLA。

所以 ADC 并不是直接触发 CLA。CPU 会先搬运 ADC 结果、换算单位和检查保护。CLA 运行时，CPU 主循环可以继续处理串口和 VOFA 数据。

ePWM 采用上下计数，TBPRD 为 3000，载波频率为 20 kHz。零点和周期点各产生一次 ADC 触发，因此 ADC 中断和 CLA 任务每秒更新约 40,000 次，间隔 25 µs。CMPA 在零点、周期点装载新比较值。

## 四、目录和文件各自负责什么

| 路径 | 阅读重点 |
|---|---|
| three_phase_inv_main.c | 初始化、主循环、ADC ISR、原始采样值到工程单位的换算 |
| user/function.c | CLA 初始化、CPU/CLA 邮箱、故障后封锁、启停控制 |
| user/control_shared.h | 运行模式、共享邮箱字段、时钟和 PWM 常量 |
| user/control_cla.cla | 开环、电压环、电流环、dq 变换、PI 和三相 PWM 更新 |
| user/serial_control.c/.h | 命令解析、输入范围和模式切换 |
| user/vofa.c/.h | SCIB 驱动、收发中断、JustFloat 帧、软件环形缓冲区 |
| user/key.c/.h | 按键扫描和消抖 |
| c2000.syscfg | ADC SOC、ePWM、SCI、引脚等 SysConfig 设置 |
| CPU1_FLASH/syscfg/、CPU1_RAM/syscfg/ | SysConfig 生成的初始化代码和配置快照 |
| 28003x_generic_flash_lnk.cmd | Flash 配置的 CPU 和 CLA 内存布局 |
| 28003x_generic_ram_lnk.cmd | RAM 调试配置的 CPU 和 CLA 内存布局 |
| CPU1_FLASH/、CPU1_RAM/ 中的 Makefile | CCS 配置使用的源文件、CLA 文件和链接库 |

Flash 和 RAM 是两套 CCS 配置。CPU1_LAUNCHXL_FLASH/RAM 是另一组启动板配置。调整工程结构时，应核对 CCS 配置、对应的生成快照和链接命令文件。

## 五、控制模式与串口操作

SCIB 使用 GPIO22 发送、GPIO23 接收，115200 波特，8 个数据位、无校验、1 个停止位。每行一条命令，以回车或换行结束，命令大小写不限。

| 命令 | 含义 |
|---|---|
| MODE OPEN | 开环波形，默认 SVPWM |
| MODE CVCC | 恒压模式，超过电流设定后转入恒流 |
| MODE CC | 恒流模式 |
| V 4.0 | 设置相电压有效值，范围 0–25 V |
| I 0.5 | 设置相电流有效值，范围 0–8 A |
| START | ADC 读数有效后启动输出 |
| STOP | 立即封锁 PWM 输出 |

命令格式示例，数值不是经过安全验证的建议设定：

    STOP
    MODE CVCC
    V 4.0
    I 0.5
    START

设置电压、电流或模式不会自动启动。上电默认 OPEN，电压峰值初值 6 V，电流目标初值 0 A。使用闭环前，按设备要求先设置 I，再选择模式，最后发 START。按键 1 与 START / STOP 共用启停逻辑。命令只能输入非负数，超范围和格式错误的行会被忽略。

### 三种控制方式

**OPEN 开环。** 用设定电压峰值除以实测母线电压得到调制量。母线改变时会重新归一化，但程序不根据输出电压反馈调幅。开环没有软件电流限制。

**CVCC 恒压/限流。** 外电压环将电压误差转换为电流目标，内电流环再将电流误差转换为电压指令。电流目标向量受设定电流限制。当估算的电流有效值超过设定值，状态立即锁存到 CC。

**CC 恒流。** 电流有效值目标送到 q 轴电流环，d 轴目标为零。电流方向由 dq 轴定义和传感器接线决定。恒流模式没有额外的软件输出电压上限，轻载或开路时可能产生较高输出电压。

CVCC 超限判断使用每帧的 sqrt(id² + iq²) / √2 估算平衡正弦相电流有效值，不是整周期 RMS 滤波器，会受噪声和不平衡影响。切入恒流后会保持该状态；停止后重启或重新发送 MODE CVCC 会复位状态。若负载仍导致电流超限，可能再次切入恒流。

### VOFA+ 数据

串口发送方向使用 JustFloat 二进制帧，没有文本回显。当前发送 7 个 float 通道，每帧后接 JustFloat 帧尾。

| 通道 | 内容 | 单位 |
|---:|---|---|
| 0–2 | IA、IB、IC | A |
| 3–5 | VAN、VBN、VCN | V |
| 6 | 直流母线电压 VDC | V |

主循环每累计 200 次采样最多排入一帧，约 200 帧/秒。RX 中断把接收字节放进环形缓冲区，再由主循环解析。发送时主循环将整帧放入缓冲区，TX 中断分批填充 SCI FIFO。若接收丢字节，解析器会丢弃残缺行，等待下一行重新同步。

## 六、从 ADC 码值到物理量

CPU 的 ADC ISR 位于 three_phase_inv_main.c。

- ADCA SOC0–2 读取三相电流 IA、IB、IC。
- ADCB SOC0–3 分别读取 VAB+、VAB−、VBC+、VBC−，通过差分换算出两路线电压，再推导三相相电压。
- ADCC SOC0 读温度输入码。ADCC SOC1 的 ADCIN1 读直流母线。SOC2 的 ADCIN2 目前仅保存原始码。
- AdcResult[] 是 ADC 原始码值；AdcConvert[] 是换算后的安培或伏特。

换算宏位于 three_phase_inv_main.c。

| 宏 | 含义 |
|---|---|
| CURRENT_ZERO | 电流传感器的零电流 ADC 偏置码 |
| CURRENT_A_LSB | 每个 ADC 码代表多少安培 |
| LINE_V_LSB | 差分线电压换算比例 |
| BUS_V_LSB | 直流母线分压换算比例 |

目前采用外部 3.0 V 参考、50 mV/A、电压倍率 33.649 和母线分压倍率 24.696682 进行换算。这些是待实物校准的假定值。线电压换算没有附加偏置。不要把这些数值当作已验证的硬件标定数据。

AdcBusFault 将母线 ADC 满码或换算电压低于 5 V 视为无效。这是启动和采样流程的条件，不是完整的母线过压保护。

## 七、CPU 和 CLA 如何分工

CPU 将转换后的采样结果写入 `AdcConvert[]`，将设定值和状态请求写入 `g_controlMailbox`。`AdcConvert[]` 和邮箱都位于 CPU/CLA 共用的 LS RAM。

ADC ISR 在写入 `AdcConvert[]` 前检查 CLA Task 1 是否待执行或正在运行。如果 CLA 还没有处理完上一帧，CPU 不改写共享采样缓冲区，并增加 `ClaTaskOverrunCount`。有效帧写入设定值后，CPU 触发 Task 1。这样 CLA 读取的就是 ADC ISR 刚刚转换完成的同一份数据。

在 user/control_cla.cla 中按以下顺序阅读 CLA_RunClosedLoop()。

1. CLA_AbcToDq() 把三相电流和电压变换成 d/q 分量。
2. 电压 PI 产生电流目标，目标向量不超过设定电流。
3. 超流时把 activeMode 锁存为 CC。
4. 电流 PI 计算 vd/vq 电压指令，并加入电压前馈和交叉耦合补偿。
5. CLA_LimitVector() 限制电压向量，避免超过线性调制范围。
6. 积分器用限幅前后的差值做抗积分饱和修正。
7. CLA_WriteVoltage() 做逆 dq 变换和零序注入，更新三相 CMPA。

PI 系数、电感、电阻和电容是算法参数，不是芯片自动测量出的硬件参数。它们需结合功率级、传感器比例和采样周期调试。CPU 不等待 CLA 完成。CLA 最坏执行时间仍需在芯片上测量，并与每 25 µs 的任务间隔比较。静态检查和阅读代码无法替代芯片上的实时测量。

## 八、Flash、RAM 与链接文件

链接命令文件决定代码和变量存放地址。CPU 代码与堆栈使用 CPU 可访问的 RAM 或 Flash 区域。CLA 程序必须放在配置为 CLA program 的 LS RAM 中。

- Flash 配置中，CLA 程序从 Flash 加载，启动时复制到 LS6/7。
- RAM 调试配置中，调试器直接把 CLA 程序载入 LS6/7。
- LS4 用作 CLA 数据、CLA 数学常量及 CPU/CLA 共享邮箱的区域。
- function.c 中的 MemCfg_setCLAMemType() 设置 LS RAM 由 CLA 当作程序区还是数据区。

读链接文件时先看 MEMORY，它命名物理 RAM/Flash 地址；再看 SECTIONS，它把 .text、Cla1Prog、.const_cla 等段分配到内存。RAM 和 Flash 配置的加载方式不同。

## 九、ADC 采样时序静态检查

在工程根目录运行：

    python tools/check_adc_timing.py

脚本不调用编译器。它核对系统时钟、SysConfig 与两份生成快照、SOC 通道/触发/采样窗、PWM 触发节拍和 CMPA 装载方式。改动 ADC、ePWM 或 SYSCLK 后，应重新运行。

当前 SYSCLK 为 120 MHz、ADCCLK 为 60 MHz、每个 SOC 采样窗为 50 SYSCLK（416.67 ns），ePWM1 上下计数，TBPRD 为 3000。TI 数据手册 SPRSP61C 表 6-19 给出该 ADC 时钟下相邻转换间隔约 21 SYSCLK，末次结果锁存按 23 SYSCLK 估算。

| ADC 模块 | SOC 数 | 估算锁存时间 | 换算时间 |
|---|---:|---:|---:|
| ADCA | 3 | 215 SYSCLK | 1.792 µs |
| ADCB | 4 | 286 SYSCLK | 2.383 µs |
| ADCC | 3 | 215 SYSCLK | 1.792 µs |

ADC 每 25 µs 触发一次，静态序列预算没有超出下一次触发。剩余时间还须包括触发传播、CPU 中断、CLA 执行、PWM 写入和模拟输入建立。尤其要核实 ADCB SOC0 的前端阻抗和 RC 滤波能否在采样窗内稳定。

脚本通过只表示配置匹配和静态周期估算通过。它不能检查 CLA 执行周期、编译器代码生成、真实模拟建立时间或目标板状态。

## 十、建议的学习和调试步骤

1. 在 three_phase_inv_main.c 找到 main()，理清 Device_init()、Board_init()、Control_CLAInit() 和 EINT 的顺序。
2. 找到 INT_myADCB_1_ISR()，对照 SOC 编号、注释和 AdcConvert[] 的单位。
3. 找到 `Control_CLAIsBusy()` 和 `CLA_forceTasks()`，确认 CPU 在何处保护共享采样缓冲区、提交设定值和触发 CLA。
4. 从 Cla1Task1() 进入，先看停机条件，再看 OPEN 分支和 CLA_RunClosedLoop()。
5. 在 `SerialControl_Execute()` 找一条 `V 4.0` 命令，追踪它如何调用 `Control_SetVoltage()`，以及设定如何在下一次 ADC 中断复制到共享邮箱。
6. 查看链接文件中的 Cla1Prog 和 .const_cla，理解加载位置与运行位置的区别。
7. 修改采样时序或 SOC 后运行静态检查，对照脚本检查的 SysConfig 和生成文件。

CCS 调试器中可以观察 AdcResult[]、AdcConvert[]、g_controlMailbox、AdcBusFault、AdcSocOverflowCount、AdcInterruptOverflowCount 和 ClaTaskOverrunCount。先确认变量由 CPU 还是 CLA 写入。频繁刷新调试窗口也可能影响实时性。

## 十一、验证范围与安全注意事项

本次整理没有经过编译、链接、烧录或实板验证。ADC 静态检查只覆盖配置匹配和转换时间估算。仍需确认：

- 电流零点、传感器灵敏度、母线分压和线电压前端的实际比例。
- 相序、dq 坐标方向、PWM 极性、死区和门极驱动行为。
- PI 参数、限流过渡、不平衡负载和断载时的控制稳定性。
- CLA 最坏运行周期及 ADC ISR 能否在下次采样前及时处理。
- 母线过压、短路、过流、驱动故障和急停等硬件保护。

进入闭环前先设置合适的 I，并检查传感器校准和硬件保护。在隔离、限流、低压条件下逐步验证。没有确认恒流状态的输出电压范围前，不要连接可能被过压损坏的负载。
