#include "memory_access.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

MemAccessResult memory_check_user(VirtAddr va, ByteCount length, uint8_t writable)
{
    (void)va;
    (void)length;
    (void)writable;
    /* TODO(MEM_ACCESS): memory_check_user — Current live user process; validate complete span/overflow, no lifetime guarantee after return. */
    return MEM_ACCESS_NOT_IMPLEMENTED;
}

MemAccessResult memory_copy_in(void *kernel_dst, VirtAddr user_src, ByteCount length)
{
    (void)kernel_dst;
    (void)user_src;
    (void)length;
    /* TODO(MEM_ACCESS): memory_copy_in — Process; revalidate while mapping lifetime protected, snapshot input before possible blocking. */
    return MEM_ACCESS_NOT_IMPLEMENTED;
}

MemAccessResult memory_copy_out(VirtAddr user_dst, const void *kernel_src, ByteCount length)
{
    (void)user_dst;
    (void)kernel_src;
    (void)length;
    /* TODO(MEM_ACCESS): memory_copy_out — Process; revalidate during actual copy, no kernel-address exposure. */
    return MEM_ACCESS_NOT_IMPLEMENTED;
}

MemAccessResult memory_copy_string(char *kernel_dst, ByteCount capacity, VirtAddr user_src, ByteCount *length)
{
    (void)kernel_dst;
    (void)capacity;
    (void)user_src;
    (void)length;
    /* TODO(MEM_ACCESS): memory_copy_string — Bounded NUL search, copy snapshot; reject unterminated/bad range; length excludes NUL. */
    return MEM_ACCESS_NOT_IMPLEMENTED;
}

