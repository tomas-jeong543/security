#include "pcb.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

PcbResult pcb_init(void)
{
    /* TODO(PCB): pcb_init — Boot; clear eight user PCB slots, PID allocator and separate kernel contexts. */
    return PCB_NOT_IMPLEMENTED;
}

PcbResult pcb_alloc(ProcessId parent, uint8_t priority, ProcessId *pid, Pcb **out)
{
    (void)parent;
    (void)priority;
    (void)pid;
    (void)out;
    /* TODO(PCB): pcb_alloc — Reserve NEW PCB, independent PID; not externally runnable yet. */
    return PCB_NOT_IMPLEMENTED;
}

PcbResult pcb_find(ProcessId pid, Pcb **out)
{
    (void)pid;
    (void)out;
    /* TODO(PCB): pcb_find — Process; protected live retained reference; pair pcb_put. */
    return PCB_NOT_IMPLEMENTED;
}

PcbResult pcb_put(Pcb *pcb)
{
    (void)pcb;
    /* TODO(PCB): pcb_put — Release retained reference; not an implicit reclaim. */
    return PCB_NOT_IMPLEMENTED;
}

PcbResult pcb_bind_execution(Pcb *pcb, AddressSpace *space, PhysAddr directory, PhysAddr arena, VirtAddr stack_top, VirtAddr saved_esp)
{
    (void)pcb;
    (void)space;
    (void)directory;
    (void)arena;
    (void)stack_top;
    (void)saved_esp;
    /* TODO(PCB): pcb_bind_execution — NEW only. Borrow prepared resources until scheduler_publish commits. Creator unwinds every failed spawn. */
    return PCB_NOT_IMPLEMENTED;
}

PcbResult pcb_execution(const Pcb *pcb, PcbExecution *out)
{
    (void)pcb;
    (void)out;
    /* TODO(PCB): pcb_execution — Pointer-free snapshot only. Addresses grant no lifetime. Use pcb_space_acquire for a retained address space. */
    return PCB_NOT_IMPLEMENTED;
}

PcbResult pcb_snapshot(const Pcb *pcb, PcbSnapshot *out)
{
    (void)pcb;
    (void)out;
    /* TODO(PCB): pcb_snapshot — Copy observation; no raw mutable fields. */
    return PCB_NOT_IMPLEMENTED;
}

PcbResult pcb_make_ready(Pcb *pcb)
{
    (void)pcb;
    /* TODO(PCB): pcb_make_ready — Scheduler-only, IRQ-save protected; NEW/BLOCKED to READY after queue coordination; RUNNING uses pcb_suspend. */
    return PCB_NOT_IMPLEMENTED;
}

PcbResult pcb_start_running(Pcb *pcb)
{
    (void)pcb;
    /* TODO(PCB): pcb_start_running — Scheduler-only, READY to RUNNING; reset aging boost under same protection. */
    return PCB_NOT_IMPLEMENTED;
}

PcbResult pcb_suspend(Pcb *pcb, VirtAddr saved_esp, uint8_t blocked)
{
    (void)pcb;
    (void)saved_esp;
    (void)blocked;
    /* TODO(PCB): pcb_suspend — Scheduler-only; commit the completed saved frame and RUNNING to READY/BLOCKED transition with queues; exact C/NASM continuation-write ordering reviewed in DD. */
    return PCB_NOT_IMPLEMENTED;
}

PcbResult pcb_mark_terminated(Pcb *pcb, int32_t code)
{
    (void)pcb;
    (void)code;
    /* TODO(PCB): pcb_mark_terminated — Scheduler-only; mark terminal and preserve exit code without freeing. */
    return PCB_NOT_IMPLEMENTED;
}

PcbResult pcb_exit_code(const Pcb *pcb, int32_t *out)
{
    (void)pcb;
    (void)out;
    /* TODO(PCB): pcb_exit_code — Terminated only, copy recorded status for Reaper. */
    return PCB_NOT_IMPLEMENTED;
}

PcbResult pcb_account(Pcb *pcb, TickCount cpu_delta, TickCount ready_delta, uint8_t switched, uint8_t effective_priority)
{
    (void)pcb;
    (void)cpu_delta;
    (void)ready_delta;
    (void)switched;
    (void)effective_priority;
    /* TODO(PCB): pcb_account — Scheduler-only protected observation update, no general field setter. */
    return PCB_NOT_IMPLEMENTED;
}

PcbResult pcb_release(Pcb *pcb)
{
    (void)pcb;
    /* TODO(PCB): pcb_release — NEW rollback or TERMINATED off-stack after external resources released and no other retained references. */
    return PCB_NOT_IMPLEMENTED;
}

PcbResult pcb_space_acquire(Pcb *pcb, AddressSpace **out)
{
    (void)pcb;
    (void)out;
    /* PCB DD: Retained address space of a live PCB. Reject pending teardown. Pair with pcb_space_put before releasing the PCB. */
    return PCB_NOT_IMPLEMENTED;
}

PcbResult pcb_space_put(Pcb *pcb, AddressSpace *space)
{
    (void)pcb;
    (void)space;
    /* PCB DD: Release one prior space acquire. Owner must defer destruction while borrowed by retained clients. */
    return PCB_NOT_IMPLEMENTED;
}
