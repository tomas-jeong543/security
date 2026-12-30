BITS 32
section .text
global hal_unexpected_exception, hal_page_fault, hal_trigger_wp_fault, hal_check_abi
extern cpu_atomic_exchange
hal_unexpected_exception:
    mov dx, 0xF4
    mov eax, 0x2F
    out dx, eax
.halt:
    cli
    hlt
    jmp .halt
hal_trigger_wp_fault:
    mov dword [0x400000], 0xDEADBEEF
.wp_resume:
    ret
hal_page_fault:
    push eax
    mov al, 'H'
    out 0xE9, al
    ; #PF frame: after saved EAX, error code at ESP+4 and EIP at ESP+8
    cmp dword [esp+8], hal_trigger_wp_fault
    jne hal_unexpected_exception
    mov eax, [esp+4]
    mov [hal_fault_error], eax
    inc dword [hal_fault_count]
    mov dword [esp+8], hal_trigger_wp_fault.wp_resume
    mov al, 'R'
    out 0xE9, al
    pop eax
    add esp, 4
    iretd
hal_check_abi:
    push ebp
    push ebx
    push esi
    push edi
    mov ebp, 0x12345678
    mov ebx, 0x87654321
    mov esi, 0xAABBCCDD
    mov edi, 0x55667788
    push dword 8
    push dword abi_word
    call cpu_atomic_exchange
    add esp, 8
    cmp eax, 3
    jne .bad
    cmp dword [abi_word], 8
    jne .bad
    cmp ebp, 0x12345678
    jne .bad
    cmp ebx, 0x87654321
    jne .bad
    cmp esi, 0xAABBCCDD
    jne .bad
    cmp edi, 0x55667788
    jne .bad
    xor eax, eax
    jmp .done
.bad:
    mov eax, 1
.done:
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret
section .data
abi_word: dd 3
section .bss
global hal_fault_count, hal_fault_error
hal_fault_count: resd 1
hal_fault_error: resd 1
section .note.GNU-stack noalloc noexec nowrite progbits
