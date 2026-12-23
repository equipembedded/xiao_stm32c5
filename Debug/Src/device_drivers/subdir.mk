################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Src/device_drivers/encoder.c \
../Src/device_drivers/gpio.c \
../Src/device_drivers/xspi.c 

OBJS += \
./Src/device_drivers/encoder.o \
./Src/device_drivers/gpio.o \
./Src/device_drivers/xspi.o 

C_DEPS += \
./Src/device_drivers/encoder.d \
./Src/device_drivers/gpio.d \
./Src/device_drivers/xspi.d 


# Each subdirectory must supply rules for building sources it contributes
Src/device_drivers/%.o Src/device_drivers/%.su Src/device_drivers/%.cyclo: ../Src/device_drivers/%.c Src/device_drivers/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m33 -std=gnu11 -g3 -DDEBUG -DSTM32 -DSTM32C5A3CGUx -DSTM32C5 -c -I../Inc -I../Inc/device_drivers -I../Inc/device_headers -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv5-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Src-2f-device_drivers

clean-Src-2f-device_drivers:
	-$(RM) ./Src/device_drivers/encoder.cyclo ./Src/device_drivers/encoder.d ./Src/device_drivers/encoder.o ./Src/device_drivers/encoder.su ./Src/device_drivers/gpio.cyclo ./Src/device_drivers/gpio.d ./Src/device_drivers/gpio.o ./Src/device_drivers/gpio.su ./Src/device_drivers/xspi.cyclo ./Src/device_drivers/xspi.d ./Src/device_drivers/xspi.o ./Src/device_drivers/xspi.su

.PHONY: clean-Src-2f-device_drivers

