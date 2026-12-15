# STM32F411CEU6 Black Pill - HAL + FreeRTOS
TARGET  := firmware
BUILD   := build
PREFIX  := arm-none-eabi-
CC := $(PREFIX)gcc
AS := $(PREFIX)gcc -x assembler-with-cpp
CP := $(PREFIX)objcopy
SZ := $(PREFIX)size

HAL := Drivers/STM32F4xx_HAL_Driver
RTOS := Middlewares/Third_Party/FreeRTOS
HAL_MODS := adc adc_ex cortex crc dma dma_ex exti flash flash_ex gpio i2c i2c_ex iwdg pwr pwr_ex rcc rcc_ex rtc rtc_ex spi tim tim_ex uart usart wwdg

C_SOURCES := $(wildcard Core/Src/*.c) \
  $(HAL)/Src/stm32f4xx_hal.c $(foreach m,$(HAL_MODS),$(HAL)/Src/stm32f4xx_hal_$(m).c) \
  $(RTOS)/tasks.c $(RTOS)/queue.c $(RTOS)/list.c $(RTOS)/timers.c $(RTOS)/event_groups.c $(RTOS)/stream_buffer.c \
  $(RTOS)/portable/GCC/ARM_CM4F/port.c $(RTOS)/portable/MemMang/heap_4.c
ASM_SOURCES := Config/startup_stm32f411xe.s

C_DEFS := -DUSE_HAL_DRIVER -DSTM32F411xE -DHSE_VALUE=25000000U
C_INCLUDES := -ICore/Inc -I$(HAL)/Inc -I$(HAL)/Inc/Legacy \
  -IDrivers/CMSIS_Device_F4/Include -IDrivers/CMSIS_Core/CMSIS/Core/Include \
  -I$(RTOS)/include -I$(RTOS)/portable/GCC/ARM_CM4F

MCU := -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
OPT ?= -Og -g3
CFLAGS := $(MCU) $(C_DEFS) $(C_INCLUDES) $(OPT) -Wall -fdata-sections -ffunction-sections -MMD -MP
ASFLAGS := $(MCU) $(OPT) -Wall -fdata-sections -ffunction-sections
LDSCRIPT := Config/STM32F411CEUx_FLASH.ld
LDFLAGS := $(MCU) -specs=nano.specs -specs=nosys.specs -T$(LDSCRIPT) -lc -lm -lnosys \
  -Wl,-Map=$(BUILD)/$(TARGET).map,--cref -Wl,--gc-sections

OBJECTS := $(addprefix $(BUILD)/,$(notdir $(C_SOURCES:.c=.o)))
OBJECTS += $(addprefix $(BUILD)/,$(notdir $(ASM_SOURCES:.s=.o)))
vpath %.c $(sort $(dir $(C_SOURCES)))
vpath %.s $(sort $(dir $(ASM_SOURCES)))

all: $(BUILD)/$(TARGET).elf $(BUILD)/$(TARGET).hex $(BUILD)/$(TARGET).bin
objs: $(OBJECTS)

$(BUILD)/%.o: %.c Makefile | $(BUILD)
	$(CC) -c $(CFLAGS) -Wa,-a,-ad,-alms=$(BUILD)/$(notdir $(<:.c=.lst)) $< -o $@
$(BUILD)/%.o: %.s Makefile | $(BUILD)
	$(AS) -c $(ASFLAGS) $< -o $@
$(BUILD)/$(TARGET).elf: $(OBJECTS) Makefile $(LDSCRIPT)
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@
	$(SZ) $@
$(BUILD)/%.hex: $(BUILD)/%.elf ; $(CP) -O ihex $< $@
$(BUILD)/%.bin: $(BUILD)/%.elf ; $(CP) -O binary -S $< $@
$(BUILD):
	mkdir -p $@
clean:
	rm -rf $(BUILD)

.PHONY: all objs clean
-include $(wildcard $(BUILD)/*.d)
