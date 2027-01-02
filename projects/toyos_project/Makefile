CC := gcc
NASM := nasm
LD := ld
OBJCOPY := objcopy
CFLAGS := -m32 -march=i386 -mpreferred-stack-boundary=2 -mincoming-stack-boundary=2 -ffreestanding -fno-pie -fno-pic -fno-stack-protector -fno-asynchronous-unwind-tables -MMD -MP -Isrc
LDFLAGS := -m elf_i386 -T linker.ld
BOOT_BYTES := 32768
KERNEL_BYTES := 40960
IMAGE := os12.img

# Kernel layers only; L5 user programs need a separate build.
KERNEL_DIRS := $(wildcard src/l[1-4]_*)
C_SRCS := $(filter-out %.skeleton.c,$(sort $(shell find $(KERNEL_DIRS) -type f -name '*.c')))
# Target-only API placeholders are intentionally never linked into os12.img.
ASM_SRCS := $(sort $(shell find $(KERNEL_DIRS) -type f -name '*.asm'))
OBJS := build/boot/kernel_entry.o $(patsubst src/%.c,build/%.o,$(C_SRCS)) $(patsubst src/%.asm,build/%.o,$(ASM_SRCS))
DEPFILES := $(patsubst src/%.c,build/%.d,$(C_SRCS))
.DEFAULT_GOAL := all
HOST_TEST := build/host/test_core
HOST_SRCS := tests/test_core.c src/l2_core/keyboard.c src/l2_core/console.c src/l3_services/shell.c
HOST_HEADERS := $(shell find $(KERNEL_DIRS) -type f -name '*.h')
.PHONY: all clean rebuild check test test-host check-interfaces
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
$(HOST_TEST): $(HOST_SRCS) $(HOST_HEADERS) Makefile
	@mkdir -p $(dir $@)
	$(CC) -std=c11 -Wall -Wextra -Werror -Isrc $(HOST_SRCS) -o $@
test-host: $(HOST_TEST)
	./$(HOST_TEST)
check-interfaces:
	python3 tests/check_interfaces.py
test: check test-host check-interfaces
	python3 tests/check_layers.py
clean:
	rm -rf build kernel.elf kernel.bin kernel_padded.bin boot12.bin $(IMAGE)
rebuild:
	$(MAKE) clean
	$(MAKE) all
-include $(DEPFILES)

.PHONY: check-types practice-units
check-interfaces: check-types practice-units
check-types:
	@mkdir -p build/host
	python3 tests/check_types.py
	$(CC) -std=c11 -Wall -Wextra -Werror -Isrc tests/test_lifetime.c -o build/host/test_lifetime
	./build/host/test_lifetime

# Unit conversion regression tests (also run by check-interfaces).
practice-units:
	@mkdir -p build/host
	$(CC) -std=c11 -Wall -Wextra -Werror -Isrc tests/test_units.c src/common/units.c -o build/host/test_units
	./build/host/test_units

# Isolated TODO-02 target; default all remains the legacy image.
include boot_target.mk

# TODO-03-5 mandatory aggregate suites; isolated targets remain for debugging.
.PHONY: test-hal-host test-hal-ring0
test-hal-host:
	python3 tests/hal/run_host.py --cc "$(CC)"
	$(MAKE) test-hal-irq-host test-hal-paging-host test-hal-pic-dispatch-host
test-hal-ring0:
	python3 tests/hal/run_ring0.py --cc "$(CC)" --nasm "$(NASM)" --qemu "$(QEMU)"
	$(MAKE) test-hal-descriptor-ring0 QEMU="$(QEMU)"


# TODO-03-1a: separate wrapper test and real Ring0 IRQ gate.
.PHONY: test-hal-irq-host test-hal-irq-ring0
test-hal-irq-host:
	@mkdir -p build/hal-test/host
	$(CC) -std=c11 -Wall -Wextra -Werror -Isrc tests/hal/test_irq_wrapper.c src/l1_hal/cpu_irq_wrapper.c -o build/hal-test/host/irq-wrapper
	./build/hal-test/host/irq-wrapper
test-hal-irq-ring0:
	python3 tests/hal/run_ring0.py --irq-only --cc "$(CC)" --nasm "$(NASM)" --qemu "$(QEMU)"


# TODO-03-1b: typed paging wrapper checks and original HAL-T03 Ring0 gate.
.PHONY: test-hal-paging-host test-hal-paging-ring0
test-hal-paging-host:
	@mkdir -p build/hal-test/host
	$(CC) -std=c11 -Wall -Wextra -Werror -Isrc tests/hal/test_paging_wrapper.c src/l1_hal/cpu_paging_wrapper.c -o build/hal-test/host/paging-wrapper
	./build/hal-test/host/paging-wrapper
test-hal-paging-ring0:
	python3 tests/hal/run_ring0.py --paging-only --cc "$(CC)" --nasm "$(NASM)" --qemu "$(QEMU)"

# TODO-03-1c: original HAL-T01 atomic host and isolated Ring0 checks.
.PHONY: test-hal-atomic-host test-hal-atomic-ring0
test-hal-atomic-host:
	python3 tests/hal/run_host.py atomic --cc "$(CC)"
test-hal-atomic-ring0:
	python3 tests/hal/run_ring0.py --atomic-only --cc "$(CC)" --nasm "$(NASM)" --qemu "$(QEMU)"

.PHONY: test-hal-descriptor-ring0
test-hal-descriptor-ring0:
	python3 tests/hal/run_ring0.py --descriptor-only --cc "$(CC)" --nasm "$(NASM)" --qemu "$(QEMU)"

# TODO-03-2a: run PIC initialization and mask tests before spurious/EOI implementation.
.PHONY: test-hal-pic-mask-host
test-hal-pic-mask-host:
	python3 tests/hal/run_host.py --pic-mask-only --cc "$(CC)"

# TODO-03-2b: required complete PIC host contract and legacy IRQ1 dispatch.
.PHONY: test-hal-pic-host test-hal-pic-dispatch-host
test-hal-pic-host: test-hal-pic-dispatch-host
	python3 tests/hal/run_host.py pic --cc "$(CC)"
test-hal-pic-dispatch-host:
	@mkdir -p build/hal-test/host
	$(CC) -std=c11 -Wall -Wextra -Werror -Isrc tests/hal/test_pic_dispatch.c src/l2_core/irq_dispatch.c -o build/hal-test/host/pic-dispatch
	./build/hal-test/host/pic-dispatch

# TODO-03-3a: original HAL-T07 PIT frequency/divisor contract.
.PHONY: test-hal-pit-host
test-hal-pit-host:
	python3 tests/hal/run_host.py pit --cc "$(CC)"

# TODO-03-4a: original HAL-T08 UART bounded polling contract.
.PHONY: test-hal-serial-host
test-hal-serial-host:
	python3 tests/hal/run_host.py serial --cc "$(CC)"

# TODO-03-4b: existing HAL-T09 cursor contract.
.PHONY: test-hal-vga-host
test-hal-vga-host:
	python3 tests/hal/run_host.py vga --cc "$(CC)"


# TODO-04 contract gates; baseline image and prior HAL targets remain unchanged.
.PHONY: test-interrupt-abi test-interrupt-host test-interrupt-ring0
test-interrupt-abi:
	$(CC) -m32 -march=i386 -std=c11 -ffreestanding -Wall -Wextra -Werror -Isrc -fsyntax-only tests/interrupt/test_abi.c
test-interrupt-host:
	python3 tests/interrupt/run_host.py --cc "$(CC)"
# Aggregate retains the previous all-images behavior, even when one mode fails.
.PHONY: test-interrupt-ring0-normal test-interrupt-ring0-descriptors
test-interrupt-ring0:
	@status=0; $(MAKE) test-interrupt-ring0-normal || status=1; \
	  $(MAKE) test-interrupt-ring0-fatal || status=1; exit $$status
test-interrupt-ring0-descriptors:
	python3 tests/interrupt/run_ring0.py --cc "$(CC)" --nasm "$(NASM)" --qemu "$(QEMU)" --case descriptors

test-interrupt-ring0-normal: test-interrupt-ring0-descriptors
	python3 tests/interrupt/run_ring0.py --cc "$(CC)" --nasm "$(NASM)" --qemu "$(QEMU)"

# Completed dependency integration: real C HAL/Keyboard/Console/Shell.
.PHONY: test-interrupt-integration
test-interrupt-integration: test-interrupt-real-hal
.PHONY: test-interrupt-real-hal
test-interrupt-real-hal:
	python3 tests/interrupt/run_host.py --real-hal --cc "$(CC)"

.PHONY: test-interrupt-ring0-fatal
test-interrupt-ring0-fatal:
	@status=0; for mode in page-fault double-fault double-fault-delivery; do \
	  python3 tests/interrupt/run_ring0.py --cc "$(CC)" --nasm "$(NASM)" --qemu "$(QEMU)" --case $$mode || status=1; \
	done; exit $$status
