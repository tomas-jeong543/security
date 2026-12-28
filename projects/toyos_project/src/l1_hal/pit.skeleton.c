#include "pit.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

PitResult pit_configure(FrequencyHz hz)
{
    (void)hz;
    /* TODO(PIT): pit_configure — Boot, IF off; 200Hz requested by timer; reject unsupported divisor. */
    return PIT_NOT_IMPLEMENTED;
}

