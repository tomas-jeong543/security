%include "boot_config.inc"
BITS 32
global kernel_entry
extern kernel_main
extern __bss_start, __bss_end
section .text.entry
kernel_entry:
    ; TODO-02-4: IF=0, SS:ESP already set by Stage 2.
    ; Set DS/ES/FS/GS, EBP=ESP, CLD, clear exactly [__bss_start,__bss_end),
    ; push BootInfo PA and call kernel_main using cdecl, cleanup if returned.
    ; Do not reinitialize SS/ESP and do not touch NOLOAD .paging.
    cli
.halt:
    hlt
    jmp .halt
section .note.GNU-stack noalloc noexec nowrite progbits
