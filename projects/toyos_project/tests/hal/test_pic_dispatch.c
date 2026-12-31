/* Legacy IRQ1 dispatch: isolate L2 ordering from the separately tested PIC HAL. */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "l1_hal/pic.h"
#include "l2_core/keyboard.h"

extern void irq_dispatch(unsigned vector);
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x); exit(1); } } while (0)
static unsigned phase;
static PicResult accept_result;
static bool accept_value;

PicResult pic_accept_irq(uint8_t irq, bool *accepted)
{
    CHECK(phase == 0 && irq == 1 && accepted != NULL);
    phase = 1;
    if (accept_result == PIC_OK)
        *accepted = accept_value;
    return accept_result;
}
void keyboard_handler(void)
{
    CHECK(phase == 1);
    phase = 2;
}
PicResult pic_eoi(uint8_t irq)
{
    CHECK(phase == 2 && irq == 1);
    phase = 3;
    return PIC_OK;
}
int main(void)
{
    phase = 0; accept_result = PIC_OK; accept_value = true;
    irq_dispatch(0x21); CHECK(phase == 3);
    puts("PASS IRQ1 accept -> handler -> EOI");

    phase = 0; accept_value = false;
    irq_dispatch(0x21); CHECK(phase == 1);
    puts("PASS IRQ1 rejected: no handler or EOI");

    phase = 0; accept_result = PIC_INVALID_ARG;
    irq_dispatch(0x21); CHECK(phase == 1);
    puts("PASS IRQ1 accept error: no handler or EOI");

    phase = 0;
    irq_dispatch(0x20); CHECK(phase == 0);
    puts("PASS non-keyboard vector ignored by legacy dispatcher");
    return 0;
}
