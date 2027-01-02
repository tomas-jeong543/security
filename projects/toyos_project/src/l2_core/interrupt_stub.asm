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

%ifdef TOYOS_INTERRUPT_CANDIDATE
; Candidate-only entry; the existing legacy build does not link fault.c.
global interrupt_double_fault_entry
extern fault_double_fault
interrupt_double_fault_entry:
    ; Establish safe EFLAGS state for entering C.
    cli
    cld

    ; Discard the CPU-pushed zero error code and align for cdecl.
    add esp, 4
    and esp, -16

    ; Dedicated non-returning DF handler, never IRETD/task-return.
    call fault_double_fault

    ; Fail-closed fallback if the non-returning handler returns.
.halt:
    cli
    hlt
    jmp .halt
%endif

section .note.GNU-stack noalloc noexec nowrite progbits
