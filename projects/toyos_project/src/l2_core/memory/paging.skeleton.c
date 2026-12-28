#include "paging.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

PagingResult paging_init(void)
{
    /* TODO(PAGING): paging_init — Boot: prepare PTM, selective identity maps and guard; no PG yet; expose kernel directory for DF TSS binding. */
    return PAGING_NOT_IMPLEMENTED;
}

PagingResult paging_activate(void)
{
    /* TODO(PAGING): paging_activate — Boot: after minimal IDT and DF TSS bound to prepared kernel directory, load CR3 and enable PG/WP. */
    return PAGING_NOT_IMPLEMENTED;
}

PagingResult paging_as_create(AddressSpace **out)
{
    (void)out;
    /* TODO(PAGING): paging_as_create — Process; owned space returned, caller must destroy after inactive. */
    return PAGING_NOT_IMPLEMENTED;
}

PagingResult paging_as_destroy(AddressSpace *space)
{
    (void)space;
    /* TODO(PAGING): paging_as_destroy — Reaper; no active context or live mapping references. */
    return PAGING_NOT_IMPLEMENTED;
}

PagingResult paging_kernel_space(AddressSpace **out)
{
    (void)out;
    /* TODO(PAGING): paging_kernel_space — Borrow static kernel address space, never destroy. */
    return PAGING_NOT_IMPLEMENTED;
}

PagingResult paging_map(AddressSpace *space, VirtAddr va, PhysAddr pa, uint32_t flags)
{
    (void)space;
    (void)va;
    (void)pa;
    (void)flags;
    /* TODO(PAGING): paging_map — Valid aligned page; refuse overwrite; preserve map on error. */
    return PAGING_NOT_IMPLEMENTED;
}

PagingResult paging_unmap(AddressSpace *space, VirtAddr va)
{
    (void)space;
    (void)va;
    /* TODO(PAGING): paging_unmap — Unmap and synchronize; caller still owns physical frame. */
    return PAGING_NOT_IMPLEMENTED;
}

PagingResult paging_remap(AddressSpace *space, VirtAddr va, PhysAddr pa, uint32_t flags)
{
    (void)space;
    (void)va;
    (void)pa;
    (void)flags;
    /* TODO(PAGING): paging_remap — Explicit existing map replacement; invalidate and preserve on error. */
    return PAGING_NOT_IMPLEMENTED;
}

PagingResult paging_release_empty(AddressSpace *space, VirtAddr va)
{
    (void)space;
    (void)va;
    /* TODO(PAGING): paging_release_empty — Explicit retirement; reject PT with present entries. */
    return PAGING_NOT_IMPLEMENTED;
}

PagingResult paging_lookup(const AddressSpace *space, VirtAddr va, PhysAddr *pa, uint32_t *flags)
{
    (void)space;
    (void)va;
    (void)pa;
    (void)flags;
    /* TODO(PAGING): paging_lookup — Snapshot only; never grant lifetime or permission by itself. */
    return PAGING_NOT_IMPLEMENTED;
}

PagingResult paging_validate_user(const AddressSpace *space, VirtAddr va, ByteCount length, CoreAccess access)
{
    (void)space;
    (void)va;
    (void)length;
    (void)access;
    /* TODO(PAGING): paging_validate_user — Walk whole user range; check overflow, both PDE/PTE U/S and write permission. */
    return PAGING_NOT_IMPLEMENTED;
}

PagingResult paging_copy_from_user(AddressSpace *space, void *dst, VirtAddr src, ByteCount length)
{
    (void)space;
    (void)dst;
    (void)src;
    (void)length;
    /* TODO(PAGING): paging_copy_from_user — Process; validate and protect mapping lifetime through copy; no IRQ wait. */
    return PAGING_NOT_IMPLEMENTED;
}

PagingResult paging_copy_to_user(AddressSpace *space, VirtAddr dst, const void *src, ByteCount length)
{
    (void)space;
    (void)dst;
    (void)src;
    (void)length;
    /* TODO(PAGING): paging_copy_to_user — Revalidate and stabilize entire range at actual copy-out; no partial output on ordinary failure. */
    return PAGING_NOT_IMPLEMENTED;
}

PagingResult paging_directory_pa(const AddressSpace *space, PhysAddr *out)
{
    (void)space;
    (void)out;
    /* TODO(PAGING): paging_directory_pa — Query during spawn; store stable PA in PCB; Scheduler never calls Paging. */
    return PAGING_NOT_IMPLEMENTED;
}

