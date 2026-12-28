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

uint32_t cpu_read_cr0(void)
{
    /* TODO(DIRECT): cpu_read_cr0 — Read CR0, nonblocking. */
    __builtin_trap();
}

PhysAddr cpu_read_cr3(void)
{
    /* TODO(DIRECT): cpu_read_cr3 — Read active directory physical address, nonblocking. */
    __builtin_trap();
}

void cpu_set_cr3(PhysAddr physical_directory)
{
    (void)physical_directory;
    /* TODO(DIRECT): cpu_set_cr3 — Valid aligned directory, IF off at switch; flushes nonglobal TLB. */
    __builtin_trap();
}

void cpu_enable_paging_wp(void)
{
    /* TODO(DIRECT): cpu_enable_paging_wp — Valid CR3/IDT, enable PG and WP; supervisor RO becomes enforced. */
    __builtin_trap();
}

void cpu_invlpg(VirtAddr linear_address)
{
    (void)linear_address;
    /* TODO(DIRECT): cpu_invlpg — Invalidate current address translation only; caller owns mapping synchronization. */
    __builtin_trap();
}

void cpu_irq_disable(void)
{
    /* TODO(DIRECT): cpu_irq_disable — Clear IF; prefer legacy save/restore for temporary scopes. */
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

