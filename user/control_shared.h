#ifndef CONTROL_SHARED_H
#define CONTROL_SHARED_H

#include <stdint.h>

#if defined(__TMS320C28XX_CLA__)
#include "CLAmath.h"
#else
#include "driverlib.h"
#endif

#define CONTROL_SYSCLK_HZ          120000000UL
#define CONTROL_PWM_TBPRD          3000U
#define CONTROL_MIN_VBUS_V         5.0f
#define CONTROL_SQRT2              1.41421356237f
#define OPEN_LOOP_MODULATION_SPWM  0U
#define OPEN_LOOP_MODULATION_SVPWM 1U
#ifndef OPEN_LOOP_MODULATION
#define OPEN_LOOP_MODULATION       OPEN_LOOP_MODULATION_SVPWM
#endif
#if (OPEN_LOOP_MODULATION != OPEN_LOOP_MODULATION_SPWM) && \
    (OPEN_LOOP_MODULATION != OPEN_LOOP_MODULATION_SVPWM)
#error "Invalid open-loop modulation"
#endif

// 控制模式由串口命令选择。
typedef enum
{
    CONTROL_LOOP_OPEN = 0U,
    CONTROL_LOOP_CVCC = 1U,
    CONTROL_LOOP_CC = 2U
} ControlLoopMode_t;

// CPU 与 CLA 之间通过共享 LS RAM 交换采样、参数和控制状态。
typedef struct
{
    // CPU 写入的采样值。
    float32_t ia;
    float32_t ib;
    float32_t ic;
    float32_t va;
    float32_t vb;
    float32_t vc;
    float32_t vbus;
    // CPU 写入的设定值和状态请求。
    float32_t voltageRefRms;
    float32_t currentCommandRms;
    uint16_t mode;
    uint16_t outputEnabled;
    uint16_t resetRequest;
    uint16_t reserved;  // 显式对齐后续 32 位浮点字段
    // 以下状态由 CLA 回写，CPU 只读取。
    float32_t measuredCurrentRms;
    uint16_t activeMode;
    uint16_t currentLimitActive;
} ControlMailbox_t;

extern volatile ControlMailbox_t g_controlMailbox;

// CLA Task 1 是唯一负责运行控制算法和更新 ePWM 比较值的入口。
__interrupt void Cla1Task1(void);

#endif
