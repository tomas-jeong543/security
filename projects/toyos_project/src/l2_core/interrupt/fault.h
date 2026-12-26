#ifndef TOYOS_SRC_L2_CORE_INTERRUPT_FAULT_H
#define TOYOS_SRC_L2_CORE_INTERRUPT_FAULT_H

#include <stdint.h>
#include <stddef.h>
#include "l2_core/core_types.h"

/* v0.4 interface candidate (not a runtime implementation). Exception classification/diagnostic; user termination vs kernel fail-stop.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
/* Exception; user fault terminates only current process and switches off-stack; kernel fault panic. */
void fault_dispatch(InterruptFrame *frame);
/* Dedicated task gate/stack, no heap/lock/FS. */
_Noreturn void fault_double_fault(void);

#endif
