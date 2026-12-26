#ifndef TOYOS_SRC_L3_SERVICES_CONSOLE_SERVICE_H
#define TOYOS_SRC_L3_SERVICES_CONSOLE_SERVICE_H

#include <stdint.h>
#include <stddef.h>
#include "service_types.h"

/* v0.4 interface candidate (not a runtime implementation). Foreground policy; always coordinate with Process Service; no reverse Process Service call.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    CONSOLE_SERVICE_OK = 0,
    CONSOLE_SERVICE_INVALID_ARG = -1,
    CONSOLE_SERVICE_NOT_READY = -2,
    CONSOLE_SERVICE_NOT_FOREGROUND = -3,
    CONSOLE_SERVICE_NOT_FOUND = -4,
    CONSOLE_SERVICE_AGAIN = -5,
    CONSOLE_SERVICE_IO_ERROR = -6,
    CONSOLE_SERVICE_NOT_IMPLEMENTED = -127
} ConsoleServiceResult;

/* Boot before user launch; initial kernel console owner. */
ConsoleServiceResult console_service_init(void);
/* Authorized shell/process composition; validate current owner and new live PID. */
ConsoleServiceResult console_service_set_foreground(ServicePid shell, ServicePid foreground);
/* On exit/fault restore live shell ownership; no input competition. */
ConsoleServiceResult console_service_restore(ServicePid exiting);
/* Process; foreground only; recheck ownership on wake; input kernel buffer. */
ConsoleServiceResult console_service_read(ServicePid caller, void *buffer, uint32_t capacity, uint32_t *done);
/* Process; output kernel snapshot, not user pointer. */
ConsoleServiceResult console_service_write(const void *buffer, uint32_t length, uint32_t *done);
/* Process, validate console access; delegate to L2 clear. */
ConsoleServiceResult console_service_clear(ServicePid caller);

#endif
