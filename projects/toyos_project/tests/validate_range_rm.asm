; Booted by the real Stage 1. Tests the actual 16-bit validate_range helper
; against synthetic E820 maps, independently of TODO-02-2/3/4.
%include "boot_config.inc"
BITS 16
ORG BOOT_STAGE2_ADDR

%macro TEST_CASE 6
    ; id, start, length, map begin, map end, expected success (1/0)
    mov word [BOOT_INFO_ADDR + 6], (%5 - %4) / BOOT_E820_ENTRY_BYTES
    mov si, %4
    mov di, BOOT_INFO_ADDR + BOOT_INFO_HEADER_BYTES
    mov cx, %5 - %4
    rep movsb
    mov eax, %2
    mov ecx, %3
    mov bx, 0x1234
    mov bp, 0x5678
    call validate_range
%if %6
    jc %%fail
%else
    jnc %%fail
    cmp al, BOOT_ERR_RANGE
    jne %%fail
%endif
    ; Verify the documented preserved registers and raw E820 data.
    cmp bx, 0x1234
    jne %%fail
    cmp bp, 0x5678
    jne %%fail
    cmp si, %5
    jne %%fail
    cmp di, BOOT_INFO_ADDR + BOOT_INFO_HEADER_BYTES + (%5 - %4)
    jne %%fail
    cmp word [BOOT_INFO_ADDR + 6], (%5 - %4) / BOOT_E820_ENTRY_BYTES
    jne %%fail
    mov si, %4
    mov di, BOOT_INFO_ADDR + BOOT_INFO_HEADER_BYTES
    mov cx, %5 - %4
    jcxz %%done
    repe cmpsb
    jne %%fail
    jmp %%done
%%fail:
    mov al, 0x20 + %1
    jmp report
%%done:
%endmacro
%macro ENTRY 4
    dq %1, %2
    dd %3, %4
%endmacro

start:
    xor ax, ax
    mov ds, ax
    mov es, ax
    cld
    TEST_CASE 1, 0x2000, 0x1000, single, single_end, 1
    TEST_CASE 2, 0x1000, 0x6000, unsorted, unsorted_end, 1
    TEST_CASE 3, 0x1000, 0x6000, gap, gap_end, 0
    TEST_CASE 4, 0x2000, 0x1000, reserved, reserved_end, 0
    TEST_CASE 5, 0x2000, 0x1000, touching, touching_end, 1
    TEST_CASE 6, 0x2000, 0x1000, ignored_reserved, ignored_reserved_end, 1
    TEST_CASE 7, 0x2000, 0x1000, ignored_usable, ignored_usable_end, 0
    TEST_CASE 8, 0xFFFF0000, 0x8000, high_end, high_end_end, 1
    TEST_CASE 9, 0x2000, 0x1000, high_base, high_base_end, 0
    TEST_CASE 10, 0x2000, 0x1000, overflow, overflow_end, 0
    TEST_CASE 11, 0xFFFFFFF0, 0x20, single, single_end, 0
    TEST_CASE 12, 0x2000, 0, single, single_end, 0
    TEST_CASE 13, 0x2000, 0x1000, empty, empty, 0
    TEST_CASE 14, 0x2000, 0x1000, acpi, acpi_end, 0
    TEST_CASE 15, 0x2000, 0x5000, overlapping, overlapping_end, 1
    TEST_CASE 16, 0x2000, 0x1000, high_reserved, high_reserved_end, 1
    TEST_CASE 17, 0xFFFF0000, 0x8000, crossing_reserved, crossing_reserved_end, 0
    TEST_CASE 18, 0x2000, 0x1000, zero_usable, zero_usable_end, 0
    mov al, 0x10
report:
    mov dx, 0xF4
    out dx, al
    cli
.halt:
    hlt
    jmp .halt

; This standalone image tests validate_range only, not the EDD loader.
%define TOYOS_VALIDATE_RANGE_ONLY 1
%include "todo_helpers.inc"

single:
    ENTRY 0x1000, 0x4000, 1, 1
single_end:
unsorted:
    ENTRY 0x4000, 0x3000, 1, 1
    ENTRY 0x1000, 0x2000, 1, 1
    ENTRY 0x3000, 0x1000, 1, 1
unsorted_end:
gap:
    ENTRY 0x1000, 0x2000, 1, 1
    ENTRY 0x4000, 0x3000, 1, 1
gap_end:
reserved:
    ENTRY 0x1000, 0x4000, 1, 1
    ENTRY 0x2800, 0x100, 2, 1
reserved_end:
touching:
    ENTRY 0x1000, 0x1000, 2, 1
    ENTRY 0x2000, 0x1000, 1, 1
    ENTRY 0x3000, 0x1000, 2, 1
touching_end:
ignored_reserved:
    ENTRY 0x1000, 0x4000, 1, 1
    ENTRY 0x2800, 0x100, 2, 2
    ENTRY 0x2800, 0, 2, 1
ignored_reserved_end:
ignored_usable:
    ENTRY 0x1000, 0x4000, 1, 0
    ENTRY 0x2000, 0, 1, 1
ignored_usable_end:
high_end:
    ENTRY 0xFFF00000, 0x200000, 1, 1
high_end_end:
high_base:
    ENTRY 0x100002000, 0x1000, 1, 1
high_base_end:
overflow:
    ENTRY 0x1000, 0x4000, 1, 1
    ENTRY 0xFFFFFFFFFFFFFFFF, 1, 1, 0
overflow_end:
empty:
acpi:
    ENTRY 0x1000, 0x4000, 1, 1
    ENTRY 0x2800, 0x100, 3, 1
acpi_end:
overlapping:
    ENTRY 0x1000, 0x2000, 1, 1
    ENTRY 0x1800, 0x3800, 1, 1
    ENTRY 0x4000, 0x3000, 1, 1
overlapping_end:
high_reserved:
    ENTRY 0x1000, 0x4000, 1, 1
    ENTRY 0x100002000, 0x1000, 2, 1
high_reserved_end:
crossing_reserved:
    ENTRY 0xFFF00000, 0x200000, 1, 1
    ENTRY 0xFFFF4000, 0x20000, 2, 1
crossing_reserved_end:
zero_usable:
    ENTRY 0x2000, 0, 1, 1
zero_usable_end:
times BOOT_STAGE2_LOAD_SECTORS * BOOT_SECTOR_BYTES - ($ - $$) db 0
