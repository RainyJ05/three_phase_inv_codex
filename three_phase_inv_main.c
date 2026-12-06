//#############################################################################
//
// FILE:   empty_driverlib_main.c
//
//! \addtogroup driver_example_list
//! <h1>Empty Project Example</h1> 
//!
//! This example is an empty project setup for Driverlib development.
//!
//
//#############################################################################
//
//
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

//
// Included Files
//
#include "driverlib.h"
#include "device.h"
#include "board.h"
#include "c2000ware_libraries.h"

#include "function.h"
#include "key.h"

// 全局变量
uint8_t KeyNum = 0;
bool WaveOutputFlag = 0; // 1-允许发波；0-禁止发波
volatile float32_t uq = 6.0f; // 开环 q 轴电压目标峰值，单位 V
int32_t AdcResult[8] = {0};   // ADC原始数据
float32_t AdcConvert[6] = {0}; // ADC转换为实际数据

//
// Main
//
void main(void)
{

    //
    // Initialize device clock and peripherals
    //
    Device_init();

    //
    // Disable pin locks and enable internal pull-ups.
    //
    Device_initGPIO();

    //
    // Initialize PIE and clear PIE registers. Disables CPU interrupts.
    //
    Interrupt_initModule();

    //
    // Initialize the PIE vector table with pointers to the shell Interrupt
    // Service Routines (ISR).
    //
    Interrupt_initVectorTable();

    // 关时钟
    SysCtl_disablePeripheral(SYSCTL_PERIPH_CLK_TBCLKSYNC);

    //
    // PinMux and Peripheral Initialization
    //
    Board_init();

    // 在开启 ePWM 时基前先关断三相桥臂
    EPWM_OutputDisable();

    // 开时钟
    SysCtl_enablePeripheral(SYSCTL_PERIPH_CLK_TBCLKSYNC);

    //
    // C2000Ware Library initialization
    //
    C2000Ware_libraries_init();

    // 上电默认禁止功率输出，等待按键启动
    GPIO_writePin(LED0, 0);
    GPIO_writePin(LED1, 1);

    //
    // Enable Global Interrupt (INTM) and real time interrupt (DBGM)
    //
    EINT;
    ERTM;

    Key_Open();

    while(1)
    {
        KeyNum = Key_GetNum();
        if(KeyNum == 1)
        {
            WaveOutputFlag = !WaveOutputFlag;

            if(WaveOutputFlag == 1)
            {
                EPWM_OutputEnable();
                GPIO_writePin(LED0, 1);
                GPIO_writePin(LED1, 0);
            }
            else
            {
                EPWM_OutputDisable();
                GPIO_writePin(LED0, 0);
                GPIO_writePin(LED1, 1);
            }
        }
    }
}

//定时器中断服务函数，1kHz
__interrupt void INT_myCPUTIMER0_ISR(void)
{
    // 计时开始
//    GPIO_togglePin(TEST_GPIO);

    Key_Tick();

    //清除中断标志位
    Interrupt_clearACKGroup(INT_myCPUTIMER0_INTERRUPT_ACK_GROUP);

    // 计时结束
//    GPIO_togglePin(TEST_GPIO);
}

// ADC转换完成中断服务函数
__interrupt void INT_myADCB_1_ISR(void)
{
    // 计时开始
    GPIO_togglePin(TEST_GPIO);

    // 获取转换结果
    // 三相相电流A/B/C
    AdcResult[0] = ADC_readResult(ADCARESULT_BASE, ADC_SOC_NUMBER0);
    AdcResult[1] = ADC_readResult(ADCARESULT_BASE, ADC_SOC_NUMBER1);
    AdcResult[2] = ADC_readResult(ADCARESULT_BASE, ADC_SOC_NUMBER2);

    // VAB+/VAB-
    AdcResult[3] = ADC_readResult(ADCBRESULT_BASE, ADC_SOC_NUMBER0);
    AdcResult[4] = ADC_readResult(ADCBRESULT_BASE, ADC_SOC_NUMBER1);

    // VBC+/VBC-
    AdcResult[5] = ADC_readResult(ADCBRESULT_BASE, ADC_SOC_NUMBER2);
    AdcResult[6] = ADC_readResult(ADCBRESULT_BASE, ADC_SOC_NUMBER3);

    // VTEMP
    AdcResult[7] = ADC_readResult(ADCCRESULT_BASE, ADC_SOC_NUMBER0);

    // ADC转换和校准
    AdcConvert[0] = (float32_t)(AdcResult[0] - 2253)/50*1000; // IA
    AdcConvert[1] = (float32_t)(AdcResult[1] - 2253)/50*1000; // IB
    AdcConvert[2] = (float32_t)(AdcResult[2] - 2253)/50*1000; // IC

    AdcConvert[3] = 3.0*( (float32_t)(AdcResult[3] - AdcResult[4])) / 4096 *33.649f + 2.3891f; // VAB
    AdcConvert[4] = 3.0*( (float32_t)(AdcResult[5] - AdcResult[6])) / 4096 *33.649f + 2.3891f; // VBC

    // 算法运行
    OpenLoopRun();

    // 清除中断标志位
    ADC_clearInterruptStatus(myADCB_BASE, ADC_INT_NUMBER1);

    // 检查ADC溢出
    if(true == ADC_getInterruptOverflowStatus(myADCB_BASE, ADC_INT_NUMBER1))
    {
        ADC_clearInterruptOverflowStatus(myADCB_BASE, ADC_INT_NUMBER1);
        ADC_clearInterruptStatus(myADCB_BASE, ADC_INT_NUMBER1);
    }

    // 响应中断向量组
    Interrupt_clearACKGroup(INTERRUPT_ACK_GROUP1);

    // 计时结束
    GPIO_togglePin(TEST_GPIO);
}

//
// End of File
//
