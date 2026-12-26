#ifndef TOYOS_USER_INCLUDE_TOYOS_SHELL_H
#define TOYOS_USER_INCLUDE_TOYOS_SHELL_H

#include <stdint.h>
#include <stddef.h>

/* v0.4 interface candidate (not a runtime implementation). Ring3 shell parser/executor; retain separate kernel debug shell.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    USER_SHELL_OK = 0,
    USER_SHELL_INVALID_ARG = -1,
    USER_SHELL_SYNTAX = -2,
    USER_SHELL_TOO_LONG = -3,
    USER_SHELL_TOO_MANY_ARGS = -4,
    USER_SHELL_IO_ERROR = -5,
    USER_SHELL_NOT_IMPLEMENTED = -127
} UserShellResult;

/* Initialize local input/history-free state after startup. */
UserShellResult user_shell_init(void);
/* Parse entire bounded input: quotes/options/semicolon/foreground/background/&&/||; max sixteen argv. */
UserShellResult user_shell_execute(const char *line, uint32_t length, int32_t *exit_status);
/* Read foreground console, execute commands, reap background exit records via syscalls. */
_Noreturn void user_shell_run(void);

#endif
