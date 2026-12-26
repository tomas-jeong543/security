#include "serial.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

SerialResult serial_init(void)
{
    /* TODO(SERIAL): serial_init — Boot, configure hardware; unavailable device returns an error. */
    return SERIAL_NOT_IMPLEMENTED;
}

SerialResult serial_try_write(uint8_t byte)
{
    (void)byte;
    /* TODO(SERIAL): serial_try_write — Bounded polling only; IRQ/panic safe, no waiting on locks. */
    return SERIAL_NOT_IMPLEMENTED;
}

