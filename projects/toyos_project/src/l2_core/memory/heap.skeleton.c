#include "heap.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

HeapResult heap_init(void)
{
    /* TODO(HEAP): heap_init — Boot; initialize kernel arena and global lock before first allocation. */
    return HEAP_NOT_IMPLEMENTED;
}

HeapResult kmalloc(ByteCount bytes, void **out)
{
    (void)bytes;
    (void)out;
    /* TODO(HEAP): kmalloc — Process or boot when ready; returned owned block, 16B aligned; no output on failure. */
    return HEAP_NOT_IMPLEMENTED;
}

HeapResult kfree(void *memory)
{
    (void)memory;
    /* TODO(HEAP): kfree — Process/boot; validate bounds/header/double free; ownership ends on success. */
    return HEAP_NOT_IMPLEMENTED;
}

