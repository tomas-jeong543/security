BITS 32
section .text
global ie_probe_ud, ie_ud_fault, ie_ud_resume
global ie_probe_gp, ie_gp_fault, ie_gp_resume
; Real hardware exceptions, not INT n. Returning test dispatcher edits EIP.
ie_probe_ud:
    push ebp
    push ebx
    push esi
    push edi
    push fs
    push gs
    mov ax, 0x23
    mov fs, ax
    xor eax, eax
    mov gs, ax
    mov eax, 0x12345678
    mov ebx, 0x11223344
    mov ecx, 0x22334455
    mov edx, 0x33445566
    mov esi, 0x44556677
    mov edi, 0x55667788
    mov ebp, 0x66778899
    std
    stc
ie_ud_fault:
    ud2
ie_ud_resume:
    pushfd
    cmp eax, 0x12345678
    jne .fail
    cmp ebx, 0x11223344
    jne .fail
    cmp ecx, 0x22334455
    jne .fail
    cmp edx, 0x33445566
    jne .fail
    cmp esi, 0x44556677
    jne .fail
    cmp edi, 0x55667788
    jne .fail
    cmp ebp, 0x66778899
    jne .fail
    mov cx, fs
    cmp cx, 0x23
    jne .fail
    mov cx, gs
    test cx, cx
    jnz .fail
    pop ecx
    and ecx, 0x601
    cmp ecx, 0x401 ; DF/CF restored, IF still clear
    jne .bad
    jmp .restore
.fail:
    add esp, 4
.bad:
    xor eax, eax
.restore:
    cld
    pop gs
    pop fs
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret
ie_probe_gp:
    mov eax, 0x0000fff8
ie_gp_fault:
    mov ds, ax
ie_gp_resume:
    ret
section .note.GNU-stack noalloc noexec nowrite progbits
