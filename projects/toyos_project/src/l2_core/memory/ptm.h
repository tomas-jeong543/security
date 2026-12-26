#ifndef TOYOS_SRC_L2_CORE_MEMORY_PTM_H
#define TOYOS_SRC_L2_CORE_MEMORY_PTM_H

#include <stdint.h>
#include <stddef.h>
#include "l2_core/core_types.h"

/* v0.4 interface candidate (not a runtime implementation). Page Table Manager internal-to-Paging service; owns PD/PT/metadata/locks, opaque handles.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    PTM_OK = 0,
    PTM_INVALID_ARG = -1,
    PTM_POOL_EXHAUSTED = -2,
    PTM_ALREADY_MAPPED = -3,
    PTM_NOT_MAPPED = -4,
    PTM_TABLE_NOT_EMPTY = -5,
    PTM_BUSY = -6,
    PTM_PERMISSION = -7,
    PTM_NOT_READY = -8,
    PTM_NOT_IMPLEMENTED = -127
} PtmResult;

/* Boot before scheduler; initialize 9 PD and 32 PT slots/metadata in NOLOAD memory. */
PtmResult ptm_init(void);
/* Process; reserve PD and attach current common kernel PDEs atomically. */
PtmResult ptm_space_create(AddressSpace **out);
/* Inactive non-kernel space only; retire mappings and synchronize before reuse. */
PtmResult ptm_space_destroy(AddressSpace *space);
/* G/R/T protocols; duplicate map rejected, no partial publication. */
PtmResult ptm_map(AddressSpace *space, VirtAddr va, PhysAddr pa, uint32_t flags);
/* Remove present mapping; invalidate before release; no implicit empty-table release. */
PtmResult ptm_unmap(AddressSpace *space, VirtAddr va);
/* Existing mapping only; validate permissions then replace/flush. */
PtmResult ptm_remap(AddressSpace *space, VirtAddr va, PhysAddr pa, uint32_t flags);
/* Explicit empty PT retirement; nonempty table unchanged. */
PtmResult ptm_release_empty(AddressSpace *space, VirtAddr va);
/* Protected snapshot, not a retained mapping reference. */
PtmResult ptm_lookup(const AddressSpace *space, VirtAddr va, PhysAddr *pa, uint32_t *flags);
/* Valid stable directory address until owning address space retired. */
PtmResult ptm_root(const AddressSpace *space, PhysAddr *out);
/* Borrow static kernel address space for system lifetime. */
PtmResult ptm_kernel_space(AddressSpace **out);

#endif
