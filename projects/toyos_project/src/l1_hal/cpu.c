#include "cpu.h"

void cpu_load_idt(const void *descriptor)
{
    __asm__ volatile("lidt (%0)" :: "r"(descriptor) : "memory");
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
