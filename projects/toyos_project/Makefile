CC := gcc
NASM := nasm
LD := ld
OBJCOPY := objcopy
CFLAGS := -m32 -march=i386 -mpreferred-stack-boundary=2 -mincoming-stack-boundary=2 -ffreestanding -fno-pie -fno-pic -fno-stack-protector -fno-asynchronous-unwind-tables -MMD -MP -Isrc
LDFLAGS := -m elf_i386 -T linker.ld
BOOT_BYTES := 32768
KERNEL_BYTES := 40960
IMAGE := os12.img

C_SRCS := $(sort $(wildcard src/l1_hal/*.c src/l2_core/*.c src/l3_services/*.c))
ASM_SRCS := $(sort $(wildcard src/l1_hal/*.asm src/l2_core/*.asm))
OBJS := build/boot/kernel_entry.o $(patsubst src/%.c,build/%.o,$(C_SRCS)) $(patsubst src/%.asm,build/%.o,$(ASM_SRCS))
DEPFILES := $(patsubst src/%.c,build/%.d,$(C_SRCS))
.DEFAULT_GOAL := all
.PHONY: all clean rebuild check
all: $(IMAGE)

build/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@
build/%.o: src/%.asm
	@mkdir -p $(dir $@)
	$(NASM) -f elf32 $< -o $@
kernel.elf: $(OBJS) linker.ld
	$(LD) $(LDFLAGS) $(OBJS) -o $@
kernel.bin: kernel.elf
	$(OBJCOPY) -O binary $< $@
kernel_padded.bin: kernel.bin
	@test "$$(wc -c < $<)" -le $(KERNEL_BYTES) || { echo "Kernel exceeds 80 sectors"; exit 1; }
	cp $< $@
	truncate -s $(KERNEL_BYTES) $@
boot12.bin: boot12.asm
	$(NASM) -f bin $< -o $@
	@test "$$(wc -c < $@)" -eq $(BOOT_BYTES)
$(IMAGE): boot12.bin kernel_padded.bin
	cat $^ > $@
check: $(IMAGE)
	python3 tests/check_image.py
clean:
	rm -rf build kernel.elf kernel.bin kernel_padded.bin boot12.bin $(IMAGE)
rebuild:
	$(MAKE) clean
	$(MAKE) all
-include $(DEPFILES)
