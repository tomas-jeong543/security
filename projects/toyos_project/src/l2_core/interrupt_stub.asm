[BITS 32]
section .text
global keyboard_irq_stub
extern irq_dispatch

keyboard_irq_stub:
    pushad
    cld
    push dword 0x21
    call irq_dispatch
    add esp, 4
    popad
    iretd

section .note.GNU-stack noalloc noexec nowrite progbits
