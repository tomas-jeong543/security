#ifndef TOYOS_SRC_L1_HAL_PIT_H
#define TOYOS_SRC_L1_HAL_PIT_H

#include <stdint.h>
#include <stddef.h>
#include "common/values.h"

/* v0.4 interface candidate (not a runtime implementation). Program PIT channel 0; IRQ handler and tick accounting remain L2.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    PIT_OK = 0,
    PIT_INVALID_ARG = -1,
    PIT_IO_ERROR = -2,
    PIT_NOT_IMPLEMENTED = -127
} PitResult;

/* Boot, IF off; 200Hz requested by timer; reject unsupported divisor. */
PitResult pit_configure(FrequencyHz hz);

#endif
