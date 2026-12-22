#ifndef HAL_CPU_H
#define HAL_CPU_H
void cpu_load_idt(const void *descriptor);
void cpu_irq_enable(void);
unsigned cpu_irq_save_disable(void);
void cpu_irq_restore(unsigned flags);
unsigned cpu_atomic_exchange(volatile unsigned *address, unsigned value);
unsigned cpu_read_cr2(void);
void cpu_reload_cr3(void);
#endif
