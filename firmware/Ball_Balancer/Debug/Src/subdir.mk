################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Src/i2c.c \
../Src/lcd.c \
../Src/main.c \
../Src/pid.c \
../Src/pot.c \
../Src/servo.c \
../Src/sharp.c \
../Src/syscalls.c \
../Src/sysmem.c 

OBJS += \
./Src/i2c.o \
./Src/lcd.o \
./Src/main.o \
./Src/pid.o \
./Src/pot.o \
./Src/servo.o \
./Src/sharp.o \
./Src/syscalls.o \
./Src/sysmem.o 

C_DEPS += \
./Src/i2c.d \
./Src/lcd.d \
./Src/main.d \
./Src/pid.d \
./Src/pot.d \
./Src/servo.d \
./Src/sharp.d \
./Src/syscalls.d \
./Src/sysmem.d 


# Each subdirectory must supply rules for building sources it contributes
Src/%.o Src/%.su Src/%.cyclo: ../Src/%.c Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DSTM32 -DSTM32F4 -DSTM32F446RETx -c -I../Inc -I"C:/ST/STM32CubeF4/STM32Cube_FW_F4_V1.28.0/Drivers/CMSIS/Include" -I"C:/ST/STM32CubeF4/STM32Cube_FW_F4_V1.28.0/Drivers/CMSIS/Device/ST/STM32F4xx/Include" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Src

clean-Src:
	-$(RM) ./Src/i2c.cyclo ./Src/i2c.d ./Src/i2c.o ./Src/i2c.su ./Src/lcd.cyclo ./Src/lcd.d ./Src/lcd.o ./Src/lcd.su ./Src/main.cyclo ./Src/main.d ./Src/main.o ./Src/main.su ./Src/pid.cyclo ./Src/pid.d ./Src/pid.o ./Src/pid.su ./Src/pot.cyclo ./Src/pot.d ./Src/pot.o ./Src/pot.su ./Src/servo.cyclo ./Src/servo.d ./Src/servo.o ./Src/servo.su ./Src/sharp.cyclo ./Src/sharp.d ./Src/sharp.o ./Src/sharp.su ./Src/syscalls.cyclo ./Src/syscalls.d ./Src/syscalls.o ./Src/syscalls.su ./Src/sysmem.cyclo ./Src/sysmem.d ./Src/sysmem.o ./Src/sysmem.su

.PHONY: clean-Src

