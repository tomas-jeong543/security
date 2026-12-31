BITS 32
section .text
global ie_probe_ud, ie_ud_fault, ie_ud_resume
global ie_probe_gp, ie_gp_fault, ie_gp_resume
; Real hardware exceptions, not INT n. Returning test dispatcher edits EIP.
ie_probe_ud:
    mov eax, 0x12345678
ie_ud_fault:
    ud2
ie_ud_resume:
    ret
ie_probe_gp:
    mov eax, 0x0000fff8
ie_gp_fault:
    mov ds, ax
ie_gp_resume:
    ret
section .note.GNU-stack noalloc noexec nowrite progbits
