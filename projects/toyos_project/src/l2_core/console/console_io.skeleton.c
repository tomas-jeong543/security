#include "console_io.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

ConsoleResult console_io_init(void)
{
    /* TODO(CONSOLE): console_io_init — Boot before device IRQ; initialize input wait state while preserving baseline console. */
    return CONSOLE_NOT_IMPLEMENTED;
}

ConsoleResult console_read_bytes(void *buffer, ByteCount capacity, ByteCount *read)
{
    (void)buffer;
    (void)capacity;
    (void)read;
    /* TODO(CONSOLE): console_read_bytes — Process; block/recheck atomically; caller L3 verifies foreground. */
    return CONSOLE_NOT_IMPLEMENTED;
}

ConsoleResult console_try_read_bytes(void *buffer, ByteCount capacity, ByteCount *read)
{
    (void)buffer;
    (void)capacity;
    (void)read;
    /* TODO(CONSOLE): console_try_read_bytes — Process nonblocking; AGAIN if empty. */
    return CONSOLE_NOT_IMPLEMENTED;
}

ConsoleResult console_write_bytes(const void *buffer, ByteCount length)
{
    (void)buffer;
    (void)length;
    /* TODO(CONSOLE): console_write_bytes — Bounded kernel buffer and output serialization, no user pointers. */
    return CONSOLE_NOT_IMPLEMENTED;
}

void console_notify_input_irq(void)
{
    /* TODO(CONSOLE): console_notify_input_irq — IRQ-safe wakeup notification after accepted keyboard data; no blocking. */
    __builtin_trap();
}

