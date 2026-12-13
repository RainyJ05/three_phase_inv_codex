#!/usr/bin/env python3
"""静态核对 F280039C 的 SysConfig、CCS 快照、采样时序与 CLA 步长。"""

from pathlib import Path
import math
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
MODULES = {"ADCA": 3, "ADCB": 4, "ADCC": 3}


def read(name):
    return (ROOT / name).read_text(encoding="utf-8")


def check(condition, message):
    if not condition:
        raise ValueError(message)


def number(text, name):
    match = re.search(rf"^#define\s+{name}\s+(\d+)[UL]*\s*$", text, re.M)
    check(match, f"找不到常量 {name}")
    return int(match[1])


def require(text, call):
    check(text.count(call) == 1, f"缺失或重复的配置 {call}")


def check_clock(shared):
    device = re.sub(r"//.*", "", read("device/device.h"))
    require(device, "#define USE_PLL_SRC_XTAL")
    xtal = device.split("#if defined(USE_PLL_SRC_XTAL)")[1].split("#elif")[0]
    hz = number(xtal, "DEVICE_OSCSRC_FREQ")
    for field, value in (("IMULT", 48), ("REFDIV", 2), ("ODIV", 4), ("SYSDIV", 1)):
        require(xtal, f"SYSCTL_{field}({value})")
    require(read("device/device.c"), "SysCtl_setClock(DEVICE_SETCLOCK_CFG);")
    sysclk = hz * 48 // (2 * 4)
    check(sysclk == 120_000_000 == number(shared, "CONTROL_SYSCLK_HZ"),
          "SYSCLK 与 CLA 步长或 ADC 时序表不符")
    return sysclk


def check_pwm(cfg, board, header, period):
    for i in (1, 2, 3):
        base = f"myEPWM{i}_BASE"
        pwm = f"epwm{i}."
        check(cfg.get(pwm + "epwmTimebase_period") == str(period)
              and number(header, f"myEPWM{i}_TBPRD") == period, f"{base} 周期不一致")
        check(cfg.get(pwm + "epwmTimebase_counterMode") == "EPWM_COUNTER_MODE_UP_DOWN"
              and cfg.get(pwm + "epwmTimebase_hsClockDiv") == "EPWM_HSCLOCK_DIVIDER_1"
              and cfg.get(pwm + "epwmTimebase_clockDiv", "EPWM_CLOCK_DIVIDER_1") == "EPWM_CLOCK_DIVIDER_1"
              and cfg.get(pwm + "epwmCounterCompare_shadowLoadModeCMPA") == "EPWM_COMP_LOAD_ON_CNTR_ZERO_PERIOD",
              f"{base} 计数、分频或影子装载设置改变")
        for call in (
            f"EPWM_setTimeBasePeriod({base}, {period});",
            f"EPWM_setClockPrescaler({base}, EPWM_CLOCK_DIVIDER_1, EPWM_HSCLOCK_DIVIDER_1);",
            f"EPWM_setTimeBaseCounterMode({base}, EPWM_COUNTER_MODE_UP_DOWN);",
            f"EPWM_setTimeBaseCounter({base}, 0);",
            f"EPWM_disablePhaseShiftLoad({base});",
            f"EPWM_setSyncInPulseSource({base}, EPWM_SYNC_IN_PULSE_SRC_DISABLE);",
            f"EPWM_setCounterCompareShadowLoadMode({base}, EPWM_COUNTER_COMPARE_A, EPWM_COMP_LOAD_ON_CNTR_ZERO_PERIOD);",
        ):
            require(board, call)
    prefix = "epwm1.epwmEventTrigger_EPWM_SOC_A_"
    check(cfg.get(prefix + "triggerEnable") == "true"
          and cfg.get(prefix + "triggerSource") == "EPWM_SOC_TBCTR_ZERO_OR_PERIOD"
          and cfg.get(prefix + "triggerEventPrescalar") == "1", "SOCA 触发配置改变")
    require(board, "EPWM_enableADCTrigger(myEPWM1_BASE, EPWM_SOC_A);")
    require(board, "EPWM_setADCTriggerSource(myEPWM1_BASE, EPWM_SOC_A, EPWM_SOC_TBCTR_ZERO_OR_PERIOD);")
    require(board, "EPWM_setADCTriggerEventPrescale(myEPWM1_BASE, EPWM_SOC_A, 1);")


def check_board(target, cfg, period, hz, window):
    board = read(f"{target}/syscfg/board.c")
    header = read(f"{target}/syscfg/board.h")
    check_pwm(cfg, board, header, period)
    check(board.count("ADC_setupSOC(") == sum(MODULES.values()), "SOC 总数改变")
    check(board.count("ADC_enableInterrupt(") == 1, "存在未处理的 ADC 中断源")
    for call in (
        "ADC_setInterruptPulseMode(myADCB_BASE, ADC_PULSE_END_OF_CONV);",
        "ADC_setInterruptSource(myADCB_BASE, ADC_INT_NUMBER1, ADC_SOC_NUMBER3);",
        "ADC_enableInterrupt(myADCB_BASE, ADC_INT_NUMBER1);",
        "Interrupt_register(INT_myADCB_1, &INT_myADCB_1_ISR);",
        "Interrupt_enable(INT_myADCB_1);",
    ):
        require(board, call)
    for i, (module, count) in enumerate(MODULES.items(), 1):
        prefix = f"adc{i}."
        base = f"my{module}_BASE"
        check(cfg.get(prefix + "adcClockPrescaler") == "ADC_CLK_DIV_2_0"
              and cfg.get(prefix + "adcBase", "ADCA_BASE") == module + "_BASE",
              f"{module} 模块或时钟分频错误")
        require(board, f"ADC_setPrescaler({base}, ADC_CLK_DIV_2_0);")
        require(board, f"ADC_disableBurstMode({base});")
        require(board, f"ADC_setSOCPriority({base}, ADC_PRI_ALL_ROUND_ROBIN);")
        socs = re.findall(r"ADC_SOC_NUMBER(\d+)", cfg.get(prefix + "enabledSOCs", ""))
        check(sorted(map(int, socs)) == list(range(count)), f"{module} SOC 编号改变")
        for n in range(count):
            soc = prefix + f"soc{n}"
            channel = f"ADC_CH_ADCIN{n}"
            trigger = "ADC_TRIGGER_EPWM1_SOCA"
            check(cfg.get(soc + "Channel", "ADC_CH_ADCIN0") == channel
                  and cfg.get(soc + "Trigger") == trigger
                  and cfg.get(soc + "SampleWindow") == str(window),
                  f"{module} SOC{n} 通道、触发或采样窗不一致")
            require(board, f"ADC_setupSOC({base}, ADC_SOC_NUMBER{n}, {trigger}, {channel}, {window}U);")
            require(board, f"ADC_setInterruptSOCTrigger({base}, ADC_SOC_NUMBER{n}, ADC_INT_SOC_TRIGGER_NONE);")
            macro = f"my{module}_SAMPLE_WINDOW_SOC{n}"
            match = re.search(rf"#define\s+{macro}\s+([\d.]+)", header)
            check(match and math.isclose(float(match[1]), window * 1e9 / hz, abs_tol=0.01),
                  f"{macro} 纳秒换算不符")
    print(f"{target} 外设配置一致")


def check_budget(hz, period, window):
    # SPRSP61C 第 6.13.3.2.1 节及表 6-19，保守按 AGPIO 的 90 ns 下限。
    check(5_000_000 <= hz / 2 <= 60_000_000, "ADCCLK 超限")
    check(max(2, math.ceil(90e-9 * hz)) <= window <= 512, "采样窗超限")
    results = {}
    for module, count in MODULES.items():
        eoc = count * (window + 21)
        latched = eoc + (23 - 21)
        check(latched < period, f"{module} 结果锁存超出触发间隔")
        results[module] = latched
        print(f"{module} 末次 EOC {eoc}，锁存 {latched} SYSCLK，"
              f"耗时 {latched * 1e6 / hz:.3f} µs")
    check(max(results['ADCA'], results['ADCC']) <= results['ADCB'] - 2,
          "ADCB 中断发生时其他模块可能还未锁存结果")
    print(f"每次 SOCA 间隔 {period * 1e6 / hz:.3f} µs，"
          f"扣除采样和转换后余量 {(period - max(results.values())) * 1e6 / hz:.3f} µs")


def main():
    shared = read("user/control_shared.h")
    timing = read("user/adc_timing_check.h")
    hz = check_clock(shared)
    period = number(shared, "CONTROL_PWM_TBPRD")
    window = number(timing, "ADC_SAMPLE_CYCLES")
    check(number(timing, "ADC_EOC_CYCLES") == 21 and number(timing, "ADC_LATCH_CYCLES") == 23
          and number(timing, "ADC_MAX_SOC_COUNT") == max(MODULES.values()), "时序头文件与计算条件不符")
    cfg = dict(re.findall(r'^\s*([\w.$]+)\s*=\s*([^;]+);', read("c2000.syscfg"), re.M))
    cfg = {k: v.strip('"') for k, v in cfg.items()}
    check(cfg.get("multiplier1.multiplyValue") == "12" and cfg.get("mux3.inputSelect") == "X1_XTAL",
          "SysConfig 时钟树改变，请复核实际 SYSCLK")
    check(cfg.get("adc2.interrupt1SOCSource") == "ADC_SOC_NUMBER3"
          and cfg.get("adc2.interruptPulseMode") == "ADC_PULSE_END_OF_CONV"
          and cfg.get("adc2.enableInterrupt1") == "true"
          and cfg.get("adc2.adcInt1.enableInterrupt") == "true"
          and cfg.get("adc1.enableInterrupt1") != "true", "SysConfig 中断源不符")
    main_c = read("three_phase_inv_main.c")
    require(main_c, "AdcResult[8] = ADC_readResult(ADCCRESULT_BASE, ADC_SOC_NUMBER1);")
    require(main_c, "ADC_getInterruptOverflowStatus(myADCB_BASE, ADC_INT_NUMBER1)")
    for target in ("CPU1_FLASH", "CPU1_RAM"):
        check_board(target, cfg, period, hz, window)
    check_budget(hz, period, window)
    print("余量未扣触发传播、CPU 中断、CLA 运算和 PWM 写入时间，模拟前端建立时间需另验。")


if __name__ == "__main__":
    try:
        main()
    except (ValueError, OSError, IndexError) as error:
        sys.exit(f"静态检查失败，{error}")
