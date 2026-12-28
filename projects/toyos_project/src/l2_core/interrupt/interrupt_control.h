#ifndef TOYOS_SRC_L2_CORE_INTERRUPT_INTERRUPT_CONTROL_H
#define TOYOS_SRC_L2_CORE_INTERRUPT_INTERRUPT_CONTROL_H

#include <stdint.h>
#include <stddef.h>
#include "common/values.h"
#include "l2_core/core_types.h"

/* v0.4 interface candidate (not a runtime implementation). Own runtime IDT/gates and IRQ dispatch; registration is boot composition, not upper-layer call.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    INTERRUPT_OK = 0,
    INTERRUPT_INVALID_ARG = -1,
    INTERRUPT_NOT_READY = -2,
    INTERRUPT_BAD_STATE = -3,
    INTERRUPT_NOT_IMPLEMENTED = -127
} InterruptResult;

/* Boot, IF off; install kernel exception gates and DF task gate before Paging. */
InterruptResult interrupts_init_early(void);
/* Boot composition only, DPL3 int 0x80 gate; no L4 C dependency. */
InterruptResult interrupts_register_syscall(VirtAddr entry_address);
/* Boot; PIC masked, add IRQ0/IRQ1 handlers; no sti. */
InterruptResult interrupts_init_devices(void);
/* Boot once all required handlers and Core ready; unmask intended lines and enable IF. */
InterruptResult interrupts_start(void);
/* Stub boundary, normalize IRQ/exception, EOI before scheduling, no blocking. */
void interrupt_dispatch(InterruptFrame *frame);

#endif
