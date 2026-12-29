; User work. Real-mode ABI: CF=0 success; CF=1 AL=BootError on failure.
; Preserve BX/BP/SI/DI and DS/ES, balanced stack; EAX/ECX/EDX scratch.
; Do not remove fail-closed returns until implementation is tested.

validate_range:
    pushad
    ; TODO-02-1a: validate requested half-open range.
    mov [range_start], eax
    cmp ecx, 0
    je .invalid
    add eax, ecx
    jc .invalid
    mov [range_end], eax

    ; Pass 1: check descriptor arithmetic and reserved overlaps.
    mov si, BOOT_INFO_ADDR + BOOT_INFO_HEADER_BYTES
    mov di, [BOOT_INFO_ADDR + 6]
.check_entry:
    test di, di
    jz .coverage_init

    ; TODO-02-1b: 64-bit entry end.
    mov eax, [si]
    mov edx, [si + 4]
    add eax, [si + 8]
    adc edx, [si + 12]
    jc .invalid

    ; TODO-02-1c: skip disabled/empty entries.
    mov ecx, [si + 8]
    or ecx, [si + 12]
    jz .next_entry
    test dword [si + 20], 1
    jz .next_entry

    ; TODO-02-1d: reserved overlap has priority over usable RAM.
    cmp dword [si + 16], 1
    je .next_entry
    cmp dword [si + 4], 0
    jne .next_entry
    mov ecx, [si]
    cmp ecx, [range_end]
    jae .next_entry
    test edx, edx
    jnz .invalid
    cmp eax, [range_start]
    jbe .next_entry
    jmp .invalid
.next_entry:
    add si, BOOT_E820_ENTRY_BYTES
    dec di
    jmp .check_entry

    ; Pass 2: cover the complete range across unsorted usable entries.
.coverage_init:
    mov eax, [range_start]
    mov [range_cursor], eax
.coverage_loop:
    mov eax, [range_cursor]
    cmp eax, [range_end]
    jae .success
    mov [range_best], eax
    mov si, BOOT_INFO_ADDR + BOOT_INFO_HEADER_BYTES
    mov di, [BOOT_INFO_ADDR + 6]
.scan_usable:
    test di, di
    jz .check_progress

    ; TODO-02-1e: find furthest usable end covering cursor.
    mov eax, [si]
    mov edx, [si + 4]
    add eax, [si + 8]
    adc edx, [si + 12]
    jc .invalid
    test dword [si + 20], 1
    jz .next_usable
    cmp dword [si + 16], 1
    jne .next_usable
    cmp dword [si + 4], 0
    jne .next_usable
    mov ecx, [si]
    cmp ecx, [range_cursor]
    ja .next_usable
    mov ebx, [range_end]
    test edx, edx
    jnz .update_best
    cmp eax, [range_cursor]
    jbe .next_usable
    cmp eax, [range_end]
    jae .update_best
    mov ebx, eax
.update_best:
    cmp ebx, [range_best]
    jbe .next_usable
    mov [range_best], ebx
.next_usable:
    add si, BOOT_E820_ENTRY_BYTES
    dec di
    jmp .scan_usable

.check_progress:
    ; TODO-02-1f: require strict forward progress.
    mov eax, [range_best]
    cmp eax, [range_cursor]
    jbe .invalid
    mov [range_cursor], eax
    jmp .coverage_loop
.success:
    popad
    clc
    ret
.invalid:
    popad
    mov al, BOOT_ERR_RANGE
    stc
    ret

align 4, db 0
range_start:  dd 0
range_end:    dd 0
range_cursor: dd 0
range_best:   dd 0

; Range-only fixture excludes unrelated BIOS load and CRC helpers.
%ifndef TOYOS_VALIDATE_RANGE_ONLY
edd_read_block:
    ; TODO-02-2a implemented; targeted execution tests pending.
    ; read_lba/read_pa/read_count remain unchanged across attempts.
    mov cx, BOOT_READ_ATTEMPTS
.retry:
    call edd_read_once
    jnc .success
    sub cx, 1
    jnz .retry
.failed:
    mov al, BOOT_ERR_READ
    stc
    ret
.success:
    clc
    ret

load_kernel:
    ; TODO-02-2b implemented; targeted execution tests pending.
    mov word [load_remaining], BOOT_KERNEL_SECTORS
    mov dword [read_lba], BOOT_KERNEL_LBA
    mov dword [read_pa], BOOT_KERNEL_LOAD_ADDR
.loop:
    cmp word [load_remaining], 0
    je .success

    mov eax, BOOT_CHUNK_SECTORS
    movzx ecx, word [load_remaining]
    mov edx, [read_pa]
    and edx, 0xFFFF
    neg edx
    add edx, 0x10000
    shr edx, 9

    ; Minimum of chunk limit, remaining sectors and boundary limit.
    cmp eax, ecx
    jbe .check_boundary
    mov eax, ecx
.check_boundary:
    cmp eax, edx
    jbe .save_count
    mov eax, edx
.save_count:
    mov [read_count], ax

    call edd_read_block
    jc .failed

    ; Commit the completed transfer only on success.
    movzx eax, word [read_count]
    add [read_lba], eax
    sub [load_remaining], ax
    shl eax, 9
    add [read_pa], eax
    jmp .loop
.success:
    clc
    ret
.failed:
    stc
    ret

load_remaining: dw 0

crc32_kernel:
    ; TODO-02-3 implemented; targeted execution tests pending.
    ; Input range was validated by Stage 2; EAX=PA, ECX=raw byte length.
    ; CRC32/ISO-HDLC reflected, return EAX=CRC and CF clear.
    push bx
    push si
    push es

    mov edx, eax
    and dx, 0x000F
    mov si, dx
    shr eax, 4
    mov es, ax
    mov eax, 0xFFFFFFFF
.byte_loop:
    test ecx, ecx
    jz .finish
    movzx edx, byte [es:si]
    xor eax, edx

    mov bl, 8
.bit_loop:
    shr eax, 1
    jnc .next_bit
    xor eax, 0xEDB88320
.next_bit:
    dec bl
    jnz .bit_loop

    ; Keep the physical cursor contiguous across 64KiB offset wrap.
    inc si
    jnz .advance
    mov bx, es
    add bx, 0x1000
    mov es, bx
.advance:
    dec ecx
    jmp .byte_loop
.finish:
    xor eax, 0xFFFFFFFF
    pop es
    pop si
    pop bx
    clc
    ret
%endif ; TOYOS_VALIDATE_RANGE_ONLY
