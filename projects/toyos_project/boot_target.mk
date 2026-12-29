# TODO-02 target-only image. Default 40 KiB os12.img stays unchanged.
# One source for target NASM, C and linker constants.
BOOT_SECTOR_BYTES := 512
BOOT_STAGE1_ADDR := 0x7C00
BOOT_STAGE2_ADDR := 0x7E00
BOOT_STAGE2_SECTORS := 62
BOOT_HEADER_LBA := 63
BOOT_STAGE2_LOAD_SECTORS := 63
BOOT_HEADER_ADDR := 0xFA00
BOOT_KERNEL_LBA := 64
BOOT_KERNEL_SECTORS := 512
BOOT_CHUNK_SECTORS := 64
BOOT_READ_ATTEMPTS := 5
BOOT_KERNEL_LOAD_ADDR := 0x10000
BOOT_INFO_ADDR := 0x5000
BOOT_INFO_BYTES := 4096
BOOT_INFO_MAGIC := 0x46494254
BOOT_KERNEL_MAGIC := 0x4e524b54
BOOT_INFO_VERSION := 1
BOOT_INFO_MAX_ENTRIES := 128
BOOT_INFO_HEADER_BYTES := 12
BOOT_E820_ENTRY_BYTES := 24
BOOT_E820_CALL_LIMIT := 512
BOOT_A20_LOW := 0x6000
BOOT_A20_HIGH := 0x106000
BOOT_RM_STACK_BOTTOM := 0x6004
BOOT_GUARD_START := 0x8B000
BOOT_STACK_BOTTOM := 0x8C000
BOOT_STACK_TOP := 0x90000
BOOT_CODE_SEL := 0x08
BOOT_DATA_SEL := 0x10
BOOT_DAP_BYTES := 16
BOOT_KERNEL_MAX_BYTES := $(shell echo $$(( $(BOOT_KERNEL_SECTORS) * $(BOOT_SECTOR_BYTES) )))
BOOT_STAGE2_MAX_BYTES := $(shell echo $$(( $(BOOT_STAGE2_SECTORS) * $(BOOT_SECTOR_BYTES) )))
BOOT_INFO_WIRE_BYTES := $(shell echo $$(( $(BOOT_INFO_HEADER_BYTES) + $(BOOT_INFO_MAX_ENTRIES) * $(BOOT_E820_ENTRY_BYTES) )))
BOOT_IMAGE_BYTES := $(shell echo $$(( ($(BOOT_KERNEL_LBA) + $(BOOT_KERNEL_SECTORS)) * $(BOOT_SECTOR_BYTES) )))
# Stable diagnostic defaults from DD; 0x7F is study-only, never a success.
BOOT_ERR_EDD := 0x01
BOOT_ERR_STAGE2 := 0x02
BOOT_ERR_MAP := 0x03
BOOT_ERR_MAP_OVERFLOW := 0x04
BOOT_ERR_RANGE := 0x05
BOOT_ERR_HEADER := 0x06
BOOT_ERR_READ := 0x07
BOOT_ERR_CRC := 0x08
BOOT_ERR_A20 := 0x09
BOOT_ERR_IMPORT := 0x0A
BOOT_ERR_TODO := 0x7F

BOOT_CONFIG_NAMES := BOOT_SECTOR_BYTES BOOT_STAGE1_ADDR BOOT_STAGE2_ADDR BOOT_STAGE2_SECTORS BOOT_HEADER_LBA BOOT_STAGE2_LOAD_SECTORS BOOT_HEADER_ADDR BOOT_KERNEL_LBA BOOT_KERNEL_SECTORS BOOT_CHUNK_SECTORS BOOT_READ_ATTEMPTS BOOT_KERNEL_LOAD_ADDR BOOT_INFO_ADDR BOOT_INFO_BYTES BOOT_INFO_MAGIC BOOT_KERNEL_MAGIC BOOT_INFO_VERSION BOOT_INFO_MAX_ENTRIES BOOT_INFO_HEADER_BYTES BOOT_E820_ENTRY_BYTES BOOT_E820_CALL_LIMIT BOOT_A20_LOW BOOT_A20_HIGH BOOT_RM_STACK_BOTTOM BOOT_GUARD_START BOOT_STACK_BOTTOM BOOT_STACK_TOP BOOT_CODE_SEL BOOT_DATA_SEL BOOT_DAP_BYTES BOOT_KERNEL_MAX_BYTES BOOT_STAGE2_MAX_BYTES BOOT_INFO_WIRE_BYTES BOOT_IMAGE_BYTES BOOT_ERR_EDD BOOT_ERR_STAGE2 BOOT_ERR_MAP BOOT_ERR_MAP_OVERFLOW BOOT_ERR_RANGE BOOT_ERR_HEADER BOOT_ERR_READ BOOT_ERR_CRC BOOT_ERR_A20 BOOT_ERR_IMPORT BOOT_ERR_TODO
BT := build/boot-target
BT_CFLAGS := $(CFLAGS) -std=c11 -Wall -Wextra -Werror -DTOYOS_BOOT_TARGET -I$(BT)
BT_OBJS := $(BT)/kernel_entry.o $(BT)/bootinfo_import.o $(BT)/kernel_main.o
.PHONY: boot-target boot-target-check boot-target-host boot-target-config boot-target-force
boot-target: $(BT)/os12-target.img
boot-target-config: $(BT)/boot_config.inc $(BT)/boot_config.h $(BT)/boot_config.ld
boot-target-force:
$(BT)/boot_config.inc: boot_target.mk Makefile boot-target-force
	@mkdir -p $(BT)
	@printf '%s\n' $(foreach k,$(BOOT_CONFIG_NAMES),'%define $(k) $($(k))') > $@.tmp
	@cmp -s $@.tmp $@ && rm $@.tmp || mv $@.tmp $@
$(BT)/boot_config.h: boot_target.mk Makefile boot-target-force
	@mkdir -p $(BT)
	@printf '%s\n' '#ifndef TOYOS_GENERATED_BOOT_CONFIG_H' '#define TOYOS_GENERATED_BOOT_CONFIG_H' $(foreach k,$(BOOT_CONFIG_NAMES),'#define $(k) $($(k))') '#endif' > $@.tmp
	@cmp -s $@.tmp $@ && rm $@.tmp || mv $@.tmp $@
$(BT)/boot_config.ld: boot_target.mk Makefile boot-target-force
	@mkdir -p $(BT)
	@printf '%s\n' $(foreach k,$(BOOT_CONFIG_NAMES),'$(k) = $($(k));') > $@.tmp
	@cmp -s $@.tmp $@ && rm $@.tmp || mv $@.tmp $@
$(BT)/stage1.bin: src/boot/target/stage1.asm $(BT)/boot_config.inc
	$(NASM) -I$(BT)/ -f bin $< -o $@
$(BT)/stage2.bin: src/boot/target/stage2.asm src/boot/target/todo_helpers.inc $(BT)/boot_config.inc
	$(NASM) -I$(BT)/ -Isrc/boot/target/ -f bin $< -o $@
$(BT)/kernel_entry.o: src/boot/target/kernel_entry.asm $(BT)/boot_config.inc
	$(NASM) -I$(BT)/ -f elf32 $< -o $@
$(BT)/%.o: src/boot/target/%.c $(BT)/boot_config.h
	$(CC) $(BT_CFLAGS) -c $< -o $@
-include $(BT)/bootinfo_import.d $(BT)/kernel_main.d
$(BT)/kernel.elf: $(BT_OBJS) src/boot/target/linker.ld $(BT)/boot_config.ld
	$(LD) -m elf_i386 -T src/boot/target/linker.ld $(BT_OBJS) -o $@
$(BT)/kernel.bin: $(BT)/kernel.elf
	$(OBJCOPY) -O binary $< $@
$(BT)/os12-target.img: $(BT)/stage1.bin $(BT)/stage2.bin $(BT)/kernel.bin $(BT)/kernel.elf $(BT)/boot_config.h tools/boot_target_image.py
	python3 tools/boot_target_image.py pack $(BT)
boot-target-check: boot-target
	python3 tools/boot_target_image.py check $(BT)
boot-target-host: boot-target-config $(BT)/bootinfo_import.o $(BT)/kernel_main.o
	python3 tools/boot_target_image.py self-test $(BT)
	$(CC) -std=c11 -Wall -Wextra -Werror -DTOYOS_BOOT_TARGET -I$(BT) -Isrc tests/test_bootinfo_import.c src/boot/target/bootinfo_import.c -o $(BT)/test_bootinfo
	./$(BT)/test_bootinfo

QEMU ?= qemu-system-i386
.PHONY: boot-target-qemu-smoke boot-target-qemu-check
# Before user TODOs: assert E7F. After completion: actual success and error paths.
boot-target-qemu-smoke: boot-target
	python3 tools/check_boot_target_qemu.py $(BT) --qemu $(QEMU) --study
boot-target-qemu-check: boot-target
	python3 tools/check_boot_target_qemu.py $(BT) --qemu $(QEMU)

# Isolated real-mode validate_range tests; other TODOs remain fail-closed.
.PHONY: boot-target-range-test
$(BT)/validate-range.bin: tests/validate_range_rm.asm src/boot/target/todo_helpers.inc $(BT)/boot_config.inc
	$(NASM) -I$(BT)/ -Isrc/boot/target/ -f bin $< -o $@
boot-target-range-test: boot-target-config $(BT)/stage1.bin $(BT)/validate-range.bin
	python3 tools/check_validate_range_qemu.py $(BT) --qemu $(QEMU)
