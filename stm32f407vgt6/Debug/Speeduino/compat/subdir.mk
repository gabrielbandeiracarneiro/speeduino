################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
CPP_SRCS += \
../Speeduino/compat/SerialUSBCDC.cpp \
../Speeduino/compat/stm32_can.cpp \
../Speeduino/compat/stm32_core.cpp 

OBJS += \
./Speeduino/compat/SerialUSBCDC.o \
./Speeduino/compat/stm32_can.o \
./Speeduino/compat/stm32_core.o 

CPP_DEPS += \
./Speeduino/compat/SerialUSBCDC.d \
./Speeduino/compat/stm32_can.d \
./Speeduino/compat/stm32_core.d 


# Each subdirectory must supply rules for building sources it contributes
Speeduino/compat/%.o Speeduino/compat/%.su Speeduino/compat/%.cyclo: ../Speeduino/compat/%.cpp Speeduino/compat/subdir.mk
	arm-none-eabi-g++ "$<" -mcpu=cortex-m4 -std=gnu++17 -g3 -DDEBUG -DSTM32F407xx -DARDUINO_ARCH_STM32 -DUSE_HAL_DRIVER -c -I../Core/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -I../Speeduino -I../Speeduino/compat -I../Board -I../USB_DEVICE/App -I../USB_DEVICE/Target -I../Middlewares/ST/STM32_USB_Device_Library/Class/CDC/Inc -I../Middlewares/ST/STM32_USB_Device_Library/Core/Inc -O0 -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti -fno-use-cxa-atexit -Wall -fstack-usage -fcyclomatic-complexity -ftls-model=local-exec -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Speeduino-2f-compat

clean-Speeduino-2f-compat:
	-$(RM) ./Speeduino/compat/SerialUSBCDC.cyclo ./Speeduino/compat/SerialUSBCDC.d ./Speeduino/compat/SerialUSBCDC.o ./Speeduino/compat/SerialUSBCDC.su ./Speeduino/compat/stm32_can.cyclo ./Speeduino/compat/stm32_can.d ./Speeduino/compat/stm32_can.o ./Speeduino/compat/stm32_can.su ./Speeduino/compat/stm32_core.cyclo ./Speeduino/compat/stm32_core.d ./Speeduino/compat/stm32_core.o ./Speeduino/compat/stm32_core.su

.PHONY: clean-Speeduino-2f-compat

