#include "l2_core/console.h"
#include "l2_core/keyboard.h"
#include "l2_core/interrupts.h"
#include "shell.h"

void kernel_main(void)
{
    struct keyboard_event event;
    clear_screen();
    print_string("Kernel started\n");
    init_interrupts();
    print_string("KeyBoard IRQ ready\n");
    shell_init();
    interrupts_enable();

    for (;;) {
        if (!keyboard_poll(&event))
            continue;
        switch (event.kind) {
        case KEY_CHAR: shell_handle_char(event.ch); break;
        case KEY_LEFT: shell_move_cursor_left(); break;
        case KEY_RIGHT: shell_move_cursor_right(); break;
        }
    }
}
