################################################################################
# Automatically-generated file. Do not edit!
################################################################################

SHELL = cmd.exe

# Each subdirectory must supply rules for building sources it contributes
build-996576687: ../c2000.syscfg
	@echo 'Building file: "$<"'
	@echo 'Invoking: SysConfig'
	"C:/TI/ccs1281/ccs/utils/sysconfig_1.21.0/sysconfig_cli.bat" --script "C:/TI/workspace/workspace_f280039c/three_phase_inv_codex/c2000.syscfg" -o "syscfg" -s "C:/TI/C2000Ware/C2000Ware_5_02_00_00/.metadata/sdk.json" -d "F28003x" --package 100PZ --part F28003x_100PZ --compiler ccs
	@echo 'Finished building: "$<"'
	@echo ' '

syscfg/board.c: build-996576687 ../c2000.syscfg
syscfg/board.h: build-996576687
syscfg/board.cmd.genlibs: build-996576687
syscfg/board.opt: build-996576687
syscfg/board.json: build-996576687
syscfg/pinmux.csv: build-996576687
syscfg/epwm.dot: build-996576687
syscfg/adc.dot: build-996576687
syscfg/c2000ware_libraries.cmd.genlibs: build-996576687
syscfg/c2000ware_libraries.opt: build-996576687
syscfg/c2000ware_libraries.c: build-996576687
syscfg/c2000ware_libraries.h: build-996576687
syscfg/clocktree.h: build-996576687
syscfg: build-996576687

syscfg/%.obj: ./syscfg/%.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Building file: "$<"'
	@echo 'Invoking: C2000 Compiler'
	"C:/TI/ccs1281/ccs/tools/compiler/ti-cgt-c2000_22.6.1.LTS/bin/cl2000" -v28 -ml -mt --cla_support=cla2 --float_support=fpu32 --tmu_support=tmu0 --vcu_support=vcrc -Ooff --fp_mode=relaxed --include_path="C:/TI/workspace/workspace_f280039c/three_phase_inv_codex/user" --include_path="C:/TI/workspace/workspace_f280039c/three_phase_inv_codex" --include_path="C:/TI/C2000Ware/C2000Ware_5_02_00_00" --include_path="C:/TI/workspace/workspace_f280039c/three_phase_inv_codex/device" --include_path="C:/TI/C2000Ware/C2000Ware_5_02_00_00/driverlib/f28003x/driverlib" --include_path="C:/TI/ccs1281/ccs/tools/compiler/ti-cgt-c2000_22.6.1.LTS/include" --define=DEBUG --define=_FLASH --diag_suppress=10063 --diag_warning=225 --diag_wrap=off --display_error_number --gen_func_subsections=on --abi=eabi --preproc_with_compile --preproc_dependency="syscfg/$(basename $(<F)).d_raw" --include_path="C:/TI/workspace/workspace_f280039c/three_phase_inv_codex/CPU1_FLASH/syscfg" --obj_directory="syscfg" $(GEN_OPTS__FLAG) "$<"
	@echo 'Finished building: "$<"'
	@echo ' '

%.obj: ../%.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Building file: "$<"'
	@echo 'Invoking: C2000 Compiler'
	"C:/TI/ccs1281/ccs/tools/compiler/ti-cgt-c2000_22.6.1.LTS/bin/cl2000" -v28 -ml -mt --cla_support=cla2 --float_support=fpu32 --tmu_support=tmu0 --vcu_support=vcrc -Ooff --fp_mode=relaxed --include_path="C:/TI/workspace/workspace_f280039c/three_phase_inv_codex/user" --include_path="C:/TI/workspace/workspace_f280039c/three_phase_inv_codex" --include_path="C:/TI/C2000Ware/C2000Ware_5_02_00_00" --include_path="C:/TI/workspace/workspace_f280039c/three_phase_inv_codex/device" --include_path="C:/TI/C2000Ware/C2000Ware_5_02_00_00/driverlib/f28003x/driverlib" --include_path="C:/TI/ccs1281/ccs/tools/compiler/ti-cgt-c2000_22.6.1.LTS/include" --define=DEBUG --define=_FLASH --diag_suppress=10063 --diag_warning=225 --diag_wrap=off --display_error_number --gen_func_subsections=on --abi=eabi --preproc_with_compile --preproc_dependency="$(basename $(<F)).d_raw" --include_path="C:/TI/workspace/workspace_f280039c/three_phase_inv_codex/CPU1_FLASH/syscfg" $(GEN_OPTS__FLAG) "$<"
	@echo 'Finished building: "$<"'
	@echo ' '


