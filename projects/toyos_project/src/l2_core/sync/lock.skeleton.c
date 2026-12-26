#include "lock.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

LockResult lock_init(void)
{
    /* TODO(LOCK): lock_init — Boot; initialize lock storage; no scheduler required. */
    return LOCK_NOT_IMPLEMENTED;
}

LockResult lock_create(KernelLock **out)
{
    (void)out;
    /* TODO(LOCK): lock_create — Boot/process; owned opaque lock; static capacity remains DD choice. */
    return LOCK_NOT_IMPLEMENTED;
}

LockResult lock_destroy(KernelLock *lock)
{
    (void)lock;
    /* TODO(LOCK): lock_destroy — Only free lock without waiters; owner lifetime protected. */
    return LOCK_NOT_IMPLEMENTED;
}

LockResult lock_acquire(KernelLock *lock)
{
    (void)lock;
    /* TODO(LOCK): lock_acquire — Process only after scheduler ready; atomic waiter registration and direct donation; boot mode IRQ-save. */
    return LOCK_NOT_IMPLEMENTED;
}

LockResult lock_try_acquire(KernelLock *lock)
{
    (void)lock;
    /* TODO(LOCK): lock_try_acquire — No sleep, busy on owned; not a general IRQ-safe lock. */
    return LOCK_NOT_IMPLEMENTED;
}

LockResult lock_release(KernelLock *lock)
{
    (void)lock;
    /* TODO(LOCK): lock_release — Owner only; restore saved IF in boot mode, wake waiters/recompute donations in runtime. */
    return LOCK_NOT_IMPLEMENTED;
}

LockResult lock_enable_blocking(void)
{
    /* TODO(LOCK): lock_enable_blocking — Boot after scheduler ready and no outstanding boot locks. */
    return LOCK_NOT_IMPLEMENTED;
}

