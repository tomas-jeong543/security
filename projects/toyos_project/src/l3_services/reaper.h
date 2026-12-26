#ifndef TOYOS_SRC_L3_SERVICES_REAPER_H
#define TOYOS_SRC_L3_SERVICES_REAPER_H

#include <stdint.h>
#include <stddef.h>

/* v0.4 interface candidate (not a runtime implementation). Off-stack cleanup coordinator; never run from IRQ/fault or on victim stack.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    REAPER_OK = 0,
    REAPER_INVALID_ARG = -1,
    REAPER_NOT_READY = -2,
    REAPER_AGAIN = -3,
    REAPER_BUSY = -4,
    REAPER_CLEANUP_ERROR = -5,
    REAPER_NOT_IMPLEMENTED = -127
} ReaperResult;

/* Boot; initialize cleanup execution context before user processes. */
ReaperResult reaper_init(void);
/* Normal context, claim terminated inactive PCB; restore console, cleanup FD/IPC, unmap/free resources, then publish exit record and reclaim PCB. */
ReaperResult reaper_run_one(void);

#endif
