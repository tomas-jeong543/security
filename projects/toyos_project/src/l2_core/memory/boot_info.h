#ifndef TOYOS_SRC_L2_CORE_MEMORY_BOOT_INFO_H
#define TOYOS_SRC_L2_CORE_MEMORY_BOOT_INFO_H

#include <stdint.h>
#include <stddef.h>

/* Approved Bootloader DD wire layout; 32-bit compiler alignment is checked explicitly.
 * Magic values are implementation defaults in the DD. The build must eventually
 * generate matching NASM/linker constants from one authoritative input. */
#ifdef TOYOS_BOOT_TARGET
#include <boot_config.h>
#else
#define BOOT_INFO_MAGIC UINT32_C(0x46494254)
#define BOOT_KERNEL_MAGIC UINT32_C(0x4e524b54)
#define BOOT_INFO_VERSION 1u
#define BOOT_INFO_MAX_ENTRIES 128u
#endif
typedef struct __attribute__((packed, aligned(4))) {
    uint64_t base, length;
    uint32_t type, attributes;
} BootE820Entry;
typedef struct __attribute__((packed, aligned(4))) BootInfo {
    uint32_t magic;
    uint16_t version, entry_count;
    uint8_t boot_drive, reserved[3];
    BootE820Entry entries[BOOT_INFO_MAX_ENTRIES];
} BootInfo;
typedef struct __attribute__((packed)) {
    uint32_t magic, raw_size, crc32;
    uint8_t padding[500];
} BootKernelHeader;
typedef struct __attribute__((packed, aligned(4))) {
    uint8_t size, reserved;
    uint16_t sector_count, offset, segment;
    uint64_t starting_lba;
} BootDiskAddressPacket;
_Static_assert(sizeof(BootE820Entry)==24 && offsetof(BootE820Entry, attributes)==20, "E820 ABI");
_Static_assert(sizeof(BootInfo)==3084 && offsetof(BootInfo, entries)==12 && offsetof(BootInfo, boot_drive)==8, "BootInfo ABI");
_Static_assert(sizeof(BootKernelHeader)==512 && offsetof(BootKernelHeader, crc32)==8, "kernel header ABI");
_Static_assert(sizeof(BootDiskAddressPacket)==16 && offsetof(BootDiskAddressPacket, starting_lba)==8, "DAP ABI");
#ifdef TOYOS_BOOT_TARGET
_Static_assert(sizeof(BootInfo)==BOOT_INFO_WIRE_BYTES && offsetof(BootInfo, entries)==BOOT_INFO_HEADER_BYTES, "generated BootInfo ABI");
_Static_assert(sizeof(BootE820Entry)==BOOT_E820_ENTRY_BYTES && sizeof(BootDiskAddressPacket)==BOOT_DAP_BYTES, "generated BIOS ABI");
_Static_assert(sizeof(BootKernelHeader)==BOOT_SECTOR_BYTES, "generated header ABI");
#endif

#endif
