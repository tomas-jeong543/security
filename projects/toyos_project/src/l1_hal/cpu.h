#ifndef HAL_CPU_H
#define HAL_CPU_H
#include <stdint.h>

typedef struct {
    uint32_t was_enabled;
} IrqState;

void cpu_load_idt(const void *descriptor);
void cpu_irq_enable(void);
void cpu_irq_disable(void);
IrqState cpu_irq_save_disable(void);
void cpu_irq_restore(IrqState state);
unsigned cpu_atomic_exchange(volatile unsigned *address, unsigned value);
unsigned cpu_read_cr2(void);
void cpu_reload_cr3(void);
#endif
