#include "ptm.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

PtmResult ptm_init(void)
{
    /* TODO(PTM): ptm_init — Boot before scheduler; initialize 9 PD and 32 PT slots/metadata in NOLOAD memory. */
    return PTM_NOT_IMPLEMENTED;
}

PtmResult ptm_space_create(AddressSpace **out)
{
    (void)out;
    /* TODO(PTM): ptm_space_create — Process; reserve PD and attach current common kernel PDEs atomically. */
    return PTM_NOT_IMPLEMENTED;
}

PtmResult ptm_space_destroy(AddressSpace *space)
{
    (void)space;
    /* TODO(PTM): ptm_space_destroy — Inactive non-kernel space only; retire mappings and synchronize before reuse. */
    return PTM_NOT_IMPLEMENTED;
}

PtmResult ptm_map(AddressSpace *space, VirtAddr va, PhysAddr pa, uint32_t flags)
{
    (void)space;
    (void)va;
    (void)pa;
    (void)flags;
    /* TODO(PTM): ptm_map — G/R/T protocols; duplicate map rejected, no partial publication. */
    return PTM_NOT_IMPLEMENTED;
}

PtmResult ptm_unmap(AddressSpace *space, VirtAddr va)
{
    (void)space;
    (void)va;
    /* TODO(PTM): ptm_unmap — Remove present mapping; invalidate before release; no implicit empty-table release. */
    return PTM_NOT_IMPLEMENTED;
}

PtmResult ptm_remap(AddressSpace *space, VirtAddr va, PhysAddr pa, uint32_t flags)
{
    (void)space;
    (void)va;
    (void)pa;
    (void)flags;
    /* TODO(PTM): ptm_remap — Existing mapping only; validate permissions then replace/flush. */
    return PTM_NOT_IMPLEMENTED;
}

PtmResult ptm_release_empty(AddressSpace *space, VirtAddr va)
{
    (void)space;
    (void)va;
    /* TODO(PTM): ptm_release_empty — Explicit empty PT retirement; nonempty table unchanged. */
    return PTM_NOT_IMPLEMENTED;
}

PtmResult ptm_lookup(const AddressSpace *space, VirtAddr va, PhysAddr *pa, uint32_t *flags)
{
    (void)space;
    (void)va;
    (void)pa;
    (void)flags;
    /* TODO(PTM): ptm_lookup — Protected snapshot, not a retained mapping reference. */
    return PTM_NOT_IMPLEMENTED;
}

PtmResult ptm_root(const AddressSpace *space, PhysAddr *out)
{
    (void)space;
    (void)out;
    /* TODO(PTM): ptm_root — Valid stable directory address until owning address space retired. */
    return PTM_NOT_IMPLEMENTED;
}

PtmResult ptm_kernel_space(AddressSpace **out)
{
    (void)out;
    /* TODO(PTM): ptm_kernel_space — Borrow static kernel address space for system lifetime. */
    return PTM_NOT_IMPLEMENTED;
}

