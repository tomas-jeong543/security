; BIOS loads exactly one sector. Stage 1 never reads the kernel itself.
%include "boot_config.inc"
BITS 16
ORG BOOT_STAGE1_ADDR

    jmp 0:normalized
normalized:
    cli
    xor ax, ax
    mov ss, ax
    mov sp, BOOT_STAGE1_ADDR
    mov ds, ax
    mov es, ax
    cld
    mov [drive], dl
    sti

    ; EDD installation check (AH=41h), require packet interface bit.
    mov ax, 0x4100
    mov bx, 0x55AA
    mov dl, [drive]
    push ds
    push es
    int 0x13
    pop es
    pop ds
    cld
    jc no_edd
    cmp bx, 0xAA55
    jne no_edd
    test cx, 1
    jz no_edd

    mov byte [attempts], BOOT_READ_ATTEMPTS
.retry:
    ; BIOS may modify DAP, so reconstruct ALL 16 bytes per attempt.
    mov si, request
    mov di, dap
    mov cx, BOOT_DAP_BYTES / 2
    rep movsw
    mov si, dap
    mov ah, 0x42
    mov dl, [drive]
    push ds
    push es
    int 0x13
    pop es
    pop ds
    cld
    jc .failed
    test ah, ah
    jnz .failed
    cmp word [dap + 2], BOOT_STAGE2_LOAD_SECTORS
    jne .failed
    mov dl, [drive]
    jmp 0:BOOT_STAGE2_ADDR
.failed:
    dec byte [attempts]
    jnz .retry
    mov al, BOOT_ERR_STAGE2
    jmp fail
no_edd:
    mov al, BOOT_ERR_EDD
fail:
    ; Current Stage1 errors are 01 and 02. VGA works without the BIOS.
    mov bx, 0xB800
    mov es, bx
    mov word [es:0], 0x4F45 ; E
    mov word [es:2], 0x4F30 ; 0
    add al, '0'
    mov ah, 0x4F
    mov [es:4], ax
    cli
.halt:
    hlt
    jmp .halt

drive: db 0
attempts: db 0
align 4, db 0
request:
    db 0x10, 0
    dw BOOT_STAGE2_LOAD_SECTORS, BOOT_STAGE2_ADDR, 0
    dq 1
dap: times BOOT_DAP_BYTES db 0
times BOOT_SECTOR_BYTES-2-($-$$) db 0
dw 0xAA55
