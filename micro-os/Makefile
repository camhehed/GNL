ASM      = nasm
CC       = gcc
LD       = ld

ASFLAGS  = -f elf32
CFLAGS   = -m32 -ffreestanding -nostdlib -nostdinc -fno-builtin -fno-stack-protector -fno-pic -O2 -Wall -Wextra -Wno-override-init -Wno-type-limits
LDFLAGS  = -m elf_i386 -T src/linker.ld --oformat binary

SRC      = src
BUILD    = build
TARGET   = os.img

BOOT     = $(BUILD)/boot.bin
ENTRY_O  = $(BUILD)/entry.o
KERNEL_O = $(BUILD)/kernel.o
KERNEL   = $(BUILD)/kernel.bin

all: $(TARGET)

$(BUILD):
	mkdir -p $(BUILD)

$(BOOT): $(SRC)/boot.asm | $(BUILD)
	$(ASM) -f bin $< -o $@

$(ENTRY_O): $(SRC)/entry.asm | $(BUILD)
	$(ASM) $(ASFLAGS) $< -o $@

$(KERNEL_O): $(SRC)/kernel.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(KERNEL): $(ENTRY_O) $(KERNEL_O)
	$(LD) $(LDFLAGS) -o $@ $^

$(TARGET): $(BOOT) $(KERNEL)
	cat $(BOOT) $(KERNEL) > $@
	truncate -s 100K $@

run: $(TARGET)
	qemu-system-i386 -drive format=raw,file=$(TARGET) -m 32M

clean:
	rm -rf $(BUILD) $(TARGET)

.PHONY: all run clean
