#include "pic_control.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

void pic_init_masked(void)
{
    /* TODO(DIRECT): pic_init_masked — Remap to 0x20/0x28, all lines masked until Core enables them. */
    __builtin_trap();
}

void pic_mask_irq(uint8_t irq)
{
    (void)irq;
    /* TODO(DIRECT): pic_mask_irq — Caller verifies line 0..15; serialize mask read/modify/write. */
    __builtin_trap();
}

void pic_unmask_irq(uint8_t irq)
{
    (void)irq;
    /* TODO(DIRECT): pic_unmask_irq — Caller verifies line and cascade readiness; IF state unchanged. */
    __builtin_trap();
}

uint16_t pic_read_mask(void)
{
    /* TODO(DIRECT): pic_read_mask — Return mask snapshot, caller protects related updates. */
    __builtin_trap();
}

