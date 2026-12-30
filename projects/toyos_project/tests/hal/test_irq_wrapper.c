/* Test the actual C wrapper with scalar raw doubles; not a CPU IF test. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "l1_hal/cpu.h"

static uint32_t mock_if;
static unsigned saves, restores;

uint32_t irq_save_disable_raw(void)
{
    uint32_t prior = mock_if;
    mock_if = 0;
    ++saves;
    return prior;
}

void irq_restore_raw(uint32_t was_enabled)
{
    assert(was_enabled <= 1);
    mock_if = was_enabled;
    ++restores;
}

int main(void)
{
    IrqState off = cpu_irq_save_disable();
    assert(off.was_enabled == 0 && mock_if == 0);
    cpu_irq_restore(off);
    assert(mock_if == 0);

    mock_if = 1;
    IrqState outer = cpu_irq_save_disable();
    IrqState inner = cpu_irq_save_disable();
    assert(outer.was_enabled == 1 && inner.was_enabled == 0 && mock_if == 0);
    cpu_irq_restore(inner);
    assert(mock_if == 0);
    cpu_irq_restore(outer);
    assert(mock_if == 1);
    assert(saves == 3 && restores == 3);
    puts("PASS: IRQ C wrapper (mock raw boundary, 3 saves and 3 restores)");
    return 0;
}
