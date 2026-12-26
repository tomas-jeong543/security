#include "exit_record.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

ExitRecordResult exit_record_init(void)
{
    /* TODO(EXIT_RECORD): exit_record_init — Boot; static record storage. */
    return EXIT_RECORD_NOT_IMPLEMENTED;
}

ExitRecordResult exit_record_reserve(ProcessId parent, ProcessId child)
{
    (void)parent;
    (void)child;
    /* TODO(EXIT_RECORD): exit_record_reserve — NEW; must succeed before PID publish; fail on collision/exhaustion. */
    return EXIT_RECORD_NOT_IMPLEMENTED;
}

ExitRecordResult exit_record_cancel(ProcessId child)
{
    (void)child;
    /* TODO(EXIT_RECORD): exit_record_cancel — Spawn rollback before publication only. */
    return EXIT_RECORD_NOT_IMPLEMENTED;
}

ExitRecordResult exit_record_complete(ProcessId child, int32_t code)
{
    (void)child;
    (void)code;
    /* TODO(EXIT_RECORD): exit_record_complete — Reaper normal context after resources gone; publish and wake parent. */
    return EXIT_RECORD_NOT_IMPLEMENTED;
}

ExitRecordResult exit_record_wait(ProcessId parent, ProcessId child, int32_t *code)
{
    (void)parent;
    (void)child;
    (void)code;
    /* TODO(EXIT_RECORD): exit_record_wait — Process; targeted child only; block atomically and consume. */
    return EXIT_RECORD_NOT_IMPLEMENTED;
}

ExitRecordResult exit_record_try_wait(ProcessId parent, ProcessId child, int32_t *code)
{
    (void)parent;
    (void)child;
    (void)code;
    /* TODO(EXIT_RECORD): exit_record_try_wait — Nonblocking; E_AGAIN equivalent if pending; consume on success. */
    return EXIT_RECORD_NOT_IMPLEMENTED;
}

ExitRecordResult exit_record_orphan(ProcessId parent)
{
    (void)parent;
    /* TODO(EXIT_RECORD): exit_record_orphan — Reaper; detach/reclaim pending records without stale references. */
    return EXIT_RECORD_NOT_IMPLEMENTED;
}

