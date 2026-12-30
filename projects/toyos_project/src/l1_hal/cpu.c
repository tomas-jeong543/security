#include "cpu.h"

void cpu_load_idt(const void *descriptor)
{
    __asm__ volatile("lidt (%0)" :: "r"(descriptor) : "memory");
}
