#ifndef TOYOS_SRC_L2_CORE_CONSOLE_LOG_H
#define TOYOS_SRC_L2_CORE_CONSOLE_LOG_H

#include <stdint.h>
#include <stddef.h>
#include "common/values.h"
#include "l2_core/core_types.h"

/* v0.4 interface candidate (not a runtime implementation). Bounded diagnostic output, no dependency on heap/FS in emergency path.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    LOG_OK = 0,
    LOG_INVALID_ARG = -1,
    LOG_NOT_READY = -2,
    LOG_IO_ERROR = -3,
    LOG_NOT_IMPLEMENTED = -127
} LogResult;

typedef enum { LOG_DEBUG, LOG_INFO, LOG_WARN, LOG_ERROR } LogLevel;
/* Boot; minimum VGA diagnostic usable before full services. */
LogResult log_init(void);
/* Borrow bounded kernel buffers; normal context; no user pointers. */
LogResult log_write(LogLevel level, const char *module, const char *text, ByteCount length);
/* IRQ/exception/panic safe; bounded best-effort direct output, no lock. */
void log_emergency(const char *text, ByteCount length);
/* Fail-stop; disable IRQ, minimal diagnostic, halt forever. */
_Noreturn void kernel_panic(const char *reason, const InterruptFrame *frame);

#endif
