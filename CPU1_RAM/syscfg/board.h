/*
 * Copyright (c) 2020 Texas Instruments Incorporated - http://www.ti.com
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * *  Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * *  Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * *  Neither the name of Texas Instruments Incorporated nor the names of
 *    its contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 */

#ifndef BOARD_H
#define BOARD_H

//*****************************************************************************
//
// If building with a C++ compiler, make all of the definitions in this header
// have a C binding.
//
//*****************************************************************************
#ifdef __cplusplus
extern "C"
{
#endif

//
// Included Files
//

#include "driverlib.h"
#include "device.h"

//*****************************************************************************
//
// PinMux Configurations
//
//*****************************************************************************

//
// ANALOG -> myANALOGPinMux0 Pinmux
//

//
// EPWM1 -> myEPWM1 Pinmux
//
//
// EPWM1_A - GPIO Settings
//
#define GPIO_PIN_EPWM1_A 0
#define myEPWM1_EPWMA_GPIO 0
#define myEPWM1_EPWMA_PIN_CONFIG GPIO_0_EPWM1_A
//
// EPWM1_B - GPIO Settings
//
#define GPIO_PIN_EPWM1_B 1
#define myEPWM1_EPWMB_GPIO 1
#define myEPWM1_EPWMB_PIN_CONFIG GPIO_1_EPWM1_B

//
// EPWM2 -> myEPWM2 Pinmux
//
//
// EPWM2_A - GPIO Settings
//
#define GPIO_PIN_EPWM2_A 2
#define myEPWM2_EPWMA_GPIO 2
#define myEPWM2_EPWMA_PIN_CONFIG GPIO_2_EPWM2_A
//
// EPWM2_B - GPIO Settings
//
#define GPIO_PIN_EPWM2_B 3
#define myEPWM2_EPWMB_GPIO 3
#define myEPWM2_EPWMB_PIN_CONFIG GPIO_3_EPWM2_B

//
// EPWM3 -> myEPWM3 Pinmux
//
//
// EPWM3_A - GPIO Settings
//
#define GPIO_PIN_EPWM3_A 14
#define myEPWM3_EPWMA_GPIO 14
#define myEPWM3_EPWMA_PIN_CONFIG GPIO_14_EPWM3_A
//
// EPWM3_B - GPIO Settings
//
#define GPIO_PIN_EPWM3_B 15
#define myEPWM3_EPWMB_GPIO 15
#define myEPWM3_EPWMB_PIN_CONFIG GPIO_15_EPWM3_B
//
// GPIO50 - GPIO Settings
//
#define TEST_GPIO_GPIO_PIN_CONFIG GPIO_50_GPIO50
//
// GPIO31 - GPIO Settings
//
#define LED0_GPIO_PIN_CONFIG GPIO_31_GPIO31
//
// GPIO34 - GPIO Settings
//
#define LED1_GPIO_PIN_CONFIG GPIO_34_GPIO34
//
// GPIO57 - GPIO Settings
//
#define KEY0_GPIO_PIN_CONFIG GPIO_57_GPIO57
//
// GPIO58 - GPIO Settings
//
#define KEY1_GPIO_PIN_CONFIG GPIO_58_GPIO58
//
// GPIO59 - GPIO Settings
//
#define KEY2_GPIO_PIN_CONFIG GPIO_59_GPIO59

//
// SCIB -> mySCIB Pinmux
//
//
// SCIB_RX - GPIO Settings
//
#define GPIO_PIN_SCIB_RX 23
#define mySCIB_SCIRX_GPIO 23
#define mySCIB_SCIRX_PIN_CONFIG GPIO_23_SCIB_RX
//
// SCIB_TX - GPIO Settings
//
#define GPIO_PIN_SCIB_TX 22
#define mySCIB_SCITX_GPIO 22
#define mySCIB_SCITX_PIN_CONFIG GPIO_22_SCIB_TX

//*****************************************************************************
//
// ADC Configurations
//
//*****************************************************************************
#define myADCA_BASE ADCA_BASE
#define myADCA_RESULT_BASE ADCARESULT_BASE
#define myADCA_SOC0 ADC_SOC_NUMBER0
#define myADCA_FORCE_SOC0 ADC_FORCE_SOC0
#define myADCA_SAMPLE_WINDOW_SOC0 416.6666666666667
#define myADCA_TRIGGER_SOURCE_SOC0 ADC_TRIGGER_EPWM1_SOCA
#define myADCA_CHANNEL_SOC0 ADC_CH_ADCIN0
#define myADCA_SOC1 ADC_SOC_NUMBER1
#define myADCA_FORCE_SOC1 ADC_FORCE_SOC1
#define myADCA_SAMPLE_WINDOW_SOC1 416.6666666666667
#define myADCA_TRIGGER_SOURCE_SOC1 ADC_TRIGGER_EPWM1_SOCA
#define myADCA_CHANNEL_SOC1 ADC_CH_ADCIN1
#define myADCA_SOC2 ADC_SOC_NUMBER2
#define myADCA_FORCE_SOC2 ADC_FORCE_SOC2
#define myADCA_SAMPLE_WINDOW_SOC2 416.6666666666667
#define myADCA_TRIGGER_SOURCE_SOC2 ADC_TRIGGER_EPWM1_SOCA
#define myADCA_CHANNEL_SOC2 ADC_CH_ADCIN2
void myADCA_init();

#define myADCB_BASE ADCB_BASE
#define myADCB_RESULT_BASE ADCBRESULT_BASE
#define myADCB_SOC0 ADC_SOC_NUMBER0
#define myADCB_FORCE_SOC0 ADC_FORCE_SOC0
#define myADCB_SAMPLE_WINDOW_SOC0 416.6666666666667
#define myADCB_TRIGGER_SOURCE_SOC0 ADC_TRIGGER_EPWM1_SOCA
#define myADCB_CHANNEL_SOC0 ADC_CH_ADCIN0
#define myADCB_SOC1 ADC_SOC_NUMBER1
#define myADCB_FORCE_SOC1 ADC_FORCE_SOC1
#define myADCB_SAMPLE_WINDOW_SOC1 416.6666666666667
#define myADCB_TRIGGER_SOURCE_SOC1 ADC_TRIGGER_EPWM1_SOCA
#define myADCB_CHANNEL_SOC1 ADC_CH_ADCIN1
#define myADCB_SOC2 ADC_SOC_NUMBER2
#define myADCB_FORCE_SOC2 ADC_FORCE_SOC2
#define myADCB_SAMPLE_WINDOW_SOC2 416.6666666666667
#define myADCB_TRIGGER_SOURCE_SOC2 ADC_TRIGGER_EPWM1_SOCA
#define myADCB_CHANNEL_SOC2 ADC_CH_ADCIN2
#define myADCB_SOC3 ADC_SOC_NUMBER3
#define myADCB_FORCE_SOC3 ADC_FORCE_SOC3
#define myADCB_SAMPLE_WINDOW_SOC3 416.6666666666667
#define myADCB_TRIGGER_SOURCE_SOC3 ADC_TRIGGER_EPWM1_SOCA
#define myADCB_CHANNEL_SOC3 ADC_CH_ADCIN3
void myADCB_init();

#define myADCC_BASE ADCC_BASE
#define myADCC_RESULT_BASE ADCCRESULT_BASE
#define myADCC_SOC0 ADC_SOC_NUMBER0
#define myADCC_FORCE_SOC0 ADC_FORCE_SOC0
#define myADCC_SAMPLE_WINDOW_SOC0 416.6666666666667
#define myADCC_TRIGGER_SOURCE_SOC0 ADC_TRIGGER_EPWM1_SOCA
#define myADCC_CHANNEL_SOC0 ADC_CH_ADCIN0
#define myADCC_SOC1 ADC_SOC_NUMBER1
#define myADCC_FORCE_SOC1 ADC_FORCE_SOC1
#define myADCC_SAMPLE_WINDOW_SOC1 416.6666666666667
#define myADCC_TRIGGER_SOURCE_SOC1 ADC_TRIGGER_EPWM1_SOCA
#define myADCC_CHANNEL_SOC1 ADC_CH_ADCIN1
#define myADCC_SOC2 ADC_SOC_NUMBER2
#define myADCC_FORCE_SOC2 ADC_FORCE_SOC2
#define myADCC_SAMPLE_WINDOW_SOC2 416.6666666666667
#define myADCC_TRIGGER_SOURCE_SOC2 ADC_TRIGGER_EPWM1_SOCA
#define myADCC_CHANNEL_SOC2 ADC_CH_ADCIN2
void myADCC_init();


//*****************************************************************************
//
// ASYSCTL Configurations
//
//*****************************************************************************

//*****************************************************************************
//
// CPUTIMER Configurations
//
//*****************************************************************************
#define myCPUTIMER0_BASE CPUTIMER0_BASE
void myCPUTIMER0_init();

//*****************************************************************************
//
// EPWM Configurations
//
//*****************************************************************************
#define myEPWM1_BASE EPWM1_BASE
#define myEPWM1_TBPRD 3000
#define myEPWM1_COUNTER_MODE EPWM_COUNTER_MODE_UP_DOWN
#define myEPWM1_TBPHS 0
#define myEPWM1_CMPA 1499
#define myEPWM1_CMPB 0
#define myEPWM1_CMPC 0
#define myEPWM1_CMPD 0
#define myEPWM1_DBRED 12
#define myEPWM1_DBFED 12
#define myEPWM1_TZA_ACTION EPWM_TZ_ACTION_LOW
#define myEPWM1_TZB_ACTION EPWM_TZ_ACTION_LOW
#define myEPWM1_INTERRUPT_SOURCE EPWM_INT_TBCTR_DISABLED
#define myEPWM2_BASE EPWM2_BASE
#define myEPWM2_TBPRD 3000
#define myEPWM2_COUNTER_MODE EPWM_COUNTER_MODE_UP_DOWN
#define myEPWM2_TBPHS 0
#define myEPWM2_CMPA 1499
#define myEPWM2_CMPB 0
#define myEPWM2_CMPC 0
#define myEPWM2_CMPD 0
#define myEPWM2_DBRED 12
#define myEPWM2_DBFED 12
#define myEPWM2_TZA_ACTION EPWM_TZ_ACTION_LOW
#define myEPWM2_TZB_ACTION EPWM_TZ_ACTION_LOW
#define myEPWM2_INTERRUPT_SOURCE EPWM_INT_TBCTR_DISABLED
#define myEPWM3_BASE EPWM3_BASE
#define myEPWM3_TBPRD 3000
#define myEPWM3_COUNTER_MODE EPWM_COUNTER_MODE_UP_DOWN
#define myEPWM3_TBPHS 0
#define myEPWM3_CMPA 1499
#define myEPWM3_CMPB 0
#define myEPWM3_CMPC 0
#define myEPWM3_CMPD 0
#define myEPWM3_DBRED 12
#define myEPWM3_DBFED 12
#define myEPWM3_TZA_ACTION EPWM_TZ_ACTION_LOW
#define myEPWM3_TZB_ACTION EPWM_TZ_ACTION_LOW
#define myEPWM3_INTERRUPT_SOURCE EPWM_INT_TBCTR_DISABLED

//*****************************************************************************
//
// GPIO Configurations
//
//*****************************************************************************
#define TEST_GPIO 50
void TEST_GPIO_init();
#define LED0 31
void LED0_init();
#define LED1 34
void LED1_init();
#define KEY0 57
void KEY0_init();
#define KEY1 58
void KEY1_init();
#define KEY2 59
void KEY2_init();

//*****************************************************************************
//
// INTERRUPT Configurations
//
//*****************************************************************************

// Interrupt Settings for INT_myADCB_1
#define INT_myADCB_1 INT_ADCB1
#define INT_myADCB_1_INTERRUPT_ACK_GROUP INTERRUPT_ACK_GROUP1
extern __interrupt void INT_myADCB_1_ISR(void);

// Interrupt Settings for INT_myCPUTIMER0
#define INT_myCPUTIMER0 INT_TIMER0
#define INT_myCPUTIMER0_INTERRUPT_ACK_GROUP INTERRUPT_ACK_GROUP1
extern __interrupt void INT_myCPUTIMER0_ISR(void);

//*****************************************************************************
//
// SCI Configurations
//
//*****************************************************************************
#define mySCIB_BASE SCIB_BASE
#define mySCIB_BAUDRATE 115200
#define mySCIB_CONFIG_WLEN SCI_CONFIG_WLEN_8
#define mySCIB_CONFIG_STOP SCI_CONFIG_STOP_ONE
#define mySCIB_CONFIG_PAR SCI_CONFIG_PAR_NONE
#define mySCIB_FIFO_TX_LVL SCI_FIFO_TX0
#define mySCIB_FIFO_RX_LVL SCI_FIFO_RX0
void mySCIB_init();

//*****************************************************************************
//
// SYNC Scheme Configurations
//
//*****************************************************************************

//*****************************************************************************
//
// Board Configurations
//
//*****************************************************************************
void	Board_init();
void	ADC_init();
void	ASYSCTL_init();
void	CPUTIMER_init();
void	EPWM_init();
void	GPIO_init();
void	INTERRUPT_init();
void	SCI_init();
void	SYNC_init();
void	PinMux_init();

//*****************************************************************************
//
// Mark the end of the C bindings section for C++ compilers.
//
//*****************************************************************************
#ifdef __cplusplus
}
#endif

#endif  // end of BOARD_H definition
