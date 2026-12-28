#include "console_service.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

ConsoleServiceResult console_service_init(void)
{
    /* TODO(CONSOLE_SERVICE): console_service_init — Boot before user launch; initial kernel console owner. */
    return CONSOLE_SERVICE_NOT_IMPLEMENTED;
}

ConsoleServiceResult console_service_set_foreground(ProcessId shell, ProcessId foreground)
{
    (void)shell;
    (void)foreground;
    /* TODO(CONSOLE_SERVICE): console_service_set_foreground — Authorized shell/process composition; validate current owner and new live PID. */
    return CONSOLE_SERVICE_NOT_IMPLEMENTED;
}

ConsoleServiceResult console_service_restore(ProcessId exiting)
{
    (void)exiting;
    /* TODO(CONSOLE_SERVICE): console_service_restore — On exit/fault restore live shell ownership; no input competition. */
    return CONSOLE_SERVICE_NOT_IMPLEMENTED;
}

ConsoleServiceResult console_service_read(ProcessId caller, void *buffer, ByteCount capacity, ByteCount *done)
{
    (void)caller;
    (void)buffer;
    (void)capacity;
    (void)done;
    /* TODO(CONSOLE_SERVICE): console_service_read — Process; foreground only; recheck ownership on wake; input kernel buffer. */
    return CONSOLE_SERVICE_NOT_IMPLEMENTED;
}

ConsoleServiceResult console_service_write(const void *buffer, ByteCount length, ByteCount *done)
{
    (void)buffer;
    (void)length;
    (void)done;
    /* TODO(CONSOLE_SERVICE): console_service_write — Process; output kernel snapshot, not user pointer. */
    return CONSOLE_SERVICE_NOT_IMPLEMENTED;
}

ConsoleServiceResult console_service_clear(ProcessId caller)
{
    (void)caller;
    /* TODO(CONSOLE_SERVICE): console_service_clear — Process, validate console access; delegate to L2 clear. */
    return CONSOLE_SERVICE_NOT_IMPLEMENTED;
}

