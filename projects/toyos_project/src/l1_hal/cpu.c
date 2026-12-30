#include "cpu.h"

void cpu_load_idt(const void *descriptor)
{
    __asm__ volatile("lidt (%0)" :: "r"(descriptor) : "memory");
}
unsigned cpu_atomic_exchange(volatile unsigned *address, unsigned value)
{
    return __atomic_exchange_n(address, value, __ATOMIC_ACQ_REL);
}
