#ifndef __FUNCTION_H
#define __FUNCTION_H

#include "board.h"

// 开环调制算法选择
#define OPEN_LOOP_MODULATION_SPWM      0U
#define OPEN_LOOP_MODULATION_SVPWM     1U

// 默认采用与仿真 zsi_spwm 一致的 min-max 零序注入算法
#ifndef OPEN_LOOP_MODULATION
#define OPEN_LOOP_MODULATION            OPEN_LOOP_MODULATION_SVPWM
#endif

// 开环参数，uq 使用相电压基波峰值，单位为 V
// 载波频率由当前系统时钟和 ePWM 周期寄存器自动计算
#define OPEN_LOOP_PWM_FREQ_HZ           ((float32_t)DEVICE_SYSCLK_FREQ / \
                                         (2.0f * (float32_t)myEPWM1_TBPRD))
#define OPEN_LOOP_UPDATE_FREQ_HZ        (2.0f * OPEN_LOOP_PWM_FREQ_HZ)
#define OPEN_LOOP_OUTPUT_FREQ_HZ        50.0f
#define OPEN_LOOP_VBUS_V                24.0f
#define OPEN_LOOP_TWO_PI                6.28318530717958647692f

#if OPEN_LOOP_MODULATION == OPEN_LOOP_MODULATION_SPWM
#define OPEN_LOOP_MODULATION_LIMIT      0.5f
#elif OPEN_LOOP_MODULATION == OPEN_LOOP_MODULATION_SVPWM
#define OPEN_LOOP_MODULATION_LIMIT      0.5773502691896258f
#else
#error "OPEN_LOOP_MODULATION 配置错误"
#endif

// 开环 q 轴电压目标，修改该变量即可调整输出电压幅值
extern volatile float32_t uq;

void EPWM_OutputDisable(void);
void EPWM_OutputEnable(void);
void OpenLoopRun(void);

#endif
