################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
CPP_SRCS += \
../Board/board_irq.cpp \
../Board/board_watchdog.cpp 

OBJS += \
./Board/board_irq.o \
./Board/board_watchdog.o 

CPP_DEPS += \
./Board/board_irq.d \
./Board/board_watchdog.d 


# Each subdirectory must supply rules for building sources it contributes
Board/%.o Board/%.su Board/%.cyclo: ../Board/%.cpp Board/subdir.mk
	arm-none-eabi-g++ "$<" -mcpu=cortex-m4 -std=gnu++17 -g3 -DDEBUG -DSTM32F407xx -DARDUINO_ARCH_STM32 -DUSE_HAL_DRIVER -c -I../Core/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -I../Speeduino -I../Speeduino/compat -I../Board -I../USB_DEVICE/App -I../USB_DEVICE/Target -I../Middlewares/ST/STM32_USB_Device_Library/Class/CDC/Inc -I../Middlewares/ST/STM32_USB_Device_Library/Core/Inc -O0 -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti -fno-use-cxa-atexit -Wall -fstack-usage -fcyclomatic-complexity -ftls-model=local-exec -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Board

clean-Board:
	-$(RM) ./Board/board_irq.cyclo ./Board/board_irq.d ./Board/board_irq.o ./Board/board_irq.su ./Board/board_watchdog.cyclo ./Board/board_watchdog.d ./Board/board_watchdog.o ./Board/board_watchdog.su

.PHONY: clean-Board

