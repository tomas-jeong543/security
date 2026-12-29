#include "l3_services/kernel_main_target.h"

/* Only a boot-boundary smoke kernel; regular Kernel Main DD follows.
 * No allocator, no interrupts, no claim of shell or paging readiness. */
static _Noreturn void stop_with_message(const char *message, uint8_t attr)
{
    volatile uint16_t *vga = (volatile uint16_t *)0xB8000;
    for (unsigned i = 0; message[i] && i < 80; ++i)
        vga[160+i] = (uint16_t)((uint16_t)attr << 8) | (uint8_t)message[i];
    for (;;)
        __asm__ volatile("cli; hlt" ::: "memory");
}
_Noreturn void kernel_main(const BootInfo *boot)
{
    const BootInfo *owned;
    if ((uintptr_t)boot != BOOT_INFO_ADDR ||
        bootinfo_import(boot, &owned) != BOOT_IMPORT_OK)
        stop_with_message("E0A: BootInfo invalid", 0x4F);
    /* Original reservation remains owned until future memory manager release. */
    (void)owned;
    stop_with_message("BootInfo import OK - smoke kernel", 0x0A);
}
