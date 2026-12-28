#ifndef TOYOS_SRC_L2_CORE_PROCESS_SCHEDULER_H
#define TOYOS_SRC_L2_CORE_PROCESS_SCHEDULER_H

#include <stdint.h>
#include <stddef.h>
#include "common/values.h"
#include "l2_core/process/pcb.h"

/* v0.4 interface candidate (not a runtime implementation). Own run queues, safe-point preemption, current context and priority changes. No Lock/Paging/Service call.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    SCHED_OK = 0,
    SCHED_INVALID_ARG = -1,
    SCHED_NOT_READY = -2,
    SCHED_BAD_STATE = -3,
    SCHED_BUSY = -4,
    SCHED_NOT_FOUND = -5,
    SCHED_EXHAUSTED = -6,
    SCHED_NOT_IMPLEMENTED = -127
} SchedResult;

/* Boot before interrupts enabled; create separate idle/kernel context; 8 queues. */
SchedResult scheduler_init(void);
/* NEW -> READY publication transfers cleanup duty to the process lifecycle. Failure leaves creator responsible. */
SchedResult scheduler_publish(Pcb *pcb);
/* Bounded snapshot for process context; idle/kernel distinct. */
SchedResult scheduler_current(ProcessId *out);
/* Pointer-free execution snapshot. Address validity is bounded by the pinned execution context. */
SchedResult scheduler_current_execution(PcbExecution *out);
/* IRQ-safe, 200Hz; account/aging/need_resched only; no blocking. */
void scheduler_tick(void);
/* EOI already complete; user preemption or safe kernel return only. */
void scheduler_irq_return(InterruptFrame *frame);
/* Process safe point; yield and resume when scheduled. */
SchedResult scheduler_yield(void);
/* Process only; overflow-safe wake deadline. */
SchedResult scheduler_sleep(TickDuration ticks);
/* Safe point: no held locks, preempt_count/IRQ depth zero; otherwise defer. */
SchedResult scheduler_cond_resched(void);
/* Per-context nesting; IRQ state not changed. */
void scheduler_preempt_disable(void);
/* Restore nesting; never implicit unsafe switch. */
void scheduler_preempt_enable(void);
/* Atomic check/register/block handshake; caller holds IRQ-save scope, consumes token on success, recheck on wake. */
SchedResult scheduler_block_current(WaitQueue *queue, uint32_t irq_flags);
/* IRQ-save scope; remove waiter and publish READY; no blocking. */
SchedResult scheduler_wake_one(WaitQueue *queue);
/* IRQ-save scope; no blocking. */
SchedResult scheduler_wake_all(WaitQueue *queue);
/* Called by Lock Manager under protected state; direct per-source donation, not chain. */
SchedResult scheduler_donation_set(ProcessId owner, uint32_t source, uint8_t priority);
/* Recompute effective priority from remaining sources and aging. */
SchedResult scheduler_donation_clear(ProcessId owner, uint32_t source);
/* Process/exception path mark non-runnable, record code; no freeing active stack. */
SchedResult scheduler_terminate_current(int32_t code);
/* Reaper; only inactive terminated PCB; exclusive cleanup claim. */
SchedResult scheduler_take_terminated(Pcb **out);
/* Process; copy bounded observed entries; no kernel references exposed. */
SchedResult scheduler_snapshot(PcbSnapshot *out, EntryCount capacity, EntryCount *count);

#endif
