#include "log.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

LogResult log_init(void)
{
    /* TODO(LOG): log_init — Boot; minimum VGA diagnostic usable before full services. */
    return LOG_NOT_IMPLEMENTED;
}

LogResult log_write(LogLevel level, const char *module, const char *text, ByteCount length)
{
    (void)level;
    (void)module;
    (void)text;
    (void)length;
    /* TODO(LOG): log_write — Borrow bounded kernel buffers; normal context; no user pointers. */
    return LOG_NOT_IMPLEMENTED;
}

void log_emergency(const char *text, ByteCount length)
{
    (void)text;
    (void)length;
    /* TODO(LOG): log_emergency — IRQ/exception/panic safe; bounded best-effort direct output, no lock. */
    __builtin_trap();
}

_Noreturn void kernel_panic(const char *reason, const InterruptFrame *frame)
{
    (void)reason;
    (void)frame;
    /* TODO(LOG): kernel_panic — Fail-stop; disable IRQ, minimal diagnostic, halt forever. */
    __builtin_trap();
}

