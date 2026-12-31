#ifndef HAL_CPU_H
#define HAL_CPU_H
#include <stdint.h>
#include "common/values.h"

typedef struct {
    uint32_t was_enabled;
} IrqState;

/* IRQ control; restore only the saved IF state. */
void cpu_irq_enable(void);
void cpu_irq_disable(void);
IrqState cpu_irq_save_disable(void);
void cpu_irq_restore(IrqState state);

/* Ring0 descriptor application. L2 owns the runtime tables. */
void cpu_load_gdt(const void *descriptor);
void cpu_load_idt(const void *descriptor);
void cpu_load_tr(uint16_t selector);
void cpu_load_segments(uint16_t code, uint16_t data);

/* Typed paging primitives. L2 owns mappings and synchronization. */
uint32_t cpu_read_cr0(void);
unsigned cpu_read_cr2(void);
PhysAddr cpu_read_cr3(void);
void cpu_set_cr3(PhysAddr directory);
void cpu_reload_cr3(void);
void cpu_enable_paging_wp(void);
void cpu_invlpg(VirtAddr address);

/* Atomic exchange and execution control. */
unsigned cpu_atomic_exchange(volatile unsigned *address, unsigned value);
/* IF initially off: STI/HLT avoids a lost IRQ wakeup. */
void cpu_idle_wait(void);
_Noreturn void cpu_halt_forever(void);
#endif
