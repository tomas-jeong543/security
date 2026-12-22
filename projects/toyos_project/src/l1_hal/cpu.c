#include "cpu.h"

void cpu_load_idt(const void *descriptor)
{
    __asm__ volatile("lidt (%0)" :: "r"(descriptor) : "memory");
}
void cpu_irq_enable(void) { __asm__ volatile("sti" ::: "memory"); }
unsigned cpu_irq_save_disable(void)
{
    unsigned flags;
    __asm__ volatile("pushfl; popl %0; cli" : "=r"(flags) :: "memory");
    return flags;
}
void cpu_irq_restore(unsigned flags)
{
    if (flags & 0x200)
        __asm__ volatile("sti" ::: "memory");
    else
        __asm__ volatile("cli" ::: "memory");
}
unsigned cpu_atomic_exchange(volatile unsigned *address, unsigned value)
{
    return __atomic_exchange_n(address, value, __ATOMIC_ACQ_REL);
}
unsigned cpu_read_cr2(void)
{
    unsigned value;
    __asm__ volatile("mov %%cr2, %0" : "=r"(value));
    return value;
}
void cpu_reload_cr3(void)
{
    unsigned value;
    __asm__ volatile("mov %%cr3, %0; mov %0, %%cr3" : "=&r"(value) :: "memory");
}
