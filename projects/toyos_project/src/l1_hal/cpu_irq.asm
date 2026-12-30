BITS 32
section .text

global cpu_irq_enable
global cpu_irq_disable
global irq_save_disable_raw
global irq_restore_raw

cpu_irq_enable:
    sti
    ret

cpu_irq_disable:
    cli
    ret

irq_save_disable_raw:
    ; Capture EFLAGS before disabling maskable interrupts.
    pushfd
    pop eax
    cli
    ; Return only normalized IF (bit 9), not the full EFLAGS.
    and eax, 0x200
    shr eax, 9
    ret

irq_restore_raw:
    ; cdecl: first scalar argument is at ESP+4.
    ; Do not pop: ESP must still point to the return address.
    mov eax, [esp + 4]
    cmp eax, 0
    je .set_cli
    sti
    ret

.set_cli:
    cli
    ret

section .note.GNU-stack noalloc noexec nowrite progbits
