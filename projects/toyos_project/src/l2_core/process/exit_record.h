#ifndef TOYOS_SRC_L2_CORE_PROCESS_EXIT_RECORD_H
#define TOYOS_SRC_L2_CORE_PROCESS_EXIT_RECORD_H

#include <stdint.h>
#include <stddef.h>
#include "l2_core/core_types.h"

/* v0.4 interface candidate (not a runtime implementation). Separate exit record lifetime from PCB; reserve before READY, consume targeted record.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    EXIT_RECORD_OK = 0,
    EXIT_RECORD_INVALID_ARG = -1,
    EXIT_RECORD_NOT_READY = -2,
    EXIT_RECORD_EXHAUSTED = -3,
    EXIT_RECORD_NOT_FOUND = -4,
    EXIT_RECORD_AGAIN = -5,
    EXIT_RECORD_BUSY = -6,
    EXIT_RECORD_NOT_IMPLEMENTED = -127
} ExitRecordResult;

/* Boot; static record storage. */
ExitRecordResult exit_record_init(void);
/* NEW; must succeed before PID publish; fail on collision/exhaustion. */
ExitRecordResult exit_record_reserve(ProcessId parent, ProcessId child);
/* Spawn rollback before publication only. */
ExitRecordResult exit_record_cancel(ProcessId child);
/* Reaper normal context after resources gone; publish and wake parent. */
ExitRecordResult exit_record_complete(ProcessId child, int32_t code);
/* Process; targeted child only; block atomically and consume. */
ExitRecordResult exit_record_wait(ProcessId parent, ProcessId child, int32_t *code);
/* Nonblocking; E_AGAIN equivalent if pending; consume on success. */
ExitRecordResult exit_record_try_wait(ProcessId parent, ProcessId child, int32_t *code);
/* Reaper; detach/reclaim pending records without stale references. */
ExitRecordResult exit_record_orphan(ProcessId parent);

#endif
