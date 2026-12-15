# STM32F411CEU6 Black Pill - StdPeriph v1.9.0 + FreeRTOS (Makefile)
TARGET  := firmware
BUILD   := build
PREFIX  := arm-none-eabi-
CC := $(PREFIX)gcc
AS := $(PREFIX)gcc -x assembler-with-cpp
CP := $(PREFIX)objcopy
SZ := $(PREFIX)size

SPL  := Drivers/STM32F4xx_StdPeriph_Driver
RTOS := third_party/RTOS

SPL_MODS := adc crc dbgmcu dma exti flash gpio i2c iwdg pwr rcc rtc sdio spi syscfg tim usart wwdg

# Auto-discover user sources & inc directories in Core, hardware, middle, application
USER_SRCS := $(shell find Core/Src hardware middle application -type f -name '*.c' 2>/dev/null)
USER_INCS := $(addprefix -I,$(shell find hardware middle application -type d -name 'inc' 2>/dev/null))

C_SOURCES := $(USER_SRCS) \
  $(SPL)/src/misc.c \
  $(foreach m,$(SPL_MODS),$(SPL)/src/stm32f4xx_$(m).c) \
  $(RTOS)/tasks.c $(RTOS)/queue.c $(RTOS)/list.c $(RTOS)/timers.c \
  $(RTOS)/event_groups.c $(RTOS)/stream_buffer.c \
  $(RTOS)/portable/GCC/ARM_CM4F/port.c $(RTOS)/portable/MemMang/heap_4.c

ASM_SOURCES := Config/startup_stm32f411xe.s

C_DEFS := -DUSE_STDPERIPH_DRIVER -DSTM32F411xE -DHSE_VALUE=25000000

C_INCLUDES := \
  -ICore/Inc \
  -I$(SPL)/inc \
  -IDrivers/CMSIS/Device/ST/STM32F4xx/Include \
  -IDrivers/CMSIS/Include \
  -I$(RTOS)/include \
  -I$(RTOS)/portable/GCC/ARM_CM4F \
  $(USER_INCS)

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
	@echo "CC  $<"
	@$(CC) -c $(CFLAGS) $< -o $@
$(BUILD)/%.o: %.s Makefile | $(BUILD)
	@echo "AS  $<"
	@$(AS) -c $(ASFLAGS) $< -o $@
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
