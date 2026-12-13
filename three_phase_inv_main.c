// $Copyright:
// Copyright (C) 2024 Texas Instruments Incorporated - http://www.ti.com/
//
// Redistribution and use in source and binary forms, with or without 
// modification, are permitted provided that the following conditions 
// are met:
// 
//   Redistributions of source code must retain the above copyright 
//   notice, this list of conditions and the following disclaimer.
// 
//   Redistributions in binary form must reproduce the above copyright
//   notice, this list of conditions and the following disclaimer in the 
//   documentation and/or other materials provided with the   
//   distribution.
// 
//   Neither the name of Texas Instruments Incorporated nor the names of
//   its contributors may be used to endorse or promote products derived
//   from this software without specific prior written permission.
// 
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS 
// "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT 
// LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
// A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT 
// OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, 
// SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT 
// LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
// DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
// THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT 
// (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE 
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
// $
//#############################################################################

#include "driverlib.h"
#include "device.h"
#include "board.h"
#include "c2000ware_libraries.h"
#include "function.h"
#include "key.h"
#include "vofa.h"
#include "serial_control.h"
#include "adc_timing_check.h"

uint8_t KeyNum = 0U;
// AdcResult 保存原始 12 位码，AdcConvert 保存已经换算的工程量。
volatile uint16_t AdcResult[10] = {0U};
#pragma DATA_SECTION(AdcConvert, "cla_shared")
volatile float32_t AdcConvert[CONTROL_ADC_SAMPLE_COUNT] = {0.0f};
static volatile uint16_t sampleSequence;
volatile bool AdcBusFault = true;

// 外部基准和模拟前端比例需按实板校准。
#define ADC_LSB_V       (3.0f / 4096.0f)
#define CURRENT_A_LSB   (ADC_LSB_V / 0.050f)
#define CURRENT_ZERO    2252.8f
#define LINE_V_LSB      (ADC_LSB_V * 33.649f)
#define BUS_V_LSB       (ADC_LSB_V * 24.696682f)

volatile uint32_t AdcInterruptOverflowCount = 0U;
volatile uint32_t AdcSocOverflowCount = 0U;

void main(void)
{
    uint16_t lastFrame = 0U;
    uint16_t sequence;

    // 先停 ePWM 时基，避免外设还未配置就产生采样和 PWM。
    Device_init();
    Device_initGPIO();
    Interrupt_initModule();
    Interrupt_initVectorTable();

    SysCtl_disablePeripheral(SYSCTL_PERIPH_CLK_TBCLKSYNC);
    Board_init();
    // 配置 CLA、SCI 和输出封锁。启动时功率桥保持关闭。
    Control_CLAInit();
    VOFA_Init();

    C2000Ware_libraries_init();
    GPIO_writePin(LED0, 0U);
    GPIO_writePin(LED1, 1U);
    Key_Open();

    EINT;
    ERTM;
    SysCtl_enablePeripheral(SYSCTL_PERIPH_CLK_TBCLKSYNC);

    while(1)
    {
        // 主循环处理低优先级通信，控制环在 ADC ISR/CLA 中运行。
        SerialControl_Poll();
        KeyNum = Key_GetNum();
        if(KeyNum == 1U) Control_SetEnabled(!WaveOutputFlag);

        // 每 200 次采样最多发一帧。若搬运中途发生新采样，下一轮重取。
        sequence = sampleSequence;
        if((uint16_t)(sequence - lastFrame) >= 200U)
        {
            VOFA_SetChannel(0U, AdcConvert[0]);
            VOFA_SetChannel(1U, AdcConvert[1]);
            VOFA_SetChannel(2U, AdcConvert[2]);
            VOFA_SetChannel(3U, AdcConvert[5]);
            VOFA_SetChannel(4U, AdcConvert[6]);
            VOFA_SetChannel(5U, AdcConvert[7]);
            if(sequence == sampleSequence)
            {
                lastFrame = sequence;
                VOFA_SendNonBlocking();
            }
        }
    }
}

// 1 kHz 定时器中断只负责按键消抖。
__interrupt void INT_myCPUTIMER0_ISR(void)
{
    Key_Tick();
    Interrupt_clearACKGroup(INT_myCPUTIMER0_INTERRUPT_ACK_GROUP);
}

// ADC ISR 搬运和换算采样数据，再触发 CLA 控制任务。
__interrupt void INT_myADCB_1_ISR(void)
{
    float32_t vAB;
    float32_t vBC;
    float32_t vCA;
    bool adcOverflow;
    uint16_t overflowA, overflowB, overflowC;

    GPIO_togglePin(TEST_GPIO);

    // 先检查上一帧 CLA 是否结束，再允许 CPU 改写共享采样缓冲区。
    if(Control_CLAIsBusy())
    {
        ClaTaskOverrunCount++;
        // 保持原有保护策略：CLA 来不及处理时封锁输出。
        Control_SetEnabled(false);
        ADC_clearInterruptStatus(myADCB_BASE, ADC_INT_NUMBER1);
        Interrupt_clearACKGroup(INTERRUPT_ACK_GROUP1);
        GPIO_togglePin(TEST_GPIO);
        return;
    }

    // ADCB SOC3 的中断说明本轮 ADCB 序列已完成。
    AdcResult[0] = ADC_readResult(ADCARESULT_BASE, ADC_SOC_NUMBER0); // IA
    AdcResult[1] = ADC_readResult(ADCARESULT_BASE, ADC_SOC_NUMBER1); // IB
    AdcResult[2] = ADC_readResult(ADCARESULT_BASE, ADC_SOC_NUMBER2); // IC
    AdcResult[3] = ADC_readResult(ADCBRESULT_BASE, ADC_SOC_NUMBER0); // VAB+
    AdcResult[4] = ADC_readResult(ADCBRESULT_BASE, ADC_SOC_NUMBER1); // VAB-
    AdcResult[5] = ADC_readResult(ADCBRESULT_BASE, ADC_SOC_NUMBER2); // VBC+
    AdcResult[6] = ADC_readResult(ADCBRESULT_BASE, ADC_SOC_NUMBER3); // VBC-
    AdcResult[7] = ADC_readResult(ADCCRESULT_BASE, ADC_SOC_NUMBER0); // VTEMP
    AdcResult[8] = ADC_readResult(ADCCRESULT_BASE, ADC_SOC_NUMBER1); // VDC
    AdcResult[9] = ADC_readResult(ADCCRESULT_BASE, ADC_SOC_NUMBER2); // IDC

    // 先把 ADC 码转换成安培/伏特，再交给 CLA。
    AdcConvert[0] = ((float32_t)AdcResult[0] - CURRENT_ZERO) * CURRENT_A_LSB; // 实际IA
    AdcConvert[1] = ((float32_t)AdcResult[1] - CURRENT_ZERO) * CURRENT_A_LSB; // 实际IB
    AdcConvert[2] = ((float32_t)AdcResult[2] - CURRENT_ZERO) * CURRENT_A_LSB; // 实际IC
    AdcConvert[3] = ((float32_t)AdcResult[3] - (float32_t)AdcResult[4]) * LINE_V_LSB; // 实际VAB
    AdcConvert[4] = ((float32_t)AdcResult[5] - (float32_t)AdcResult[6]) * LINE_V_LSB; // 实际VBC
    AdcConvert[8] = (float32_t)AdcResult[8] * BUS_V_LSB;

    vAB = AdcConvert[3];
    vBC = AdcConvert[4];
    vCA = -(vAB + vBC);
    AdcConvert[5] = (2.0f * vAB + vBC) / 3.0f; // VAN
    AdcConvert[6] = (vBC - vAB) / 3.0f;        // VBN
    AdcConvert[7] = (vCA - vBC) / 3.0f;        // VCN

    sampleSequence++;
    // ADCINT 溢出表示中断处理不够快，SOC 溢出表示新的采样请求未及时接收。
    AdcBusFault = (AdcResult[8] >= 4095U) || (AdcConvert[8] < CONTROL_MIN_VBUS_V);
    ADC_clearInterruptStatus(myADCB_BASE, ADC_INT_NUMBER1);
    adcOverflow = ADC_getInterruptOverflowStatus(myADCB_BASE, ADC_INT_NUMBER1);
    if(adcOverflow)
    {
        AdcInterruptOverflowCount++;
        ADC_clearInterruptOverflowStatus(myADCB_BASE, ADC_INT_NUMBER1);
        ADC_clearInterruptStatus(myADCB_BASE, ADC_INT_NUMBER1);
    }
    // SOC 溢出与 ADCINT 溢出是不同事件，分别统计并丢弃本帧。
    overflowA = HWREGH(myADCA_BASE + ADC_O_SOCOVF1);
    overflowB = HWREGH(myADCB_BASE + ADC_O_SOCOVF1);
    overflowC = HWREGH(myADCC_BASE + ADC_O_SOCOVF1);
    if((overflowA | overflowB | overflowC) != 0U)
    {
        AdcSocOverflowCount++;
        HWREGH(myADCA_BASE + ADC_O_SOCOVFCLR1) = overflowA;
        HWREGH(myADCB_BASE + ADC_O_SOCOVFCLR1) = overflowB;
        HWREGH(myADCC_BASE + ADC_O_SOCOVFCLR1) = overflowC;
        adcOverflow = true;
    }
    // 保护有效时才把这一帧提交给 CLA。
    Control_SubmitSample(!AdcBusFault && !adcOverflow);
    Interrupt_clearACKGroup(INTERRUPT_ACK_GROUP1);
    GPIO_togglePin(TEST_GPIO);
}
