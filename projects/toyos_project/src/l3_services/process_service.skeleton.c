#include "process_service.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

ProcessServiceResult process_service_init(void)
{
    /* TODO(PROCESS_SERVICE): process_service_init — Boot; prepare process-service state before spawning. */
    return PROCESS_SERVICE_NOT_IMPLEMENTED;
}

ProcessServiceResult process_current(ServicePid *out)
{
    (void)out;
    /* TODO(PROCESS_SERVICE): process_current — Process; current live user identity. */
    return PROCESS_SERVICE_NOT_IMPLEMENTED;
}

ProcessServiceResult process_spawn(ServicePid caller, const char *path, uint32_t path_length, const char *const *argv, uint32_t argc, uint8_t foreground, ServicePid *out)
{
    (void)caller;
    (void)path;
    (void)path_length;
    (void)argv;
    (void)argc;
    (void)foreground;
    (void)out;
    /* TODO(PROCESS_SERVICE): process_spawn — Kernel input snapshots; reserve resources/record, prepare context, publish READY/PID only after all success; reverse rollback. */
    return PROCESS_SERVICE_NOT_IMPLEMENTED;
}

ProcessServiceResult process_exit(ServicePid caller, int32_t code)
{
    (void)caller;
    (void)code;
    /* TODO(PROCESS_SERVICE): process_exit — Current process only; mark terminated and arrange off-stack switch; success never resumes user execution. */
    return PROCESS_SERVICE_NOT_IMPLEMENTED;
}

ProcessServiceResult process_wait_pid(ServicePid caller, ServicePid child, ServiceMode mode, int32_t *code)
{
    (void)caller;
    (void)child;
    (void)mode;
    (void)code;
    /* TODO(PROCESS_SERVICE): process_wait_pid — Target child only; consume record, nonblocking AGAIN when pending. */
    return PROCESS_SERVICE_NOT_IMPLEMENTED;
}

ProcessServiceResult process_yield(void)
{
    /* TODO(PROCESS_SERVICE): process_yield — Process safe point, delegate Scheduler. */
    return PROCESS_SERVICE_NOT_IMPLEMENTED;
}

ProcessServiceResult process_sleep(uint32_t ticks)
{
    (void)ticks;
    /* TODO(PROCESS_SERVICE): process_sleep — Process, validated duration and wake deadline. */
    return PROCESS_SERVICE_NOT_IMPLEMENTED;
}

ProcessServiceResult process_get_ticks(uint64_t *out)
{
    (void)out;
    /* TODO(PROCESS_SERVICE): process_get_ticks — Value snapshot of timer; ABI wrapper narrows or copies as defined. */
    return PROCESS_SERVICE_NOT_IMPLEMENTED;
}

ProcessServiceResult process_ps(ServiceProcessInfo *out, uint32_t capacity, uint32_t *count)
{
    (void)out;
    (void)capacity;
    (void)count;
    /* TODO(PROCESS_SERVICE): process_ps — Bounded snapshot of mandatory observation fields. */
    return PROCESS_SERVICE_NOT_IMPLEMENTED;
}

