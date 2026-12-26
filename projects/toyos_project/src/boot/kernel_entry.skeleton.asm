; Target-only study skeleton, NOT linked with the existing kernel_entry.asm.
; In MOD32, IF=0, SS:ESP already installed by Stage 2.
BITS 32
global kernel_entry
kernel_entry:
    ; TODO: initialize DS/ES/FS/GS, EBP and DF; zero BSS only;
    ; cdecl kernel_main(const BootInfo *), physical pointer from approved contract;
    ; never return to the bootloader.
    cli
.halt:
    hlt
    jmp .halt
