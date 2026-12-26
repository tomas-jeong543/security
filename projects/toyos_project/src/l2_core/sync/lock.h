#ifndef TOYOS_SRC_L2_CORE_SYNC_LOCK_H
#define TOYOS_SRC_L2_CORE_SYNC_LOCK_H

#include <stdint.h>
#include <stddef.h>
#include "l2_core/core_types.h"

/* v0.4 interface candidate (not a runtime implementation). Common blocking lock owner; pre-scheduler IRQ-save/restore mode, no spin/hybrid policy.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    LOCK_OK = 0,
    LOCK_INVALID_ARG = -1,
    LOCK_NOT_READY = -2,
    LOCK_EXHAUSTED = -3,
    LOCK_BUSY = -4,
    LOCK_BAD_CONTEXT = -5,
    LOCK_NOT_OWNER = -6,
    LOCK_NOT_IMPLEMENTED = -127
} LockResult;

/* Boot; initialize lock storage; no scheduler required. */
LockResult lock_init(void);
/* Boot/process; owned opaque lock; static capacity remains DD choice. */
LockResult lock_create(KernelLock **out);
/* Only free lock without waiters; owner lifetime protected. */
LockResult lock_destroy(KernelLock *lock);
/* Process only after scheduler ready; atomic waiter registration and direct donation; boot mode IRQ-save. */
LockResult lock_acquire(KernelLock *lock);
/* No sleep, busy on owned; not a general IRQ-safe lock. */
LockResult lock_try_acquire(KernelLock *lock);
/* Owner only; restore saved IF in boot mode, wake waiters/recompute donations in runtime. */
LockResult lock_release(KernelLock *lock);
/* Boot after scheduler ready and no outstanding boot locks. */
LockResult lock_enable_blocking(void);

#endif
