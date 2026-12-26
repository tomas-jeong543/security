; Target-only study skeleton; NOT linked or used to generate the boot image.
; See docs/DD_BOOTLOADER_v0.4.md. Real-mode internal helper ABI:
; CF=0 success, CF=1 failure, AL=BootError on failure (except explicit outputs).
; Implement stages in order; generate constants from the single build source
; before replacing boot12.asm. No image signature/data is emitted here.
BITS 16
stage1_start:
    ; TODO: normalize CS/IP, stack, DL, EDD check, stage2 read <= 5 attempts.
    jmp boot_unimplemented
stage2_start:
    ; TODO: BootInfo map, header, EDD load, CRC, A20, GDT/PM and handoff.
    jmp boot_unimplemented
edd_check:
edd_read_block:
collect_e820:
validate_range:
validate_header:
load_kernel:
crc32_kernel:
verify_kernel:
enable_a20_checked:
enter_protected_mode:
boot_fail:
boot_unimplemented:
    cli
.halt:
    hlt
    jmp .halt
