#ifndef TOYOS_SRC_L2_CORE_CONSOLE_CONSOLE_IO_H
#define TOYOS_SRC_L2_CORE_CONSOLE_CONSOLE_IO_H

#include <stdint.h>
#include <stddef.h>
#include "common/values.h"

/* v0.4 interface candidate (not a runtime implementation). Core keyboard/console mechanism; foreground user ownership lies in L3.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    CONSOLE_OK = 0,
    CONSOLE_INVALID_ARG = -1,
    CONSOLE_NOT_READY = -2,
    CONSOLE_AGAIN = -3,
    CONSOLE_IO_ERROR = -4,
    CONSOLE_NOT_IMPLEMENTED = -127
} ConsoleResult;

/* Boot before device IRQ; initialize input wait state while preserving baseline console. */
ConsoleResult console_io_init(void);
/* Process; block/recheck atomically; caller L3 verifies foreground. */
ConsoleResult console_read_bytes(void *buffer, ByteCount capacity, ByteCount *read);
/* Process nonblocking; AGAIN if empty. */
ConsoleResult console_try_read_bytes(void *buffer, ByteCount capacity, ByteCount *read);
/* Bounded kernel buffer and output serialization, no user pointers. */
ConsoleResult console_write_bytes(const void *buffer, ByteCount length);
/* IRQ-safe wakeup notification after accepted keyboard data; no blocking. */
void console_notify_input_irq(void);

#endif
