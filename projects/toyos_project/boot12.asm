[BITS 16]
[ORG 0x7C00]

; =========================================================
; 1st sector : Bootloader
; =========================================================

start:
    cli
    xor ax, ax
    mov ss, ax
    mov sp, 0x7C00
    mov ds, ax
    cld
    sti

    mov [boot_drive], dl

    ; 부팅 확인용 출력
    mov ax, 0xB800
    mov es, ax
    mov bx, (5 * 80) * 2

    mov si, message
    call print_string_real

    ; -----------------------------------------------------
    ; 추가 63 sector 
    ; -----------------------------------------------------

    mov si, stage2_packet
    mov ah, 0x42
    mov dl, [boot_drive]
    int 0x13
    jc disk_error

    ; kernel.bin -> 0x10000 로드
    ;SI에 disk_address_packet의 주소를 넣는 명령어
    mov si, disk_address_packet
    ;LBA기반의 읽기
    mov ah, 0x42
    ;어떤 디스크에서 읽어올지를 결정
    mov dl, [boot_drive]
    
    int 0x13
    jc disk_error

    jmp 0x7E00

disk_error:
    cli
.halt:
    hlt
    jmp .halt


; =========================================================
; Real Mode 전용 문자열 출력
; Protected Mode 전환 후에는 사용하지 않는다.
; =========================================================

print_string_real:

.loop:
    mov al, [si]

    cmp al, 0
    je .done

    mov byte [es:bx], al
    mov byte [es:bx + 1], 0x07

    inc si
    add bx, 2

    jmp .loop

.done:
    ret


message:
    db 'Hello, OS!', 0

boot_drive:
    db 0

; kernel.bin을 읽기 위한 Disk Address Packet
align 4, db 0
stage2_packet:
    db 0x10, 0
    dw 63
    dw 0x7E00, 0
    dq 1

disk_address_packet:
    db 0x10          ; DAP 크기 = 16 bytes
    db 0x00          ; reserved
    dw 80            ; 40 KiB kernel

    dw 0x0000        ; destination offset
    dw 0x1000        ; destination segment
                     ; 0x1000:0x0000 = 물리주소 0x10000

    dq 64            ; kernel.bin이 있는 LBA 64

times 510 - ($ - $$) db 0
dw 0xAA55


; =========================================================
; Protected Mode 진입
; =========================================================

start2:
    jmp enter_protected_mode


enter_protected_mode:

    cli

    ; Enable A20 before accessing memory above 1 MiB.
    in al, 0x92
    or al, 0x02
    and al, 0xFE
    out 0x92, al

    ;gdt, idt 관련 정보를 초기화를 함
    lgdt [gdt_descriptor]
   

    mov eax, cr0
    or eax, 1
    mov cr0, eax

    jmp CODE_SEG:protected_mode_start

; =========================================================
; GDT
; =========================================================

gdt_start:

gdt_null:
    dq 0

gdt_code:
    dq 0x00CF9A000000FFFF

gdt_data:
    dq 0x00CF92000000FFFF

gdt_end:


CODE_SEG equ gdt_code - gdt_start
DATA_SEG equ gdt_data - gdt_start
;kernel_entry.asm이랑 kernel.c를 컴파일해서 생길 kernel.bin을 올릴 주소
KERNEL_LOAD_ADDR equ 0x10000

gdt_descriptor:
    
    dw gdt_end - gdt_start - 1
    ;시작 주소
    dd gdt_start


; =========================================================
; 여기부터 Protected Mode
; =========================================================
 
[BITS 32]

; The kernel owns IDT, PIC, keyboard, console and shell initialization.
protected_mode_start:
    STACK_TOP equ 0x90000
    mov ax, DATA_SEG
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov esp, STACK_TOP
    jmp KERNEL_LOAD_ADDR

times 32768 - ($ - $$) db 0
