#ifndef ADC_TIMING_CHECK_H
#define ADC_TIMING_CHECK_H

#include "board.h"
#include "control_shared.h"

// F28003x 数据手册 SPRSP61C 表 6-19，ADCCLK = SYSCLK / 2。
// 相邻采样间隔用 tEOC，最后一次结果锁存用 tLAT。
#define ADC_EOC_CYCLES       21UL
#define ADC_LATCH_CYCLES     23UL
#define ADC_SAMPLE_CYCLES    50UL
#define ADC_MAX_SOC_COUNT    4UL
#define ADC_LAST_RESULT_CYCLES \
    (ADC_MAX_SOC_COUNT * (ADC_SAMPLE_CYCLES + ADC_EOC_CYCLES) \
     + ADC_LATCH_CYCLES - ADC_EOC_CYCLES)

#if (DEVICE_SYSCLK_FREQ != CONTROL_SYSCLK_HZ) || (CONTROL_SYSCLK_HZ != 120000000UL)
#error "Review ADC timing and CLA time step after changing SYSCLK"
#endif
#if (myEPWM1_TBPRD != CONTROL_PWM_TBPRD) || (myEPWM2_TBPRD != myEPWM1_TBPRD) || \
    (myEPWM3_TBPRD != myEPWM1_TBPRD)
#error "PWM time bases must match the CLA time step"
#endif
// 120 MHz 下按较长的 AGPIO 最小采样窗 90 ns 向上取整。
#if (ADC_SAMPLE_CYCLES < 11UL) || (ADC_SAMPLE_CYCLES > 512UL)
#error "Invalid ADC acquisition window"
#endif
#if ADC_LAST_RESULT_CYCLES >= myEPWM1_TBPRD
#error "ADC sequence exceeds the half-period budget"
#endif

#endif
