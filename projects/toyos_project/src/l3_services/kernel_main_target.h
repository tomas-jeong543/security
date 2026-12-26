#ifndef TOYOS_SRC_L3_SERVICES_KERNEL_MAIN_TARGET_H
#define TOYOS_SRC_L3_SERVICES_KERNEL_MAIN_TARGET_H

#include <stdint.h>
#include <stddef.h>
#include "l2_core/memory/boot_info.h"

/* v0.4 interface candidate (not a runtime implementation). v0.4 Bootloader to Kernel Main boundary replacement; baseline kernel_main(void) remains active until coordinated migration.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    BOOT_IMPORT_OK = 0,
    BOOT_IMPORT_INVALID_ARG = -1,
    BOOT_IMPORT_BAD_MAGIC = -2,
    BOOT_IMPORT_BAD_VERSION = -3,
    BOOT_IMPORT_BAD_MAP = -4,
    BOOT_IMPORT_NOT_IMPLEMENTED = -127
} BootImportResult;

/* Boot, IF=0; validate magic/version/count and copy into kernel static storage; returned immutable borrowed copy, no raw alias retained. */
BootImportResult bootinfo_import(const BootInfo *raw, const BootInfo **owned_copy);
/* Target cdecl entry; import BootInfo, explicit init gates, no return; NOT the baseline signature. */
_Noreturn void kernel_main(const BootInfo *boot);

#endif
