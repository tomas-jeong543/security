#include "interrupt_control.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

InterruptResult interrupts_init_early(void)
{
    /* TODO(INTERRUPT): interrupts_init_early — Boot, IF off; install kernel exception gates and DF task gate before Paging. */
    return INTERRUPT_NOT_IMPLEMENTED;
}

InterruptResult interrupts_register_syscall(uint32_t entry_address)
{
    (void)entry_address;
    /* TODO(INTERRUPT): interrupts_register_syscall — Boot composition only, DPL3 int 0x80 gate; no L4 C dependency. */
    return INTERRUPT_NOT_IMPLEMENTED;
}

InterruptResult interrupts_init_devices(void)
{
    /* TODO(INTERRUPT): interrupts_init_devices — Boot; PIC masked, add IRQ0/IRQ1 handlers; no sti. */
    return INTERRUPT_NOT_IMPLEMENTED;
}

InterruptResult interrupts_start(void)
{
    /* TODO(INTERRUPT): interrupts_start — Boot once all required handlers and Core ready; unmask intended lines and enable IF. */
    return INTERRUPT_NOT_IMPLEMENTED;
}

void interrupt_dispatch(InterruptFrame *frame)
{
    (void)frame;
    /* TODO(INTERRUPT): interrupt_dispatch — Stub boundary, normalize IRQ/exception, EOI before scheduling, no blocking. */
    __builtin_trap();
}

