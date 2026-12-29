INCLUDE build/boot-target/boot_config.ld
ENTRY(kernel_entry)
SECTIONS {
    . = BOOT_KERNEL_LOAD_ADDR;
    __kernel_start = .;
    .text : { KEEP(*(.text.entry)) *(.text .text.*) }
    .rodata ALIGN(4096) : { *(.rodata .rodata.*) }
    /* A real final byte makes file_end match objcopy even if .data is empty. */
    .data ALIGN(4096) : { *(.data .data.*) BYTE(0) }
    __kernel_file_end = .;
    .bss ALIGN(4096) (NOLOAD) : {
        __bss_start = .;
        *(.bss .bss.*) *(COMMON)
        __bss_end = .;
    }
    __kernel_end = .;
    __guard_start = BOOT_GUARD_START;
    __stack_bottom = BOOT_STACK_BOTTOM;
    __stack_top = BOOT_STACK_TOP;
    . = 0x100000;
    .paging ALIGN(4096) (NOLOAD) : {
        __paging_start = .;
        *(.paging .paging.*)
        . = ALIGN(4096);
        __paging_end = .;
    }
    /DISCARD/ : { *(.eh_frame*) *(.comment) *(.note*) }
    ASSERT(kernel_entry == __kernel_start, "kernel entry must be at offset zero")
    ASSERT(__kernel_file_end > __kernel_start, "empty kernel")
    ASSERT(__kernel_file_end - __kernel_start <= BOOT_KERNEL_MAX_BYTES, "kernel exceeds 256KiB")
    ASSERT(__kernel_end <= __guard_start, "kernel overlaps guard/stack")
    ASSERT(__guard_start + 4096 == __stack_bottom, "guard size")
    ASSERT(__stack_top - __stack_bottom == 16384, "stack size")
    ASSERT(BOOT_INFO_ADDR + BOOT_INFO_BYTES <= __kernel_start, "BootInfo overlaps kernel")
}
