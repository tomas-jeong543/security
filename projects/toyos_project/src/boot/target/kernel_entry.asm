%include "boot_config.inc"
BITS 32
global kernel_entry
extern kernel_main
extern __bss_start, __bss_end
section .text.entry
kernel_entry:
    ; TODO-02-4 implemented; boot-boundary execution tests pending.
    ; IF=0 and SS:ESP are already established by Stage 2.
    cli
    mov ax, BOOT_DATA_SEL
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ebp, esp
    cld

    ; Clear exactly the linker-defined BSS, not the separate NOLOAD paging pool.
    mov edi, __bss_start
    mov ecx, __bss_end
    sub ecx, edi
    mov al, 0
    rep stosb

    ; Keep ESP 16-byte aligned before the cdecl call (one 4-byte argument).
    sub esp, 12
    push BOOT_INFO_ADDR
    call kernel_main
    add esp, 16
.halt:
    cli
    hlt
    jmp .halt
section .note.GNU-stack noalloc noexec nowrite progbits
