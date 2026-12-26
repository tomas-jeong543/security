#ifndef TOYOS_SRC_L1_HAL_SERIAL_H
#define TOYOS_SRC_L1_HAL_SERIAL_H

#include <stdint.h>
#include <stddef.h>

/* v0.4 interface candidate (not a runtime implementation). Bounded emergency serial I/O; no heap/lock.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    SERIAL_OK = 0,
    SERIAL_INVALID_ARG = -1,
    SERIAL_UNAVAILABLE = -2,
    SERIAL_TIMEOUT = -3,
    SERIAL_NOT_IMPLEMENTED = -127
} SerialResult;

/* Boot, configure hardware; unavailable device returns an error. */
SerialResult serial_init(void);
/* Bounded polling only; IRQ/panic safe, no waiting on locks. */
SerialResult serial_try_write(uint8_t byte);

#endif
