#ifndef TOYOS_SRC_L1_HAL_CPU_CONTROL_H
#define TOYOS_SRC_L1_HAL_CPU_CONTROL_H

#include <stdint.h>
#include <stddef.h>
#include "common/values.h"

/* v0.4 interface candidate (not a runtime implementation). CPU privileged primitives and descriptor loading. Ring 0 only; no scheduling policy.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
/* Borrow validated descriptor through return; referenced GDT remains live until replaced. */
void cpu_load_gdt(const void *descriptor);
/* Valid TSS descriptor, Boot only, IF disabled. */
void cpu_load_tr(uint16_t selector);
/* Reload runtime selectors with safe far transfer; Boot only. */
void cpu_load_segments(uint16_t code, uint16_t data);
/* Read CR0, nonblocking. */
uint32_t cpu_read_cr0(void);
/* Read active directory physical address, nonblocking. */
PhysAddr cpu_read_cr3(void);
/* Valid aligned directory, IF off at switch; flushes nonglobal TLB. */
void cpu_set_cr3(PhysAddr physical_directory);
/* Valid CR3/IDT, enable PG and WP; supervisor RO becomes enforced. */
void cpu_enable_paging_wp(void);
/* Invalidate current address translation only; caller owns mapping synchronization. */
void cpu_invlpg(VirtAddr linear_address);
/* Clear IF; prefer legacy save/restore for temporary scopes. */
void cpu_irq_disable(void);
/* IF initially off; atomically allow IRQ and HLT without lost wakeup. */
void cpu_idle_wait(void);
/* Disable interrupts and halt; panic/boot safe. */
_Noreturn void cpu_halt_forever(void);
/* Installed runtime TSS, validated stack; IF off during switch. */
void cpu_set_tss_esp0(VirtAddr stack_top);

#endif
