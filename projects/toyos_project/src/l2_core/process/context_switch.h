#ifndef TOYOS_SRC_L2_CORE_PROCESS_CONTEXT_SWITCH_H
#define TOYOS_SRC_L2_CORE_PROCESS_CONTEXT_SWITCH_H

#include <stdint.h>
#include <stddef.h>
#include "common/values.h"
#include "l2_core/core_types.h"

/* v0.4 interface candidate (not a runtime implementation). Software context switch mechanism, no policy; C/NASM frame byte layout requires DD-C23 review.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    CONTEXT_OK = 0,
    CONTEXT_INVALID_ARG = -1,
    CONTEXT_BAD_FRAME = -2,
    CONTEXT_NOT_IMPLEMENTED = -127
} ContextResult;

/* NEW process, validated user entry/stack; synthesize correct CPL3 frame, IF/IOPL. */
ContextResult context_build_user(VirtAddr kernel_stack_top, VirtAddr user_entry, VirtAddr user_stack, VirtAddr *saved_esp);
/* IF off; save old continuation via PCB-owner action (never an exposed field pointer), switch CR3/ESP0/ESP; exact frame/continuation ABI deferred to DD-C23. */
void context_switch_kernel(Pcb *old, VirtAddr new_saved_esp, PhysAddr new_directory, VirtAddr new_stack_top);
/* Valid initial frame, no caller return. */
_Noreturn void context_enter_first(VirtAddr saved_esp, PhysAddr directory, VirtAddr stack_top);

#endif
