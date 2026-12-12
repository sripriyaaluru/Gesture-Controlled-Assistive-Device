# Makefile - optional GCC build (Keil uVision users can ignore this file).
#
#   make          build build/gesture_device.hex for the LPC1768
#   make test     compile and run the gesture tests on your PC
#   make clean    remove build output
#
# Needs: arm-none-eabi-gcc (GNU Arm Embedded Toolchain) for the firmware,
#        any C compiler (gcc / clang) for the tests.

TARGET   := gesture_device
BUILD    := build

CROSS    := arm-none-eabi-
CC       := $(CROSS)gcc
OBJCOPY  := $(CROSS)objcopy
SIZE     := $(CROSS)size
HOSTCC   ?= gcc

SRCS     := $(wildcard src/*.c) gcc/startup_lpc1768.c gcc/system_lpc1768.c
OBJS     := $(patsubst %.c,$(BUILD)/%.o,$(SRCS))

CPU      := -mcpu=cortex-m3 -mthumb
CFLAGS   := $(CPU) -std=c99 -Os -g -Wall -Wextra \
            -ffunction-sections -fdata-sections -Iinc -Igcc
LDFLAGS  := $(CPU) -T gcc/lpc1768.ld -nostartfiles \
            --specs=nano.specs --specs=nosys.specs \
            -Wl,--gc-sections -Wl,-Map=$(BUILD)/$(TARGET).map
LDLIBS   := -lm

.PHONY: all test clean

all: $(BUILD)/$(TARGET).hex
	@$(SIZE) $(BUILD)/$(TARGET).elf

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/$(TARGET).elf: $(OBJS)
	$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(BUILD)/$(TARGET).hex: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O ihex $< $@

test:
	@mkdir -p $(BUILD)
	$(HOSTCC) -std=c99 -Wall -Wextra -Iinc test/test_gesture.c src/gesture.c -lm -o $(BUILD)/test_gesture
	./$(BUILD)/test_gesture

clean:
	rm -rf $(BUILD)
