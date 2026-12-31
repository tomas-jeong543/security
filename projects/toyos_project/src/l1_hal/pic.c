#include "pic.h"
#include "port_io.h"
#include "cpu.h"
#include <stdbool.h>
#include <stddef.h>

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
    (void)pic_unmask_irq(1);
}

PicResult pic_accept_irq(uint8_t irq, bool *accepted)
{
    if (irq > 15 || accepted == NULL || irq == 2) {
        return PIC_INVALID_ARG;
    }
    if (irq != 7 && irq != 15) {
        *accepted = true;
        return PIC_OK;
    }

    IrqState state = cpu_irq_save_disable();
    uint8_t isr;
    uint16_t command_port;
    if (irq < 8) {
        command_port = PIC_MASTER_CMD;
        outb(command_port, 0x0B);
        isr = inb(command_port);
    } else {
        command_port = PIC_SLAVE_CMD;
        outb(command_port, 0x0B);
        isr = inb(command_port);
    }

    bool in_service = (isr & 0x80) != 0;
    outb(command_port, 0x0A);

    if (irq == 15 && !in_service) {
        outb(PIC_MASTER_CMD, 0x20);
    }

    if ((irq == 15 || irq == 7) && !in_service) {
        *accepted = false;
    } else {
        *accepted = true;
    }

    cpu_irq_restore(state);
    return PIC_OK;
}

PicResult pic_eoi(uint8_t irq)
{
    if (irq > 15 || irq == 2) {
        return PIC_INVALID_ARG;
    }
    if (irq > 7) {
        outb(PIC_SLAVE_CMD, 0x20);
    }
    outb(PIC_MASTER_CMD, 0x20);
    return PIC_OK;
}
