#include "wait_queue.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

WaitResult wait_queue_init(void)
{
    /* TODO(WAIT): wait_queue_init — Boot; initialize pool or owner-provided storage contract in DD. */
    return WAIT_NOT_IMPLEMENTED;
}

WaitResult wait_queue_create(WaitQueue **out)
{
    (void)out;
    /* TODO(WAIT): wait_queue_create — Boot/process; empty queue; owner must destroy. */
    return WAIT_NOT_IMPLEMENTED;
}

WaitResult wait_queue_destroy(WaitQueue *queue)
{
    (void)queue;
    /* TODO(WAIT): wait_queue_destroy — No waiters or references; caller holds lifetime protection. */
    return WAIT_NOT_IMPLEMENTED;
}

