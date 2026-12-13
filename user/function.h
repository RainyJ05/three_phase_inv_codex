#ifndef FUNCTION_H
#define FUNCTION_H

#include "board.h"
#include "control_shared.h"

extern volatile bool WaveOutputFlag;
extern volatile uint32_t ClaTaskOverrunCount;

void Control_CLAInit(void);
// 下面四个接口只更新 CPU 侧请求或启动条件。
void Control_SetMode(ControlLoopMode_t mode);
void Control_SetVoltage(float32_t volts);
void Control_SetCurrent(float32_t amps);
void Control_SetEnabled(bool enable);
void Control_SubmitSample(const volatile float32_t samples[], bool valid);

#endif
