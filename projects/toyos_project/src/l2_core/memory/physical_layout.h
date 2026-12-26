#ifndef TOYOS_SRC_L2_CORE_MEMORY_PHYSICAL_LAYOUT_H
#define TOYOS_SRC_L2_CORE_MEMORY_PHYSICAL_LAYOUT_H

#include <stdint.h>
#include <stddef.h>
#include "l2_core/core_types.h"
#include "boot_info.h"

/* v0.4 interface candidate (not a runtime implementation). Validate E820 and own fixed kernel/user RAM reservations; no dynamic frame allocator.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    LAYOUT_OK = 0,
    LAYOUT_INVALID_ARG = -1,
    LAYOUT_NOT_READY = -2,
    LAYOUT_EXHAUSTED = -3,
    LAYOUT_BUSY = -4,
    LAYOUT_RANGE_ERROR = -5,
    LAYOUT_NOT_IMPLEMENTED = -127
} LayoutResult;

/* Boot only; borrow validated kernel copy, verify full AD reservations and linker symbols. */
LayoutResult physical_layout_init(const BootInfo *boot);
/* Process; one fixed 1MiB arena per live PID; no publication on failure. */
LayoutResult physical_user_arena_acquire(ProcessId pid, PhysAddr *base);
/* Reaper off-stack; no mappings/references left; zero before reuse. */
LayoutResult physical_user_arena_release(ProcessId pid, PhysAddr base);
/* Process; reserve 16KiB stack and 4KiB guard; guard unmapped by paging. */
LayoutResult physical_kernel_stack_acquire(ProcessId pid, VirtAddr *top);
/* Reaper only after inactive stack and mapping synchronization. */
LayoutResult physical_kernel_stack_release(ProcessId pid, VirtAddr top);
/* Boot after kernel copy and GDT replacement; explicit reservation release only. */
LayoutResult physical_boot_release(void);

#endif
