[BITS 32]
section .text
global cpu_load_gdt, cpu_load_idt, cpu_load_tr, cpu_load_segments
cpu_load_gdt:
    mov eax, [esp + 4]
    lgdt [eax]
    ret
cpu_load_idt:
    mov eax, [esp + 4]
    lidt [eax]
    ret
cpu_load_tr:
    mov ax, [esp + 4]
    ltr ax
    ret
; User implementation, corrected operand size; Ring0 flat segments, IF off.
cpu_load_segments:
    movzx eax, word [esp + 4]
    push eax
    push dword .reload
    retf
.reload:
    movzx edx, word [esp + 8]
    mov ds, dx
    mov es, dx
    mov fs, dx
    mov gs, dx
    mov ss, dx
    ret
section .note.GNU-stack noalloc noexec nowrite progbits
