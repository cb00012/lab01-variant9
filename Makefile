PROJECT := variant9_f429zi
BUILD := build

PREFIX ?= arm-none-eabi-
CC := $(PREFIX)gcc
OBJCOPY := $(PREFIX)objcopy
SIZE := $(PREFIX)size

CPU := -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
DEFS := -DSTM32F429xx
INCLUDES := \
	-Isrc \
	-Ivendor/CMSIS/Core/Include \
	-Ivendor/CMSIS/Device/ST/STM32F4xx/Include

CFLAGS := $(CPU) $(DEFS) $(INCLUDES) -std=c11 -O0 -g3 \
	-ffunction-sections -fdata-sections -Wall -Wextra
ASFLAGS := $(CPU) $(DEFS) $(INCLUDES) -x assembler-with-cpp
LDFLAGS := $(CPU) -Tld/STM32F429ZITX_FLASH.ld \
	-Wl,--gc-sections -Wl,-Map=$(BUILD)/$(PROJECT).map \
	--specs=nano.specs --specs=nosys.specs

OBJECTS := \
	$(BUILD)/main.o \
	$(BUILD)/board.o \
	$(BUILD)/system_stm32f4xx.o \
	$(BUILD)/startup_stm32f429xx.o

.PHONY: all clean flash size

all: $(BUILD)/$(PROJECT).elf $(BUILD)/$(PROJECT).hex $(BUILD)/$(PROJECT).bin size

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/main.o: src/main.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/board.o: src/board.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/system_stm32f4xx.o: vendor/CMSIS/Device/ST/STM32F4xx/Source/system_stm32f4xx.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/startup_stm32f429xx.o: startup/startup_stm32f429xx.s | $(BUILD)
	$(CC) $(ASFLAGS) -c $< -o $@

$(BUILD)/$(PROJECT).elf: $(OBJECTS)
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@

$(BUILD)/$(PROJECT).hex: $(BUILD)/$(PROJECT).elf
	$(OBJCOPY) -O ihex $< $@

$(BUILD)/$(PROJECT).bin: $(BUILD)/$(PROJECT).elf
	$(OBJCOPY) -O binary $< $@

size: $(BUILD)/$(PROJECT).elf
	$(SIZE) $<

flash: $(BUILD)/$(PROJECT).elf
	openocd -f interface/stlink.cfg -f target/stm32f4x.cfg \
		-c "program $< verify reset exit"

clean:
	rm -rf $(BUILD)
