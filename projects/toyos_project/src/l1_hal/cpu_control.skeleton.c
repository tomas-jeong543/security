#include "cpu_control.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

void cpu_load_gdt(const void *descriptor)
{
    (void)descriptor;
    /* TODO(DIRECT): cpu_load_gdt — Borrow validated descriptor through return; referenced GDT remains live until replaced. */
    __builtin_trap();
}

void cpu_load_tr(uint16_t selector)
{
    (void)selector;
    /* TODO(DIRECT): cpu_load_tr — Valid TSS descriptor, Boot only, IF disabled. */
    __builtin_trap();
}

void cpu_load_segments(uint16_t code, uint16_t data)
{
    (void)code;
    (void)data;
    /* TODO(DIRECT): cpu_load_segments — Reload runtime selectors with safe far transfer; Boot only. */
    __builtin_trap();
}

void cpu_idle_wait(void)
{
    /* TODO(DIRECT): cpu_idle_wait — IF initially off; atomically allow IRQ and HLT without lost wakeup. */
    __builtin_trap();
}

_Noreturn void cpu_halt_forever(void)
{
    /* TODO(DIRECT): cpu_halt_forever — Disable interrupts and halt; panic/boot safe. */
    __builtin_trap();
}

void cpu_set_tss_esp0(VirtAddr stack_top)
{
    (void)stack_top;
    /* TODO(DIRECT): cpu_set_tss_esp0 — Installed runtime TSS, validated stack; IF off during switch. */
    __builtin_trap();
}

