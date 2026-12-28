#include "context_switch.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

ContextResult context_build_user(VirtAddr kernel_stack_top, VirtAddr user_entry, VirtAddr user_stack, VirtAddr *saved_esp)
{
    (void)kernel_stack_top;
    (void)user_entry;
    (void)user_stack;
    (void)saved_esp;
    /* TODO(CONTEXT): context_build_user — NEW process, validated user entry/stack; synthesize correct CPL3 frame, IF/IOPL. */
    return CONTEXT_NOT_IMPLEMENTED;
}

void context_switch_kernel(Pcb *old, VirtAddr new_saved_esp, PhysAddr new_directory, VirtAddr new_stack_top)
{
    (void)old;
    (void)new_saved_esp;
    (void)new_directory;
    (void)new_stack_top;
    /* TODO(CONTEXT): context_switch_kernel — IF off; save old continuation via PCB-owner action (never an exposed field pointer), switch CR3/ESP0/ESP; exact frame/continuation ABI deferred to DD-C23. */
    __builtin_trap();
}

_Noreturn void context_enter_first(VirtAddr saved_esp, PhysAddr directory, VirtAddr stack_top)
{
    (void)saved_esp;
    (void)directory;
    (void)stack_top;
    /* TODO(CONTEXT): context_enter_first — Valid initial frame, no caller return. */
    __builtin_trap();
}

