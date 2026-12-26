#ifndef TOYOS_SRC_L3_SERVICES_PROCESS_SERVICE_H
#define TOYOS_SRC_L3_SERVICES_PROCESS_SERVICE_H

#include <stdint.h>
#include <stddef.h>
#include "service_types.h"

/* v0.4 interface candidate (not a runtime implementation). Compose PCB/arena/PD/loader/FD/exit record, commit READY last; user does not see NEW object.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    PROCESS_SERVICE_OK = 0,
    PROCESS_SERVICE_INVALID_ARG = -1,
    PROCESS_SERVICE_NOT_READY = -2,
    PROCESS_SERVICE_NOT_FOUND = -3,
    PROCESS_SERVICE_EXHAUSTED = -4,
    PROCESS_SERVICE_BUSY = -5,
    PROCESS_SERVICE_AGAIN = -6,
    PROCESS_SERVICE_PERMISSION = -7,
    PROCESS_SERVICE_LOAD_ERROR = -8,
    PROCESS_SERVICE_NOT_IMPLEMENTED = -127
} ProcessServiceResult;

/* Boot; prepare process-service state before spawning. */
ProcessServiceResult process_service_init(void);
/* Process; current live user identity. */
ProcessServiceResult process_current(ServicePid *out);
/* Kernel input snapshots; reserve resources/record, prepare context, publish READY/PID only after all success; reverse rollback. */
ProcessServiceResult process_spawn(ServicePid caller, const char *path, uint32_t path_length, const char *const *argv, uint32_t argc, uint8_t foreground, ServicePid *out);
/* Current process only; mark terminated and arrange off-stack switch; success never resumes user execution. */
ProcessServiceResult process_exit(ServicePid caller, int32_t code);
/* Target child only; consume record, nonblocking AGAIN when pending. */
ProcessServiceResult process_wait_pid(ServicePid caller, ServicePid child, ServiceMode mode, int32_t *code);
/* Process safe point, delegate Scheduler. */
ProcessServiceResult process_yield(void);
/* Process, validated duration and wake deadline. */
ProcessServiceResult process_sleep(uint32_t ticks);
/* Value snapshot of timer; ABI wrapper narrows or copies as defined. */
ProcessServiceResult process_get_ticks(uint64_t *out);
/* Bounded snapshot of mandatory observation fields. */
ProcessServiceResult process_ps(ServiceProcessInfo *out, uint32_t capacity, uint32_t *count);

#endif
