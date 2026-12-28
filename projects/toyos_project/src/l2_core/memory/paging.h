#ifndef TOYOS_SRC_L2_CORE_MEMORY_PAGING_H
#define TOYOS_SRC_L2_CORE_MEMORY_PAGING_H

#include <stdint.h>
#include <stddef.h>
#include "common/values.h"
#include "l2_core/core_types.h"

/* v0.4 interface candidate (not a runtime implementation). Public paging facade; sole API for callers outside paging/PTM; no raw PTE access.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    PAGING_OK = 0,
    PAGING_INVALID_ARG = -1,
    PAGING_POOL_EXHAUSTED = -2,
    PAGING_ALREADY_MAPPED = -3,
    PAGING_NOT_MAPPED = -4,
    PAGING_TABLE_NOT_EMPTY = -5,
    PAGING_BUSY = -6,
    PAGING_PERMISSION = -7,
    PAGING_NOT_READY = -8,
    PAGING_NOT_IMPLEMENTED = -127
} PagingResult;

/* Flags are semantic candidate, not raw PDE/PTE bits. */
#define PAGING_FLAG_WRITE UINT32_C(1)
#define PAGING_FLAG_USER UINT32_C(2)

/* Boot: prepare PTM, selective identity maps and guard; no PG yet; expose kernel directory for DF TSS binding. */
PagingResult paging_init(void);
/* Boot: after minimal IDT and DF TSS bound to prepared kernel directory, load CR3 and enable PG/WP. */
PagingResult paging_activate(void);
/* Process; owned space returned, caller must destroy after inactive. */
PagingResult paging_as_create(AddressSpace **out);
/* Reaper; no active context or live mapping references. */
PagingResult paging_as_destroy(AddressSpace *space);
/* Borrow static kernel address space, never destroy. */
PagingResult paging_kernel_space(AddressSpace **out);
/* Valid aligned page; refuse overwrite; preserve map on error. */
PagingResult paging_map(AddressSpace *space, VirtAddr va, PhysAddr pa, uint32_t flags);
/* Unmap and synchronize; caller still owns physical frame. */
PagingResult paging_unmap(AddressSpace *space, VirtAddr va);
/* Explicit existing map replacement; invalidate and preserve on error. */
PagingResult paging_remap(AddressSpace *space, VirtAddr va, PhysAddr pa, uint32_t flags);
/* Explicit retirement; reject PT with present entries. */
PagingResult paging_release_empty(AddressSpace *space, VirtAddr va);
/* Snapshot only; never grant lifetime or permission by itself. */
PagingResult paging_lookup(const AddressSpace *space, VirtAddr va, PhysAddr *pa, uint32_t *flags);
/* Walk whole user range; check overflow, both PDE/PTE U/S and write permission. */
PagingResult paging_validate_user(const AddressSpace *space, VirtAddr va, ByteCount length, CoreAccess access);
/* Process; validate and protect mapping lifetime through copy; no IRQ wait. */
PagingResult paging_copy_from_user(AddressSpace *space, void *dst, VirtAddr src, ByteCount length);
/* Revalidate and stabilize entire range at actual copy-out; no partial output on ordinary failure. */
PagingResult paging_copy_to_user(AddressSpace *space, VirtAddr dst, const void *src, ByteCount length);
/* Query during spawn; store stable PA in PCB; Scheduler never calls Paging. */
PagingResult paging_directory_pa(const AddressSpace *space, PhysAddr *out);

#endif
