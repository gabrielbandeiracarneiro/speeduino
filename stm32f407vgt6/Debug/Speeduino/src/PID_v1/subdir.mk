################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
CPP_SRCS += \
../Speeduino/src/PID_v1/PID_v1.cpp 

OBJS += \
./Speeduino/src/PID_v1/PID_v1.o 

CPP_DEPS += \
./Speeduino/src/PID_v1/PID_v1.d 


# Each subdirectory must supply rules for building sources it contributes
Speeduino/src/PID_v1/%.o Speeduino/src/PID_v1/%.su Speeduino/src/PID_v1/%.cyclo: ../Speeduino/src/PID_v1/%.cpp Speeduino/src/PID_v1/subdir.mk
	arm-none-eabi-g++ "$<" -mcpu=cortex-m4 -std=gnu++14 -g3 -DDEBUG -DSTM32F407xx -DARDUINO_ARCH_STM32 -DUSE_HAL_DRIVER -c -I../Core/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -I../Speeduino -I../Speeduino/compat -I../Board -I../USB_DEVICE/App -I../USB_DEVICE/Target -I../Middlewares/ST/STM32_USB_Device_Library/Class/CDC/Inc -I../Middlewares/ST/STM32_USB_Device_Library/Core/Inc -O0 -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti -fno-use-cxa-atexit -Wall -fstack-usage -fcyclomatic-complexity -ftls-model=local-exec -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Speeduino-2f-src-2f-PID_v1

clean-Speeduino-2f-src-2f-PID_v1:
	-$(RM) ./Speeduino/src/PID_v1/PID_v1.cyclo ./Speeduino/src/PID_v1/PID_v1.d ./Speeduino/src/PID_v1/PID_v1.o ./Speeduino/src/PID_v1/PID_v1.su

.PHONY: clean-Speeduino-2f-src-2f-PID_v1

