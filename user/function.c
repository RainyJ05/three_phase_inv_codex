#include "function.h"
#include <math.h>

// 开环电角度，算法在 ADCB 中断中以 40 kHz 更新
static float32_t OpenLoopTheta = 0.0f;

// 限制浮点数范围
static float32_t OpenLoopLimit(float32_t value, float32_t lower, float32_t upper)
{
    if(value < lower)
    {
        return lower;
    }
    if(value > upper)
    {
        return upper;
    }
    return value;
}

// 将占空比转换为当前 ePWM 的 CMPA 值
static uint16_t OpenLoopDutyToCompare(float32_t duty, uint16_t period)
{
    float32_t period_float = (float32_t)period;
    float32_t compare = (1.0f - OpenLoopLimit(duty, 0.0f, 1.0f)) * period_float;

    return (uint16_t)(compare + 0.5f);
}

void EPWM_OutputDisable(void)
{
    EALLOW;
    EPWM_forceTripZoneEvent(myEPWM1_BASE, EPWM_TZ_FORCE_EVENT_OST);
    EPWM_forceTripZoneEvent(myEPWM2_BASE, EPWM_TZ_FORCE_EVENT_OST);
    EPWM_forceTripZoneEvent(myEPWM3_BASE, EPWM_TZ_FORCE_EVENT_OST);
    EDIS;
}

void EPWM_OutputEnable(void)
{
    EALLOW;

    // 清除总闸
    EPWM_clearOneShotTripZoneFlag(myEPWM1_BASE, EPWM_TZ_OST_FLAG_OST1);
    EPWM_clearOneShotTripZoneFlag(myEPWM2_BASE, EPWM_TZ_OST_FLAG_OST1);
    EPWM_clearOneShotTripZoneFlag(myEPWM3_BASE, EPWM_TZ_OST_FLAG_OST1);

    // 清除通用 Trip-Zone 标志
    EPWM_clearTripZoneFlag(myEPWM1_BASE, (EPWM_TZ_INTERRUPT | EPWM_TZ_FLAG_OST));
    EPWM_clearTripZoneFlag(myEPWM2_BASE, (EPWM_TZ_INTERRUPT | EPWM_TZ_FLAG_OST));
    EPWM_clearTripZoneFlag(myEPWM3_BASE, (EPWM_TZ_INTERRUPT | EPWM_TZ_FLAG_OST));

    EDIS;
}

void OpenLoopRun(void)
{
    float32_t theta = OpenLoopTheta;
    float32_t uq_pu = uq / OPEN_LOOP_VBUS_V;
    float32_t valpha;
    float32_t vbeta;
    float32_t va;
    float32_t vb;
    float32_t vc;
    float32_t duty_a;
    float32_t duty_b;
    float32_t duty_c;
    float32_t vmax;
    float32_t vmin;
    float32_t vzero;

    // 过调制时限制电压矢量幅值，防止占空比越界
    uq_pu = OpenLoopLimit(uq_pu,
                          -OPEN_LOOP_MODULATION_LIMIT,
                          OPEN_LOOP_MODULATION_LIMIT);

    // 按仿真模型使用 q 轴电压目标进行逆 Park 变换
    valpha = -uq_pu * sinf(theta);
    vbeta = uq_pu * cosf(theta);

    // 逆 Clarke 变换得到三相调制波
    va = valpha;
    vb = -0.5f * valpha + 0.8660254037844386f * vbeta;
    vc = -0.5f * valpha - 0.8660254037844386f * vbeta;

#if OPEN_LOOP_MODULATION == OPEN_LOOP_MODULATION_SPWM
    // 正弦 PWM 不注入零序电压
    duty_a = 0.5f + va;
    duty_b = 0.5f + vb;
    duty_c = 0.5f + vc;
#else
    // min-max 零序注入与仿真 zsi_spwm 一致，等效于线性区 SVPWM
    vmax = va;
    vmin = va;

    if(vb > vmax)
    {
        vmax = vb;
    }
    if(vc > vmax)
    {
        vmax = vc;
    }
    if(vb < vmin)
    {
        vmin = vb;
    }
    if(vc < vmin)
    {
        vmin = vc;
    }

    vzero = -0.5f * (vmax + vmin);
    duty_a = 0.5f + va + vzero;
    duty_b = 0.5f + vb + vzero;
    duty_c = 0.5f + vc + vzero;
#endif

    // AQ 配置为上数比较置高、下数比较置低，所以 CMPA 与占空比反向
    EPWM_setCounterCompareValue(myEPWM1_BASE,
                                EPWM_COUNTER_COMPARE_A,
                                OpenLoopDutyToCompare(duty_a, myEPWM1_TBPRD));
    EPWM_setCounterCompareValue(myEPWM2_BASE,
                                EPWM_COUNTER_COMPARE_A,
                                OpenLoopDutyToCompare(duty_b, myEPWM2_TBPRD));
    EPWM_setCounterCompareValue(myEPWM3_BASE,
                                EPWM_COUNTER_COMPARE_A,
                                OpenLoopDutyToCompare(duty_c, myEPWM3_TBPRD));

    // 当前 SOCA 在零点和周期点各触发一次，因此每次步进为半个 PWM 周期
    OpenLoopTheta += OPEN_LOOP_TWO_PI * OPEN_LOOP_OUTPUT_FREQ_HZ /
                     OPEN_LOOP_UPDATE_FREQ_HZ;
    while(OpenLoopTheta >= OPEN_LOOP_TWO_PI)
    {
        OpenLoopTheta -= OPEN_LOOP_TWO_PI;
    }
    while(OpenLoopTheta < 0.0f)
    {
        OpenLoopTheta += OPEN_LOOP_TWO_PI;
    }

}
