#include "l3_services/kernel_main_target.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    BootInfo raw = {0};
    const BootInfo *out = &raw;
    assert(bootinfo_import(NULL, &out) == BOOT_IMPORT_INVALID_ARG && out == &raw);
    assert(bootinfo_import(&raw, NULL) == BOOT_IMPORT_INVALID_ARG);
    assert(bootinfo_import(&raw, &out) == BOOT_IMPORT_BAD_MAGIC && out == &raw);
    raw.magic = BOOT_INFO_MAGIC;
    assert(bootinfo_import(&raw, &out) == BOOT_IMPORT_BAD_VERSION && out == &raw);
    raw.version = BOOT_INFO_VERSION;
    assert(bootinfo_import(&raw, &out) == BOOT_IMPORT_BAD_MAP && out == &raw);
    raw.entry_count = BOOT_INFO_MAX_ENTRIES + 1;
    assert(bootinfo_import(&raw, &out) == BOOT_IMPORT_BAD_MAP && out == &raw);
    raw.entry_count = 1;
    raw.entries[0] = (BootE820Entry){UINT64_MAX, 1, 1, 1};
    assert(bootinfo_import(&raw, &out) == BOOT_IMPORT_BAD_MAP && out == &raw);
    raw.entries[0] = (BootE820Entry){0x100000, 0x200000, 1, 1};
    raw.boot_drive = 0x80;
    raw.entries[1] = (BootE820Entry){9,9,9,9}; /* inactive data discarded */
    assert(bootinfo_import(&raw, &out) == BOOT_IMPORT_OK && out != &raw);
    assert(out->magic == BOOT_INFO_MAGIC && out->entry_count == 1 && out->boot_drive == 0x80);
    assert(out->entries[0].length == 0x200000 && out->entries[1].type == 0);
    raw.entries[0].length = 0;
    assert(out->entries[0].length == 0x200000);
    const BootInfo *old = out;
    raw.magic = 0;
    assert(bootinfo_import(&raw, &out) == BOOT_IMPORT_BAD_MAGIC && out == old);
    assert(old->entries[0].length == 0x200000);
    puts("BootInfo import PASS (validation, copy, no raw alias, failure preserves output)");
    return 0;
}
