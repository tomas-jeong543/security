#include "pic.h"
#include "port_io.h"
#include "cpu.h"
#include <stdbool.h>

enum {
    PIC_MASTER_CMD = 0x20, PIC_MASTER_IMR = 0x21,
    PIC_SLAVE_CMD = 0xA0, PIC_SLAVE_IMR = 0xA1,
    PIC_ALL_MASKED = 0xFF, PIC_CASCADE_BIT = 0x04
};

static void pic_init_write(uint16_t port, uint8_t value)
{
    outb(port, value);
    outb(0x80, 0);
}

/* Boot precondition: IF=0. */
void pic_init_masked(void)
{
    pic_init_write(PIC_MASTER_IMR, PIC_ALL_MASKED);
    pic_init_write(PIC_SLAVE_IMR, PIC_ALL_MASKED);
    pic_init_write(PIC_MASTER_CMD, 0x11);
    pic_init_write(PIC_SLAVE_CMD, 0x11);
    pic_init_write(PIC_MASTER_IMR, 0x20);
    pic_init_write(PIC_SLAVE_IMR, 0x28);
    pic_init_write(PIC_MASTER_IMR, 0x04);
    pic_init_write(PIC_SLAVE_IMR, 0x02);
    pic_init_write(PIC_MASTER_IMR, 0x01);
    pic_init_write(PIC_SLAVE_IMR, 0x01);
    pic_init_write(PIC_MASTER_IMR, PIC_ALL_MASKED);
    pic_init_write(PIC_SLAVE_IMR, PIC_ALL_MASKED);
}

static PicResult update_mask(uint8_t irq, bool masked)
{
    if (irq > 15 || irq == 2)
        return PIC_INVALID_ARG;

    IrqState state = cpu_irq_save_disable();

    uint8_t master = inb(PIC_MASTER_IMR);
    uint8_t slave = inb(PIC_SLAVE_IMR);

    if (irq < 8) {
        uint8_t master_irq_bit = 0x1 << irq;
        if (masked) {
            master = master | master_irq_bit;
        } else {
            master = master & (~master_irq_bit);
        }
        outb(PIC_MASTER_IMR, master);
    } else {
        uint8_t slave_irq_bit = 0x1 << (irq - 8);
        if (masked) {
            slave = slave | slave_irq_bit;
        } else {
            slave = slave & (~slave_irq_bit);
        }
        outb(PIC_SLAVE_IMR, slave);

        if (slave == PIC_ALL_MASKED) {
            master = master | PIC_CASCADE_BIT;
        } else {
            master = master & (~PIC_CASCADE_BIT);
        }
        outb(PIC_MASTER_IMR, master);
    }

    cpu_irq_restore(state);
    return PIC_OK;
}

PicResult pic_mask_irq(uint8_t irq) { return update_mask(irq, true); }
PicResult pic_unmask_irq(uint8_t irq) { return update_mask(irq, false); }

uint16_t pic_read_mask(void)
{
    IrqState state = cpu_irq_save_disable();
    uint8_t master = inb(PIC_MASTER_IMR);
    uint8_t slave = inb(PIC_SLAVE_IMR);
    uint16_t master_and_slave = (slave << 8) | master;
    cpu_irq_restore(state);
    return master_and_slave;
}

void pic_init_keyboard_only(void)
{
    pic_init_masked();
    /* Temporary legacy path until mask implementation and TODO-03-2b. */
    outb(PIC_MASTER_IMR, 0xFD);
}

void pic_eoi(unsigned irq)
{
    if (irq >= 8)
        outb(PIC_SLAVE_CMD, 0x20);
    outb(PIC_MASTER_CMD, 0x20);
}
