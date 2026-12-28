#include "timer.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

TimerResult timer_init(void)
{
    /* TODO(TIMER): timer_init — Boot, request PIT 200Hz; interrupts remain masked. */
    return TIMER_NOT_IMPLEMENTED;
}

void timer_irq(void)
{
    /* TODO(TIMER): timer_irq — IRQ0, increment tick and notify scheduler; dispatcher handles EOI. */
    __builtin_trap();
}

TickCount timer_get_ticks(void)
{
    /* TODO(TIMER): timer_get_ticks — Atomic bounded snapshot on 32-bit CPU; never wait in IRQ. */
    __builtin_trap();
}

