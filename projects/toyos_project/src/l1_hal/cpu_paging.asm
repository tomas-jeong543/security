BITS 32
section .text

global cpu_read_cr0
global cpu_read_cr2
global cpu_read_cr3_raw
global cpu_set_cr3_raw
global cpu_reload_cr3
global cpu_enable_paging_wp
global cpu_invlpg_raw

cpu_read_cr0:
    mov eax, cr0
    ret

cpu_read_cr2:
    mov eax, cr2
    ret

cpu_read_cr3_raw:
    mov eax, cr3
    ret

cpu_set_cr3_raw:
    ; Caller supplies a valid aligned directory physical address with IF=0.
    mov eax, [esp + 4]
    mov cr3, eax
    ret

cpu_reload_cr3:
    ; Rewriting CR3 invalidates non-global translations (ToyOS PGE is off).
    mov eax, cr3
    mov cr3, eax
    ret

cpu_enable_paging_wp:
    ; Keep other CR0 bits, including PE. Page tables and IDT must be ready.
    mov eax, cr0
    or eax, 0x80010000
    mov cr0, eax
    ret

cpu_invlpg_raw:
    ; The operand denotes a linear address, not a page-table pointer.
    mov eax, [esp + 4]
    invlpg [eax]
    ret

section .note.GNU-stack noalloc noexec nowrite progbits
