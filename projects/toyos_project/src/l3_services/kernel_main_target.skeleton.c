#include "kernel_main_target.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

BootImportResult bootinfo_import(const BootInfo *raw, const BootInfo **owned_copy)
{
    (void)raw;
    (void)owned_copy;
    /* TODO(BOOT_IMPORT): bootinfo_import — Boot, IF=0; validate magic/version/count and copy into kernel static storage; returned immutable borrowed copy, no raw alias retained. */
    return BOOT_IMPORT_NOT_IMPLEMENTED;
}

_Noreturn void kernel_main(const BootInfo *boot)
{
    (void)boot;
    /* TODO(BOOT_IMPORT): kernel_main — Target cdecl entry; import BootInfo, explicit init gates, no return; NOT the baseline signature. */
    __builtin_trap();
}

