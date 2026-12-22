PREFIX  = arm-none-eabi-
CC      = $(PREFIX)gcc
OBJCOPY = $(PREFIX)objcopy
OBJDUMP = $(PREFIX)objdump
SIZE    = $(PREFIX)size

MCU_ARCH      = cortex-m3
MCU           = -mcpu=$(MCU_ARCH) -mthumb
DEVICE_DEFINE = STM32F10X_MD
DEVICE_SUFFIX = md

DEFS    = -D$(DEVICE_DEFINE) -DUSE_STDPERIPH_DRIVER
# bsp 下各模块放在自己的子目录，递归收集 .c 和 include 路径
BSP_DIRS    = $(shell find bsp -type d)
LIB_DIRS    = $(shell find libs -type d)
INCS        = -Iapp $(addprefix -I,$(BSP_DIRS)) $(addprefix -I,$(LIB_DIRS)) \
              -Idrivers/CMSIS -Idrivers/StdPeriph/inc

C_SOURCES   = $(wildcard app/*.c) $(shell find bsp -name '*.c') \
              $(shell find libs -name '*.c') \
              $(wildcard drivers/StdPeriph/src/*.c) \
              drivers/CMSIS/system_stm32f10x.c

ASM_SOURCES   = linker/startup_stm32f10x_$(DEVICE_SUFFIX)_gnu.s
LINKER_SCRIPT = linker/STM32F103C8Tx_FLASH.ld

ifeq ($(wildcard $(ASM_SOURCES)),)
$(error 启动文件不存在: $(ASM_SOURCES)。需要 GNU 语法版本(以 .syntax unified 开头, 用 .section/.word/.global, 不是 Keil 的 AREA/DCD/EXPORT))
endif
ifeq ($(wildcard $(LINKER_SCRIPT)),)
$(error 链接脚本不存在: $(LINKER_SCRIPT))
endif

CFLAGS  = $(MCU) $(DEFS) $(INCS) -std=gnu11 -ffunction-sections -fdata-sections \
          -fno-common -Wall -Wextra -Og -g3
LDFLAGS = $(MCU) -T$(LINKER_SCRIPT) --specs=nano.specs \
          --specs=nosys.specs -Wl,--gc-sections -Wl,--print-memory-usage \
          -Wl,-Map=$(BUILD)/$(TARGET).map

TARGET  = STM32F1_Project
BUILD   = build
ELF     = $(BUILD)/$(TARGET).elf
HEX     = $(BUILD)/$(TARGET).hex
BIN     = $(BUILD)/$(TARGET).bin
LST     = $(BUILD)/$(TARGET).lst

OBJECTS  = $(patsubst %.c,$(BUILD)/%.o,$(C_SOURCES))
OBJECTS += $(patsubst %.s,$(BUILD)/%.o,$(ASM_SOURCES))

all: $(ELF) $(HEX) $(BIN) $(LST)

$(ELF): $(OBJECTS)
	@mkdir -p $(dir $@)
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@
	$(SIZE) $@

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: %.s
	@mkdir -p $(dir $@)
	$(CC) $(MCU) -c $< -o $@

$(HEX): $(ELF)
	$(OBJCOPY) -O ihex $< $@

$(BIN): $(ELF)
	$(OBJCOPY) -O binary $< $@

$(LST): $(ELF)
	$(OBJDUMP) -d -S $< > $@

# 下载：跳过芯片ID校验，100kHz SWD，无NRST（常用最小系统）
# 如果板子接了 NRST，切换注释版本
flash: $(HEX)
	openocd -f interface/stlink.cfg \
	-c "set CPUTAPID 0" \
	-f target/stm32f1x.cfg \
	-c "adapter speed 100" \
	-c "reset_config none" \
	-c "program $(HEX) verify reset exit"

# flash: $(HEX)
# 	openocd -f interface/stlink.cfg \
# 	-c "set CPUTAPID 0" \
# 	-f target/stm32f1x.cfg \
# 	-c "adapter speed 100" \
# 	-c "reset_config srst_only srst_nogate connect_assert_srst" \
# 	-c "program $(HEX) verify reset exit"

reset:
	openocd -f interface/stlink.cfg \
	-c "set CPUTAPID 0" \
	-f target/stm32f1x.cfg \
	-c "adapter speed 100" \
	-c "reset init" \
	-c "shutdown"

erase:
	openocd -f interface/stlink.cfg \
	-c "set CPUTAPID 0" \
	-f target/stm32f1x.cfg \
	-c "adapter speed 100" \
	-c "reset_config none" \
	-c "flash erase_sector 0 0 last" \
	-c "shutdown"

clean:
	rm -rf $(BUILD)

.PHONY: all flash reset erase clean
