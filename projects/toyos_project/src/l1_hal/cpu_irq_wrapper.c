#include "cpu.h"

/* Private scalar cdecl boundary. C owns the structure-return ABI. */
extern uint32_t irq_save_disable_raw(void);
extern void irq_restore_raw(uint32_t was_enabled);

IrqState cpu_irq_save_disable(void)
{
    IrqState state;
    state.was_enabled = irq_save_disable_raw();
    return state;
}

void cpu_irq_restore(IrqState state)
{
    irq_restore_raw(state.was_enabled);
}
