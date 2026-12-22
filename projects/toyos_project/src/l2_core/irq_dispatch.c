#include "keyboard.h"
#include "l1_hal/pic.h"

void irq_dispatch(unsigned vector)
{
    switch (vector) {
    case 0x21:
        keyboard_handler();
        pic_eoi(1);
        break;
    }
}
