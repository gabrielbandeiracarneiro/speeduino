################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
CPP_SRCS += \
../Speeduino/src/SPIAsEEPROM/SPIAsEEPROM.cpp \
../Speeduino/src/SPIAsEEPROM/winbondflash.cpp 

OBJS += \
./Speeduino/src/SPIAsEEPROM/SPIAsEEPROM.o \
./Speeduino/src/SPIAsEEPROM/winbondflash.o 

CPP_DEPS += \
./Speeduino/src/SPIAsEEPROM/SPIAsEEPROM.d \
./Speeduino/src/SPIAsEEPROM/winbondflash.d 


# Each subdirectory must supply rules for building sources it contributes
Speeduino/src/SPIAsEEPROM/%.o Speeduino/src/SPIAsEEPROM/%.su Speeduino/src/SPIAsEEPROM/%.cyclo: ../Speeduino/src/SPIAsEEPROM/%.cpp Speeduino/src/SPIAsEEPROM/subdir.mk
	arm-none-eabi-g++ "$<" -mcpu=cortex-m4 -std=gnu++14 -g3 -DDEBUG -DSTM32F407xx -DARDUINO_ARCH_STM32 -DUSE_HAL_DRIVER -c -I../Core/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -I../Speeduino -I../Speeduino/compat -I../Board -I../USB_DEVICE/App -I../USB_DEVICE/Target -I../Middlewares/ST/STM32_USB_Device_Library/Class/CDC/Inc -I../Middlewares/ST/STM32_USB_Device_Library/Core/Inc -O0 -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti -fno-use-cxa-atexit -Wall -fstack-usage -fcyclomatic-complexity -ftls-model=local-exec -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Speeduino-2f-src-2f-SPIAsEEPROM

clean-Speeduino-2f-src-2f-SPIAsEEPROM:
	-$(RM) ./Speeduino/src/SPIAsEEPROM/SPIAsEEPROM.cyclo ./Speeduino/src/SPIAsEEPROM/SPIAsEEPROM.d ./Speeduino/src/SPIAsEEPROM/SPIAsEEPROM.o ./Speeduino/src/SPIAsEEPROM/SPIAsEEPROM.su ./Speeduino/src/SPIAsEEPROM/winbondflash.cyclo ./Speeduino/src/SPIAsEEPROM/winbondflash.d ./Speeduino/src/SPIAsEEPROM/winbondflash.o ./Speeduino/src/SPIAsEEPROM/winbondflash.su

.PHONY: clean-Speeduino-2f-src-2f-SPIAsEEPROM

