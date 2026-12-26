#include "port_io_ext.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

uint16_t inw(uint16_t port)
{
    (void)port;
    /* TODO(DIRECT): inw — Ring 0 I/O port word read; bounded. */
    __builtin_trap();
}

void outw(uint16_t port, uint16_t value)
{
    (void)port;
    (void)value;
    /* TODO(DIRECT): outw — Ring 0 I/O port word write; bounded. */
    __builtin_trap();
}

