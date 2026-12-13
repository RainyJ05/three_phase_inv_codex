#include "function.h"
#include <string.h>

// 控制邮箱与 CLA 共享，分配到 CPU 和 CLA 均可访问的 LS4。
#pragma DATA_SECTION(g_controlMailbox, "cla_shared")
volatile ControlMailbox_t g_controlMailbox;

// 主循环只更改 CPU 侧请求。ADC 中断在任务空闲时一次性提交到共享区。
static volatile uint16_t requestedMode = CONTROL_LOOP_OPEN;
static volatile float32_t requestedVoltage = 6.0f / CONTROL_SQRT2;
static volatile float32_t requestedCurrent = 0.0f;
static volatile bool modeChanged = true;
static volatile bool startRequested;
static volatile bool sampleValid;
static volatile bool neutralSubmitted;
volatile bool WaveOutputFlag;
volatile uint32_t ClaTaskOverrunCount;

static void EPWM_OutputDisable(void);
static void EPWM_OutputEnable(void);

void Control_CLAInit(void)
{
    // Flash 模式先把 CLA 程序和常量搬到 RAM，再切换 LS RAM 权限。
#if defined(_FLASH)
    extern uint32_t Cla1ProgLoadStart, Cla1ProgLoadSize, Cla1ProgRunStart;
    extern uint32_t Cla1ConstLoadStart, Cla1ConstLoadSize, Cla1ConstRunStart;
#endif
    EPWM_OutputDisable();
#if defined(_FLASH)
    // Flash 启动先复制代码和常量。RAM 调试时由加载器直接放入运行区。
    memcpy(&Cla1ProgRunStart, &Cla1ProgLoadStart, (uint32_t)&Cla1ProgLoadSize);
    memcpy(&Cla1ConstRunStart, &Cla1ConstLoadStart, (uint32_t)&Cla1ConstLoadSize);
#endif
    MemCfg_setLSRAMControllerSel(MEMCFG_SECT_LS4, MEMCFG_LSRAMCONTROLLER_CPU_CLA1);
    MemCfg_setCLAMemType(MEMCFG_SECT_LS4, MEMCFG_CLA_MEM_DATA);
    MemCfg_setLSRAMControllerSel(MEMCFG_SECT_LS6, MEMCFG_LSRAMCONTROLLER_CPU_CLA1);
    MemCfg_setLSRAMControllerSel(MEMCFG_SECT_LS7, MEMCFG_LSRAMCONTROLLER_CPU_CLA1);
    MemCfg_setCLAMemType(MEMCFG_SECT_LS6, MEMCFG_CLA_MEM_PROGRAM);
    MemCfg_setCLAMemType(MEMCFG_SECT_LS7, MEMCFG_CLA_MEM_PROGRAM);

    // CLA 只直接更新 ePWM 比较值，其他外设仍由 CPU 控制。
    SysCtl_setPeripheralAccessControl(SYSCTL_ACCESS_EPWM1, SYSCTL_ACCESS_CLA1,
                                      SYSCTL_ACCESS_FULL);
    SysCtl_setPeripheralAccessControl(SYSCTL_ACCESS_EPWM2, SYSCTL_ACCESS_CLA1,
                                      SYSCTL_ACCESS_FULL);
    SysCtl_setPeripheralAccessControl(SYSCTL_ACCESS_EPWM3, SYSCTL_ACCESS_CLA1,
                                      SYSCTL_ACCESS_FULL);

#pragma diag_suppress=770
    CLA_mapTaskVector(CLA1_BASE, CLA_MVECT_1, (uint16_t)&Cla1Task1);
#pragma diag_warning=770
    CLA_setTriggerSource(CLA_TASK_1, CLA_TRIGGER_SOFTWARE);
    CLA_clearTaskFlags(CLA1_BASE, CLA_TASKFLAG_1);
    CLA_enableTasks(CLA1_BASE, CLA_TASKFLAG_1);

    g_controlMailbox.activeMode = CONTROL_LOOP_OPEN;
    g_controlMailbox.currentLimitActive = 0U;
    g_controlMailbox.measuredCurrentRms = 0.0f;
}

static void EPWM_OutputDisable(void)
{
    // OST 会立即把三相输出拉到 Trip Zone 配置的安全电平。
    EPWM_forceTripZoneEvent(myEPWM1_BASE, EPWM_TZ_FORCE_EVENT_OST);
    EPWM_forceTripZoneEvent(myEPWM2_BASE, EPWM_TZ_FORCE_EVENT_OST);
    EPWM_forceTripZoneEvent(myEPWM3_BASE, EPWM_TZ_FORCE_EVENT_OST);
    GPIO_writePin(LED0, 0U);
    GPIO_writePin(LED1, 1U);
    WaveOutputFlag = false;
    neutralSubmitted = false;
}

static void EPWM_OutputEnable(void)
{
    // 解除 OST 后，下一次 CMPA 装载才会产生正常 PWM。
    EPWM_clearOneShotTripZoneFlag(myEPWM1_BASE, EPWM_TZ_OST_FLAG_OST1);
    EPWM_clearOneShotTripZoneFlag(myEPWM2_BASE, EPWM_TZ_OST_FLAG_OST1);
    EPWM_clearOneShotTripZoneFlag(myEPWM3_BASE, EPWM_TZ_OST_FLAG_OST1);
    EPWM_clearTripZoneFlag(myEPWM1_BASE, (EPWM_TZ_INTERRUPT | EPWM_TZ_FLAG_OST));
    EPWM_clearTripZoneFlag(myEPWM2_BASE, (EPWM_TZ_INTERRUPT | EPWM_TZ_FLAG_OST));
    EPWM_clearTripZoneFlag(myEPWM3_BASE, (EPWM_TZ_INTERRUPT | EPWM_TZ_FLAG_OST));
    GPIO_writePin(LED0, 1U);
    GPIO_writePin(LED1, 0U);
    WaveOutputFlag = true;
}

void Control_SetMode(ControlLoopMode_t mode)
{
    // 串口/按键只写请求值，真正复制到 CLA 邮箱发生在 ADC ISR。
    bool masked = Interrupt_disableGlobal();
    requestedMode = (uint16_t)mode;
    modeChanged = true;
    if(!masked) Interrupt_enableGlobal();
}

void Control_SetVoltage(float32_t volts)
{
    bool masked = Interrupt_disableGlobal();
    requestedVoltage = volts;
    if(!masked) Interrupt_enableGlobal();
}

void Control_SetCurrent(float32_t amps)
{
    bool masked = Interrupt_disableGlobal();
    requestedCurrent = amps;
    if(!masked) Interrupt_enableGlobal();
}

void Control_SetEnabled(bool enable)
{
    bool masked = Interrupt_disableGlobal();
    startRequested = enable && sampleValid;
    if(!enable)
    {
        EPWM_OutputDisable();
    }
    if(!masked) Interrupt_enableGlobal();
}

void Control_SubmitSample(const volatile float32_t samples[], bool valid)
{
    // 先查待执行标志，再查运行标志，覆盖任务刚刚开始的情况。
    bool busy = CLA_getPendingTaskFlag(CLA1_BASE, CLA_TASK_1) ||
                CLA_getTaskRunStatus(CLA1_BASE, CLA_TASK_1);
    sampleValid = valid && !busy;
    if(!sampleValid)
    {
        startRequested = false;
        if(WaveOutputFlag) EPWM_OutputDisable();
        if(busy)
        {
            ClaTaskOverrunCount++;
            neutralSubmitted = false;
            return;
        }
    }

    // 首次启动先提交中性占空比，下一帧确认任务正常后再解除封锁。
    if(startRequested && !WaveOutputFlag && neutralSubmitted)
    {
        EPWM_OutputEnable();
    }

    // 这段复制必须在触发 CLA 前完成，避免 CLA 读到半帧数据。
    g_controlMailbox.ia = samples[0];
    g_controlMailbox.ib = samples[1];
    g_controlMailbox.ic = samples[2];
    g_controlMailbox.va = samples[5];
    g_controlMailbox.vb = samples[6];
    g_controlMailbox.vc = samples[7];
    g_controlMailbox.vbus = samples[8];
    g_controlMailbox.voltageRefRms = requestedVoltage;
    g_controlMailbox.currentCommandRms = requestedCurrent;
    g_controlMailbox.mode = requestedMode;
    g_controlMailbox.resetRequest = modeChanged ? 1U : 0U;
    g_controlMailbox.outputEnabled = WaveOutputFlag ? 1U : 0U;
    modeChanged = false;
    neutralSubmitted = !WaveOutputFlag;
    CLA_forceTasks(CLA1_BASE, CLA_TASKFLAG_1);
}
