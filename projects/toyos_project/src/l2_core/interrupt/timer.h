#ifndef TOYOS_SRC_L2_CORE_INTERRUPT_TIMER_H
#define TOYOS_SRC_L2_CORE_INTERRUPT_TIMER_H

#include <stdint.h>
#include <stddef.h>
#include "common/values.h"

/* v0.4 interface candidate (not a runtime implementation). PIT tick accounting and Scheduler notification; no hardware register programming outside HAL.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    TIMER_OK = 0,
    TIMER_INVALID_ARG = -1,
    TIMER_NOT_READY = -2,
    TIMER_IO_ERROR = -3,
    TIMER_NOT_IMPLEMENTED = -127
} TimerResult;

/* Boot, request PIT 200Hz; interrupts remain masked. */
TimerResult timer_init(void);
/* IRQ0, increment tick and notify scheduler; dispatcher handles EOI. */
void timer_irq(void);
/* Atomic bounded snapshot on 32-bit CPU; never wait in IRQ. */
TickCount timer_get_ticks(void);

#endif
