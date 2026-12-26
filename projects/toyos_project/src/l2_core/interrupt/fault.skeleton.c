#include "fault.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

void fault_dispatch(InterruptFrame *frame)
{
    (void)frame;
    /* TODO(DIRECT): fault_dispatch — Exception; user fault terminates only current process and switches off-stack; kernel fault panic. */
    __builtin_trap();
}

_Noreturn void fault_double_fault(void)
{
    /* TODO(DIRECT): fault_double_fault — Dedicated task gate/stack, no heap/lock/FS. */
    __builtin_trap();
}

