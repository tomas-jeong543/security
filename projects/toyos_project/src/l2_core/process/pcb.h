#ifndef TOYOS_SRC_L2_CORE_PROCESS_PCB_H
#define TOYOS_SRC_L2_CORE_PROCESS_PCB_H

#include <stdint.h>
#include <stddef.h>
#include "common/values.h"
#include "l2_core/core_types.h"

/* v0.4 interface candidate (not a runtime implementation). Own PCB pool, PID identity and process state; no call to paging, FS, scheduler or IPC.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    PCB_OK = 0,
    PCB_INVALID_ARG = -1,
    PCB_NOT_READY = -2,
    PCB_EXHAUSTED = -3,
    PCB_NOT_FOUND = -4,
    PCB_BUSY = -5,
    PCB_BAD_STATE = -6,
    PCB_NOT_IMPLEMENTED = -127
} PcbResult;

typedef struct { PhysAddr directory, arena; VirtAddr stack_top; VirtAddr saved_esp; } PcbExecution;
typedef struct { ProcessId pid, parent; ProcessState state; uint8_t base_priority, effective_priority; TickCount cpu_ticks, ready_ticks; uint64_t switches; } PcbSnapshot;

/* Boot; clear eight user PCB slots, PID allocator and separate kernel contexts. */
PcbResult pcb_init(void);
/* Reserve NEW PCB, independent PID; not externally runnable yet. */
PcbResult pcb_alloc(ProcessId parent, uint8_t priority, ProcessId *pid, Pcb **out);
/* Process; protected live retained reference; pair pcb_put. */
PcbResult pcb_find(ProcessId pid, Pcb **out);
/* Release retained reference; not an implicit reclaim. */
PcbResult pcb_put(Pcb *pcb);
/* NEW only. Borrow prepared resources until scheduler_publish commits. Creator unwinds every failed spawn. */
PcbResult pcb_bind_execution(Pcb *pcb, AddressSpace *space, PhysAddr directory, PhysAddr arena, VirtAddr stack_top, VirtAddr saved_esp);
/* Pointer-free snapshot only. Addresses grant no lifetime. Use pcb_space_acquire for a retained address space. */
PcbResult pcb_execution(const Pcb *pcb, PcbExecution *out);
/* Copy observation; no raw mutable fields. */
PcbResult pcb_snapshot(const Pcb *pcb, PcbSnapshot *out);
/* Scheduler-only, IRQ-save protected; NEW/BLOCKED to READY after queue coordination; RUNNING uses pcb_suspend. */
PcbResult pcb_make_ready(Pcb *pcb);
/* Scheduler-only, READY to RUNNING; reset aging boost under same protection. */
PcbResult pcb_start_running(Pcb *pcb);
/* Scheduler-only; commit the completed saved frame and RUNNING to READY/BLOCKED transition with queues; exact C/NASM continuation-write ordering reviewed in DD. */
PcbResult pcb_suspend(Pcb *pcb, VirtAddr saved_esp, uint8_t blocked);
/* Scheduler-only; mark terminal and preserve exit code without freeing. */
PcbResult pcb_mark_terminated(Pcb *pcb, int32_t code);
/* Terminated only, copy recorded status for Reaper. */
PcbResult pcb_exit_code(const Pcb *pcb, int32_t *out);
/* Scheduler-only protected observation update, no general field setter. */
PcbResult pcb_account(Pcb *pcb, TickCount cpu_delta, TickCount ready_delta, uint8_t switched, uint8_t effective_priority);
/* NEW rollback or TERMINATED off-stack after external resources released and no other retained references. */
PcbResult pcb_release(Pcb *pcb);

/* Retained address space of a live PCB. Reject pending teardown. Pair with pcb_space_put before releasing the PCB. */
PcbResult pcb_space_acquire(Pcb *pcb, AddressSpace **out);

/* Release one prior space acquire. Owner must defer destruction while borrowed by retained clients. */
PcbResult pcb_space_put(Pcb *pcb, AddressSpace *space);

#endif
