################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
CPP_SRCS += \
../Speeduino/TS_CommandButtonHandler.cpp \
../Speeduino/acc_mc33810.cpp \
../Speeduino/auxiliaries.cpp \
../Speeduino/board_f407_speeduino.cpp \
../Speeduino/comms.cpp \
../Speeduino/comms_legacy.cpp \
../Speeduino/comms_secondary.cpp \
../Speeduino/corrections.cpp \
../Speeduino/crankMaths.cpp \
../Speeduino/decoders.cpp \
../Speeduino/engineProtection.cpp \
../Speeduino/globals.cpp \
../Speeduino/idle.cpp \
../Speeduino/init.cpp \
../Speeduino/logger.cpp \
../Speeduino/maths.cpp \
../Speeduino/page_crc.cpp \
../Speeduino/pages.cpp \
../Speeduino/port_entry.cpp \
../Speeduino/schedule_calcs.cpp \
../Speeduino/scheduledIO.cpp \
../Speeduino/scheduler.cpp \
../Speeduino/secondaryTables.cpp \
../Speeduino/sensors.cpp \
../Speeduino/speeduino.cpp \
../Speeduino/storage.cpp \
../Speeduino/table2d.cpp \
../Speeduino/table3d.cpp \
../Speeduino/table3d_axis_io.cpp \
../Speeduino/table3d_interpolate.cpp \
../Speeduino/timers.cpp \
../Speeduino/updates.cpp \
../Speeduino/utilities.cpp 

OBJS += \
./Speeduino/TS_CommandButtonHandler.o \
./Speeduino/acc_mc33810.o \
./Speeduino/auxiliaries.o \
./Speeduino/board_f407_speeduino.o \
./Speeduino/comms.o \
./Speeduino/comms_legacy.o \
./Speeduino/comms_secondary.o \
./Speeduino/corrections.o \
./Speeduino/crankMaths.o \
./Speeduino/decoders.o \
./Speeduino/engineProtection.o \
./Speeduino/globals.o \
./Speeduino/idle.o \
./Speeduino/init.o \
./Speeduino/logger.o \
./Speeduino/maths.o \
./Speeduino/page_crc.o \
./Speeduino/pages.o \
./Speeduino/port_entry.o \
./Speeduino/schedule_calcs.o \
./Speeduino/scheduledIO.o \
./Speeduino/scheduler.o \
./Speeduino/secondaryTables.o \
./Speeduino/sensors.o \
./Speeduino/speeduino.o \
./Speeduino/storage.o \
./Speeduino/table2d.o \
./Speeduino/table3d.o \
./Speeduino/table3d_axis_io.o \
./Speeduino/table3d_interpolate.o \
./Speeduino/timers.o \
./Speeduino/updates.o \
./Speeduino/utilities.o 

CPP_DEPS += \
./Speeduino/TS_CommandButtonHandler.d \
./Speeduino/acc_mc33810.d \
./Speeduino/auxiliaries.d \
./Speeduino/board_f407_speeduino.d \
./Speeduino/comms.d \
./Speeduino/comms_legacy.d \
./Speeduino/comms_secondary.d \
./Speeduino/corrections.d \
./Speeduino/crankMaths.d \
./Speeduino/decoders.d \
./Speeduino/engineProtection.d \
./Speeduino/globals.d \
./Speeduino/idle.d \
./Speeduino/init.d \
./Speeduino/logger.d \
./Speeduino/maths.d \
./Speeduino/page_crc.d \
./Speeduino/pages.d \
./Speeduino/port_entry.d \
./Speeduino/schedule_calcs.d \
./Speeduino/scheduledIO.d \
./Speeduino/scheduler.d \
./Speeduino/secondaryTables.d \
./Speeduino/sensors.d \
./Speeduino/speeduino.d \
./Speeduino/storage.d \
./Speeduino/table2d.d \
./Speeduino/table3d.d \
./Speeduino/table3d_axis_io.d \
./Speeduino/table3d_interpolate.d \
./Speeduino/timers.d \
./Speeduino/updates.d \
./Speeduino/utilities.d 


# Each subdirectory must supply rules for building sources it contributes
Speeduino/%.o Speeduino/%.su Speeduino/%.cyclo: ../Speeduino/%.cpp Speeduino/subdir.mk
	arm-none-eabi-g++ "$<" -mcpu=cortex-m4 -std=gnu++14 -g3 -DDEBUG -DSTM32F407xx -DARDUINO_ARCH_STM32 -DUSE_HAL_DRIVER -c -I../Core/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -I../Speeduino -I../Speeduino/compat -I../Board -I../USB_DEVICE/App -I../USB_DEVICE/Target -I../Middlewares/ST/STM32_USB_Device_Library/Class/CDC/Inc -I../Middlewares/ST/STM32_USB_Device_Library/Core/Inc -O0 -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti -fno-use-cxa-atexit -Wall -fstack-usage -fcyclomatic-complexity -ftls-model=local-exec -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Speeduino

clean-Speeduino:
	-$(RM) ./Speeduino/TS_CommandButtonHandler.cyclo ./Speeduino/TS_CommandButtonHandler.d ./Speeduino/TS_CommandButtonHandler.o ./Speeduino/TS_CommandButtonHandler.su ./Speeduino/acc_mc33810.cyclo ./Speeduino/acc_mc33810.d ./Speeduino/acc_mc33810.o ./Speeduino/acc_mc33810.su ./Speeduino/auxiliaries.cyclo ./Speeduino/auxiliaries.d ./Speeduino/auxiliaries.o ./Speeduino/auxiliaries.su ./Speeduino/board_f407_speeduino.cyclo ./Speeduino/board_f407_speeduino.d ./Speeduino/board_f407_speeduino.o ./Speeduino/board_f407_speeduino.su ./Speeduino/comms.cyclo ./Speeduino/comms.d ./Speeduino/comms.o ./Speeduino/comms.su ./Speeduino/comms_legacy.cyclo ./Speeduino/comms_legacy.d ./Speeduino/comms_legacy.o ./Speeduino/comms_legacy.su ./Speeduino/comms_secondary.cyclo ./Speeduino/comms_secondary.d ./Speeduino/comms_secondary.o ./Speeduino/comms_secondary.su ./Speeduino/corrections.cyclo ./Speeduino/corrections.d ./Speeduino/corrections.o ./Speeduino/corrections.su ./Speeduino/crankMaths.cyclo ./Speeduino/crankMaths.d ./Speeduino/crankMaths.o ./Speeduino/crankMaths.su ./Speeduino/decoders.cyclo ./Speeduino/decoders.d ./Speeduino/decoders.o ./Speeduino/decoders.su ./Speeduino/engineProtection.cyclo ./Speeduino/engineProtection.d ./Speeduino/engineProtection.o ./Speeduino/engineProtection.su ./Speeduino/globals.cyclo ./Speeduino/globals.d ./Speeduino/globals.o ./Speeduino/globals.su ./Speeduino/idle.cyclo ./Speeduino/idle.d ./Speeduino/idle.o ./Speeduino/idle.su ./Speeduino/init.cyclo ./Speeduino/init.d ./Speeduino/init.o ./Speeduino/init.su ./Speeduino/logger.cyclo ./Speeduino/logger.d ./Speeduino/logger.o ./Speeduino/logger.su ./Speeduino/maths.cyclo ./Speeduino/maths.d ./Speeduino/maths.o ./Speeduino/maths.su ./Speeduino/page_crc.cyclo ./Speeduino/page_crc.d ./Speeduino/page_crc.o ./Speeduino/page_crc.su ./Speeduino/pages.cyclo ./Speeduino/pages.d ./Speeduino/pages.o ./Speeduino/pages.su ./Speeduino/port_entry.cyclo ./Speeduino/port_entry.d ./Speeduino/port_entry.o ./Speeduino/port_entry.su ./Speeduino/schedule_calcs.cyclo ./Speeduino/schedule_calcs.d ./Speeduino/schedule_calcs.o ./Speeduino/schedule_calcs.su ./Speeduino/scheduledIO.cyclo ./Speeduino/scheduledIO.d ./Speeduino/scheduledIO.o ./Speeduino/scheduledIO.su ./Speeduino/scheduler.cyclo ./Speeduino/scheduler.d ./Speeduino/scheduler.o ./Speeduino/scheduler.su ./Speeduino/secondaryTables.cyclo ./Speeduino/secondaryTables.d ./Speeduino/secondaryTables.o ./Speeduino/secondaryTables.su ./Speeduino/sensors.cyclo ./Speeduino/sensors.d ./Speeduino/sensors.o ./Speeduino/sensors.su ./Speeduino/speeduino.cyclo ./Speeduino/speeduino.d ./Speeduino/speeduino.o ./Speeduino/speeduino.su ./Speeduino/storage.cyclo ./Speeduino/storage.d ./Speeduino/storage.o ./Speeduino/storage.su ./Speeduino/table2d.cyclo ./Speeduino/table2d.d ./Speeduino/table2d.o ./Speeduino/table2d.su ./Speeduino/table3d.cyclo ./Speeduino/table3d.d ./Speeduino/table3d.o ./Speeduino/table3d.su ./Speeduino/table3d_axis_io.cyclo ./Speeduino/table3d_axis_io.d ./Speeduino/table3d_axis_io.o ./Speeduino/table3d_axis_io.su ./Speeduino/table3d_interpolate.cyclo ./Speeduino/table3d_interpolate.d ./Speeduino/table3d_interpolate.o ./Speeduino/table3d_interpolate.su ./Speeduino/timers.cyclo ./Speeduino/timers.d ./Speeduino/timers.o ./Speeduino/timers.su ./Speeduino/updates.cyclo ./Speeduino/updates.d ./Speeduino/updates.o ./Speeduino/updates.su ./Speeduino/utilities.cyclo ./Speeduino/utilities.d ./Speeduino/utilities.o ./Speeduino/utilities.su

.PHONY: clean-Speeduino

