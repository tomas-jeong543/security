%include "boot_config.inc"
BITS 16
ORG BOOT_STAGE2_ADDR

; Stage 2 orchestration: mandatory gates, fail-stop, no BIOS after PM.
stage2_start:
    xor ax, ax
    mov ds, ax
    mov es, ax
    cld
    mov [boot_drive], dl
    mov si, msg_s2
    call mark

    call collect_e820
    jc boot_fail
    call validate_low_reservations
    jc boot_fail
    call validate_boot_ranges
    jc boot_fail
    mov dword [BOOT_INFO_ADDR], BOOT_INFO_MAGIC
    mov si, msg_map
    call mark

    call validate_header
    jc boot_fail
    call load_kernel
    jc boot_fail
    mov si, msg_load
    call mark

    call verify_kernel
    jc boot_fail
    mov si, msg_crc
    call mark
    call enable_a20_checked
    jc boot_fail
    mov si, msg_a20
    call mark
    mov si, msg_pm
    call mark
    jmp enter_protected_mode

; E820: preserve firmware order, normalize only 20B attributes.
; CF=1 on error, AL=BootError. No magic published here.
collect_e820:
    pushad
    push es
    xor ax, ax
    mov es, ax
    mov di, BOOT_INFO_ADDR
    mov cx, BOOT_INFO_BYTES / 2
    rep stosw
    mov byte [BOOT_INFO_ADDR + 8], 0
    mov al, [boot_drive]
    mov [BOOT_INFO_ADDR + 8], al
    mov word [BOOT_INFO_ADDR + 4], BOOT_INFO_VERSION
    mov word [e820_budget], BOOT_E820_CALL_LIMIT
    xor ebx, ebx
.next:
    cmp word [e820_budget], 0
    je .invalid
    dec word [e820_budget]
    mov ax, [BOOT_INFO_ADDR + 6]
    imul ax, BOOT_E820_ENTRY_BYTES
    add ax, BOOT_INFO_ADDR + BOOT_INFO_HEADER_BYTES
    ; Index 128 uses the unused reservation tail for termination probing.
    mov di, ax
    mov dword [es:di + 20], 1
    mov eax, 0xE820
    mov edx, 0x534D4150
    mov ecx, BOOT_E820_ENTRY_BYTES
    push di
    push ds
    push es
    int 0x15
    pop es
    pop ds
    pop di
    cld
    jc .carry_end
    cmp eax, 0x534D4150
    jne .invalid
    cmp ecx, 20
    je .short_entry
    cmp ecx, BOOT_E820_ENTRY_BYTES
    jne .invalid
    jmp .size_ok
.short_entry:
    mov dword [es:di + 20], 1
.size_ok:
    cmp word [BOOT_INFO_ADDR + 6], BOOT_INFO_MAX_ENTRIES
    jae .overflow
    inc word [BOOT_INFO_ADDR + 6]
    test ebx, ebx
    jnz .next
    jmp .success
.carry_end:
    ; Some BIOSes end with CF on the call after the final valid record.
    cmp word [BOOT_INFO_ADDR + 6], 0
    je .invalid
    ; Discard any bytes from the failed call (including probe scratch).
    xor ax, ax
    mov cx, BOOT_E820_ENTRY_BYTES / 2
    rep stosw
.success:
    pop es
    popad
    clc
    ret
.overflow:
    pop es
    popad
    mov al, BOOT_ERR_MAP_OVERFLOW
    stc
    ret
.invalid:
    pop es
    popad
    mov al, BOOT_ERR_MAP
    stc
    ret

; BDA conventional RAM end and EBDA start must not intersect bootstrap,
; kernel, guard or initial stack. E820 coverage is checked independently.
validate_low_reservations:
    movzx eax, word [0x413]
    shl eax, 10
    cmp eax, BOOT_STACK_TOP
    jb .bad
    movzx eax, word [0x40E]
    test eax, eax
    jz .ok
    shl eax, 4
    cmp eax, BOOT_STACK_TOP
    jb .bad
.ok:
    clc
    ret
.bad:
    mov al, BOOT_ERR_RANGE
    stc
    ret

; Required disjoint low regions + kernel/static/guard/stack and high A20 byte.
; validate_range is the user's implementation; EAX=start, ECX=length.
validate_boot_ranges:
    mov eax, BOOT_INFO_ADDR
    mov ecx, BOOT_INFO_BYTES
    call validate_range
    jc .done
    mov eax, BOOT_A20_LOW
    mov ecx, BOOT_RM_STACK_BOTTOM - BOOT_A20_LOW
    call validate_range
    jc .done
    mov eax, BOOT_RM_STACK_BOTTOM
    mov ecx, BOOT_STAGE1_ADDR - BOOT_RM_STACK_BOTTOM
    call validate_range
    jc .done
    mov eax, BOOT_STAGE1_ADDR
    mov ecx, BOOT_HEADER_ADDR + BOOT_SECTOR_BYTES - BOOT_STAGE1_ADDR
    call validate_range
    jc .done
    mov eax, BOOT_KERNEL_LOAD_ADDR
    mov ecx, BOOT_STACK_TOP - BOOT_KERNEL_LOAD_ADDR
    call validate_range
    jc .done
    mov eax, BOOT_A20_HIGH
    mov ecx, 1
    call validate_range
.done:
    ret

validate_header:
    cmp dword [BOOT_HEADER_ADDR], BOOT_KERNEL_MAGIC
    jne .bad
    mov eax, [BOOT_HEADER_ADDR + 4]
    test eax, eax
    jz .bad
    cmp eax, BOOT_KERNEL_MAX_BYTES
    ja .bad
    mov [raw_size], eax
    clc
    ret
.bad:
    mov al, BOOT_ERR_HEADER
    stc
    ret

; One EDD BIOS attempt, NOT the retry or kernel-loading algorithm.
; Caller supplies read_lba (dword), read_pa (dword), read_count (word).
; Preserve request, all registers except AL on error, and DS/ES.
edd_read_once:
    pushad
    movzx ecx, word [read_count]
    test ecx, ecx
    jz .bad
    cmp ecx, BOOT_CHUNK_SECTORS
    ja .bad
    mov eax, [read_pa]
    cmp eax, BOOT_KERNEL_LOAD_ADDR
    jb .bad
    mov edx, ecx
    shl edx, 9
    add edx, eax
    jc .bad
    cmp edx, BOOT_KERNEL_LOAD_ADDR + BOOT_KERNEL_MAX_BYTES
    ja .bad
    ; Last byte must be in the same physical 64KiB window as first.
    dec edx
    xor edx, eax
    test edx, 0xFFFF0000
    jnz .bad
    mov edx, [read_lba]
    cmp edx, BOOT_KERNEL_LBA
    jb .bad
    add edx, ecx
    jc .bad
    cmp edx, BOOT_KERNEL_LBA + BOOT_KERNEL_SECTORS
    ja .bad
    ; Reject mismatched LBA and PA under fixed linear kernel layout.
    mov edx, [read_lba]
    sub edx, BOOT_KERNEL_LBA
    shl edx, 9
    add edx, BOOT_KERNEL_LOAD_ADDR
    cmp edx, eax
    jne .bad
    mov word [dap], 0x0010
    mov [dap + 2], cx
    mov edx, eax
    and ax, 0x000F
    mov [dap + 4], ax
    shr edx, 4
    mov [dap + 6], dx
    mov eax, [read_lba]
    mov [dap + 8], eax
    mov dword [dap + 12], 0
    mov si, dap
    mov ah, 0x42
    mov dl, [boot_drive]
    push ds
    push es
    int 0x13
    pop es
    pop ds
    cld
    jc .bad
    test ah, ah
    jnz .bad
    mov ax, [read_count]
    cmp [dap + 2], ax
    jne .bad
    popad
    clc
    ret
.bad:
    popad
    mov al, BOOT_ERR_READ
    stc
    ret

verify_kernel:
    mov eax, BOOT_KERNEL_LOAD_ADDR
    mov ecx, [raw_size]
    call crc32_kernel
    jc .done
    cmp eax, [BOOT_HEADER_ADDR + 8]
    jne .bad
    clc
.done:
    ret
.bad:
    mov al, BOOT_ERR_CRC
    stc
    ret

; Enable Fast A20 then test low/high alias; restore both bytes on ALL paths.
enable_a20_checked:
    pushf
    cli
    pushad
    push es
    in al, 0x92
    and al, 0xFE
    or al, 2
    out 0x92, al
    mov ax, 0xFFFF
    mov es, ax
    mov si, BOOT_A20_LOW
    mov di, BOOT_A20_HIGH - 0xFFFF0
    mov bl, [si]
    mov bh, [es:di]
    mov byte [si], 0
    mov byte [es:di], 0xFF
    cmp byte [si], 0
    ; MOV and POP do not change the comparison flags.
    mov [es:di], bh
    mov [si], bl
    jne .bad
    pop es
    popad
    popf
    clc
    ret
.bad:
    pop es
    popad
    popf
    mov al, BOOT_ERR_A20
    stc
    ret

; No general data memory access after this far jump before Kernel Entry.
enter_protected_mode:
    cli
    lgdt [gdt_descriptor]
    mov eax, cr0
    and eax, 0x7FFFFFFF
    or eax, 1
    mov cr0, eax
    jmp dword BOOT_CODE_SEL:protected_entry
BITS 32
protected_entry:
    mov ax, BOOT_DATA_SEL
    mov ss, ax
    mov esp, BOOT_STACK_TOP
    jmp BOOT_KERNEL_LOAD_ADDR
BITS 16

; Short VGA progress strings at row 0. DS must be zero.
mark:
    pusha
    push es
    mov ax, 0xB800
    mov es, ax
    mov di, [vga_offset]
.next:
    lodsb
    test al, al
    jz .done
    mov ah, 0x07
    stosw
    jmp .next
.done:
    mov [vga_offset], di
    pop es
    popa
    ret
boot_fail:
    cli
    cld
    mov bl, al
    mov ax, 0xB800
    mov es, ax
    mov di, 160 ; second row
    mov ax, 0x4F45
    stosw
    mov al, bl
    shr al, 4
    call hex_digit
    stosw
    mov al, bl
    and al, 0x0F
    call hex_digit
    stosw
.halt:
    hlt
    jmp .halt
hex_digit:
    cmp al, 9
    jbe .decimal
    add al, 'A'-10
    jmp .attr
.decimal:
    add al, '0'
.attr:
    mov ah, 0x4F
    ret

%include "todo_helpers.inc"

msg_s2: db 'S2 ',0
msg_map: db 'MAP ',0
msg_load: db 'LOAD ',0
msg_crc: db 'CRC ',0
msg_a20: db 'A20 ',0
msg_pm: db 'PM ',0
boot_drive: db 0
align 4, db 0
e820_budget: dw 0
vga_offset: dw 0
raw_size: dd 0
read_lba: dd 0
read_pa: dd 0
read_count: dw 0
align 4, db 0
dap: times BOOT_DAP_BYTES db 0
align 8, db 0
gdt_start:
    dq 0
gdt_code:
    dq 0x00CF9A000000FFFF
gdt_data:
    dq 0x00CF92000000FFFF
gdt_end:
gdt_descriptor:
    dw gdt_end-gdt_start-1
    dd gdt_start
times BOOT_STAGE2_MAX_BYTES-($-$$) db 0
