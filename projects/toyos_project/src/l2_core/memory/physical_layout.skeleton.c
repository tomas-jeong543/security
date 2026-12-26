#include "physical_layout.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

LayoutResult physical_layout_init(const BootInfo *boot)
{
    (void)boot;
    /* TODO(LAYOUT): physical_layout_init — Boot only; borrow validated kernel copy, verify full AD reservations and linker symbols. */
    return LAYOUT_NOT_IMPLEMENTED;
}

LayoutResult physical_user_arena_acquire(ProcessId pid, PhysAddr *base)
{
    (void)pid;
    (void)base;
    /* TODO(LAYOUT): physical_user_arena_acquire — Process; one fixed 1MiB arena per live PID; no publication on failure. */
    return LAYOUT_NOT_IMPLEMENTED;
}

LayoutResult physical_user_arena_release(ProcessId pid, PhysAddr base)
{
    (void)pid;
    (void)base;
    /* TODO(LAYOUT): physical_user_arena_release — Reaper off-stack; no mappings/references left; zero before reuse. */
    return LAYOUT_NOT_IMPLEMENTED;
}

LayoutResult physical_kernel_stack_acquire(ProcessId pid, VirtAddr *top)
{
    (void)pid;
    (void)top;
    /* TODO(LAYOUT): physical_kernel_stack_acquire — Process; reserve 16KiB stack and 4KiB guard; guard unmapped by paging. */
    return LAYOUT_NOT_IMPLEMENTED;
}

LayoutResult physical_kernel_stack_release(ProcessId pid, VirtAddr top)
{
    (void)pid;
    (void)top;
    /* TODO(LAYOUT): physical_kernel_stack_release — Reaper only after inactive stack and mapping synchronization. */
    return LAYOUT_NOT_IMPLEMENTED;
}

LayoutResult physical_boot_release(void)
{
    /* TODO(LAYOUT): physical_boot_release — Boot after kernel copy and GDT replacement; explicit reservation release only. */
    return LAYOUT_NOT_IMPLEMENTED;
}

