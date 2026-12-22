ENTRY(kernel_entry)
SECTIONS
{
    . = 0x10000;
    __kernel_start = .;
    .text ALIGN(4096) : { KEEP(*(.text.entry)) *(.text .text.*) }
    .rodata ALIGN(4096) : { *(.rodata .rodata.*) }
    .data ALIGN(4096) : { *(.data .data.*) }
    __kernel_file_end = .;
    .bss ALIGN(4096) (NOLOAD) : {
        __bss_start = .;
        *(.bss .bss.*) *(COMMON)
        __bss_end = .;
    }
    __kernel_end = .;
    __guard_start = 0x8B000;
    __stack_bottom = 0x8C000;
    __stack_top = 0x90000;
    . = 0x100000;
    .paging ALIGN(4096) (NOLOAD) : {
        __paging_start = .;
        *(.paging .paging.*)
        . = ALIGN(4096);
        __paging_end = .;
    }
    /DISCARD/ : { *(.eh_frame*) *(.comment) *(.note*) }
    ASSERT(__kernel_file_end - __kernel_start <= 40960, "kernel exceeds 80 sectors")
    ASSERT(__kernel_end <= __guard_start, "kernel overlaps guard/stack")
}
