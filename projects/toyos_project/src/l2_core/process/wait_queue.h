#ifndef TOYOS_SRC_L2_CORE_PROCESS_WAIT_QUEUE_H
#define TOYOS_SRC_L2_CORE_PROCESS_WAIT_QUEUE_H

#include <stdint.h>
#include <stddef.h>
#include "l2_core/core_types.h"

/* v0.4 interface candidate (not a runtime implementation). Opaque wait-queue owner; create static-slot handles; Scheduler owns atomic waiter transitions.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    WAIT_OK = 0,
    WAIT_INVALID_ARG = -1,
    WAIT_NOT_READY = -2,
    WAIT_EXHAUSTED = -3,
    WAIT_BUSY = -4,
    WAIT_NOT_IMPLEMENTED = -127
} WaitResult;

/* Boot; initialize pool or owner-provided storage contract in DD. */
WaitResult wait_queue_init(void);
/* Boot/process; empty queue; owner must destroy. */
WaitResult wait_queue_create(WaitQueue **out);
/* No waiters or references; caller holds lifetime protection. */
WaitResult wait_queue_destroy(WaitQueue *queue);

#endif
