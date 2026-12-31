#include "keyboard.h"
#include "l1_hal/pic.h"

void irq_dispatch(unsigned vector)
{
    switch (vector) {
    case 0x21: {
        bool accepted = false;

        if (pic_accept_irq(1, &accepted) != PIC_OK)
            return;
        if (!accepted)
            return;

        keyboard_handler();
        (void)pic_eoi(1);
        break;
    }
    }
}
