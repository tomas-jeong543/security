#include "serial.h"
#include "port_io.h"
#include "cpu.h"
#include <stdbool.h>

#define UART_THR          0x3F8u
#define UART_DLL          0x3F8u
#define UART_IER          0x3F9u
#define UART_DLM          0x3F9u
#define UART_FCR          0x3FAu
#define UART_LCR          0x3FBu
#define UART_MCR          0x3FCu
#define UART_LSR          0x3FDu
#define UART_SCR          0x3FFu

#define UART_LCR_8N1      0x03u
#define UART_LCR_DLAB     0x80u
#define UART_DIVISOR_LOW  0x01u
#define UART_DIVISOR_HIGH 0x00u
#define UART_LSR_THRE     0x20u
#define UART_POLL_LIMIT   100000u

static bool serial_ready = false;

static bool serial_probe(void)
{
    uint8_t save = inb(UART_SCR);

    outb(UART_SCR, 0x5A);
    bool check1 = (inb(UART_SCR) == 0x5A);

    outb(UART_SCR, 0xA5);
    bool check2 = (inb(UART_SCR) == 0xA5);

    /* Restore the original scratch value on every probe result. */
    outb(UART_SCR, save);

    return check1 && check2;
}

SerialResult serial_init(void)
{
    /* Boot-only: caller keeps IF disabled. */
    serial_ready = false;
    if (!serial_probe())
        return SERIAL_UNAVAILABLE;

    /* Clear DLAB before disabling UART interrupts. */
    outb(UART_LCR, UART_LCR_8N1);
    outb(UART_IER, 0);

    /* Set divisor for 115200 baud. */
    outb(UART_LCR, UART_LCR_DLAB);
    outb(UART_DLL, UART_DIVISOR_LOW);
    outb(UART_DLM, UART_DIVISOR_HIGH);

    outb(UART_LCR, UART_LCR_8N1);
    outb(UART_FCR, 0);
    outb(UART_MCR, 0x03u);

    serial_ready = true;
    return SERIAL_OK;
}

SerialResult serial_try_write(uint8_t byte)
{
    if (!serial_ready)
        return SERIAL_UNAVAILABLE;

    for (uint32_t i = 0; i < UART_POLL_LIMIT; i++) {
        IrqState state = cpu_irq_save_disable();

        /* Keep THRE check and THR write in the same IRQ scope. */
        if (inb(UART_LSR) & UART_LSR_THRE) {
            outb(UART_THR, byte);
            cpu_irq_restore(state);
            return SERIAL_OK;
        }

        cpu_irq_restore(state);
    }

    return SERIAL_TIMEOUT;
}
