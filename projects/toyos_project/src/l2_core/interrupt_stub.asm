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
    ; TODO 8: Establish safe EFLAGS state for entering C.
    ; TODO 9: Prepare the DF stack (CPU has pushed a zero error code).
    ; TODO 10: Transfer to fault_double_fault; never IRETD/task-return.

    ; Fail-closed fallback until the TODOs above are implemented.
.halt:
    cli
    hlt
    jmp .halt
%endif

section .note.GNU-stack noalloc noexec nowrite progbits
