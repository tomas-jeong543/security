#ifndef TOYOS_SRC_L3_SERVICES_MEMORY_ACCESS_H
#define TOYOS_SRC_L3_SERVICES_MEMORY_ACCESS_H

#include <stdint.h>
#include <stddef.h>
#include "common/values.h"
#include "service_types.h"

/* v0.4 interface candidate (not a runtime implementation). Sole user-buffer validation and copy-in/out service; L4 cannot access paging or PCB directly.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    MEM_ACCESS_OK = 0,
    MEM_ACCESS_INVALID_ARG = -1,
    MEM_ACCESS_BAD_POINTER = -2,
    MEM_ACCESS_PERMISSION = -3,
    MEM_ACCESS_NOT_READY = -4,
    MEM_ACCESS_TOO_LONG = -5,
    MEM_ACCESS_NOT_IMPLEMENTED = -127
} MemAccessResult;

/* Current live user process; validate complete span/overflow, no lifetime guarantee after return. */
MemAccessResult memory_check_user(VirtAddr va, ByteCount length, uint8_t writable);
/* Process; revalidate while mapping lifetime protected, snapshot input before possible blocking. */
MemAccessResult memory_copy_in(void *kernel_dst, VirtAddr user_src, ByteCount length);
/* Process; revalidate during actual copy, no kernel-address exposure. */
MemAccessResult memory_copy_out(VirtAddr user_dst, const void *kernel_src, ByteCount length);
/* Bounded NUL search, copy snapshot; reject unterminated/bad range; length excludes NUL. */
MemAccessResult memory_copy_string(char *kernel_dst, ByteCount capacity, VirtAddr user_src, ByteCount *length);

#endif
