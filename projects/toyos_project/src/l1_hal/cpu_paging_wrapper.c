#include "cpu.h"

/* Private scalar cdecl boundary; C owns typed address conversion. */
extern uint32_t cpu_read_cr3_raw(void);
extern void cpu_set_cr3_raw(uint32_t address);
extern void cpu_invlpg_raw(uint32_t address);

PhysAddr cpu_read_cr3(void)
{
    PhysAddr result;
    result.value = cpu_read_cr3_raw() & 0xFFFFF000u;
    return result;
}

void cpu_set_cr3(PhysAddr directory)
{
    cpu_set_cr3_raw(directory.value);
}

void cpu_invlpg(VirtAddr address)
{
    cpu_invlpg_raw(address.value);
}
