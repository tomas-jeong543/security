#include "l3_services/kernel_main_target.h"

static BootInfo kernel_bootinfo;

BootImportResult bootinfo_import(const BootInfo *raw, const BootInfo **owned_copy)
{
    if (!raw || !owned_copy)
        return BOOT_IMPORT_INVALID_ARG;
    if (raw->magic != BOOT_INFO_MAGIC)
        return BOOT_IMPORT_BAD_MAGIC;
    if (raw->version != BOOT_INFO_VERSION)
        return BOOT_IMPORT_BAD_VERSION;
    if (!raw->entry_count || raw->entry_count > BOOT_INFO_MAX_ENTRIES)
        return BOOT_IMPORT_BAD_MAP;
    /* Recheck all descriptor arithmetic before publication. */
    for (uint16_t i = 0; i < raw->entry_count; ++i) {
        const BootE820Entry *e = &raw->entries[i];
        if (e->length > UINT64_MAX - e->base)
            return BOOT_IMPORT_BAD_MAP;
    }
    /* Only valid entries copied; unused entries and reserved bytes zero. */
    kernel_bootinfo.magic = 0;
    kernel_bootinfo.version = raw->version;
    kernel_bootinfo.entry_count = raw->entry_count;
    kernel_bootinfo.boot_drive = raw->boot_drive;
    for (unsigned i = 0; i < 3; ++i)
        kernel_bootinfo.reserved[i] = 0;
    for (unsigned i = 0; i < BOOT_INFO_MAX_ENTRIES; ++i) {
        if (i < raw->entry_count) {
            kernel_bootinfo.entries[i].base = raw->entries[i].base;
            kernel_bootinfo.entries[i].length = raw->entries[i].length;
            kernel_bootinfo.entries[i].type = raw->entries[i].type;
            kernel_bootinfo.entries[i].attributes = raw->entries[i].attributes;
        } else {
            kernel_bootinfo.entries[i] = (BootE820Entry){0};
        }
    }
    kernel_bootinfo.magic = BOOT_INFO_MAGIC;
    *owned_copy = &kernel_bootinfo;
    return BOOT_IMPORT_OK;
}
