/* The real C wrappers with scalar raw doubles; no privileged instructions. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "l1_hal/cpu.h"

static uint32_t raw_cr3, invalidated;
static unsigned reads, writes, invalidations;

uint32_t cpu_read_cr3_raw(void)
{
    ++reads;
    return raw_cr3;
}

void cpu_set_cr3_raw(uint32_t address)
{
    ++writes;
    raw_cr3 = address;
}

void cpu_invlpg_raw(uint32_t address)
{
    ++invalidations;
    invalidated = address;
}

int main(void)
{
    raw_cr3 = 0x00123018u; /* Base address plus PWT/PCD. */
    assert(cpu_read_cr3().value == 0x00123000u && reads == 1);
    cpu_set_cr3((PhysAddr){0x00234000u});
    assert(raw_cr3 == 0x00234000u && writes == 1);
    cpu_invlpg((VirtAddr){0x00400123u});
    assert(invalidated == 0x00400123u && invalidations == 1);
    puts("PASS: Paging C wrappers (CR3 mask, physical/linear scalar forwarding)");
    return 0;
}
