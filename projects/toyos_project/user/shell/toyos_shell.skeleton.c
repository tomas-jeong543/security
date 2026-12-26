#include "toyos_shell.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

UserShellResult user_shell_init(void)
{
    /* TODO(USER_SHELL): user_shell_init — Initialize local input/history-free state after startup. */
    return USER_SHELL_NOT_IMPLEMENTED;
}

UserShellResult user_shell_execute(const char *line, uint32_t length, int32_t *exit_status)
{
    (void)line;
    (void)length;
    (void)exit_status;
    /* TODO(USER_SHELL): user_shell_execute — Parse entire bounded input: quotes/options/semicolon/foreground/background/&&/||; max sixteen argv. */
    return USER_SHELL_NOT_IMPLEMENTED;
}

_Noreturn void user_shell_run(void)
{
    /* TODO(USER_SHELL): user_shell_run — Read foreground console, execute commands, reap background exit records via syscalls. */
    __builtin_trap();
}

