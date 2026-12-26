#include "syscall.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

int32_t syscall_dispatch(uint32_t number, uint32_t args_va)
{
    (void)number;
    (void)args_va;
    /* TODO(DIRECT): syscall_dispatch — Called only by Ring0 syscall assembly entry; snapshot and validate packet/nested input, dispatch L3, revalidate copy-out, map module errors. */
    return UAPI_E_NOSYS;
}

