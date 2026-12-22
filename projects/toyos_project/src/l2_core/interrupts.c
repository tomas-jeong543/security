#include "interrupts.h"
#include "l1_hal/cpu.h"
#include "l1_hal/pic.h"

struct __attribute__((packed)) idt_gate {
    unsigned short offset_low, selector;
    unsigned char zero, flags;
    unsigned short offset_high;
};
struct __attribute__((packed)) idtr {
    unsigned short limit;
    unsigned int base;
};
static struct idt_gate idt[256];
extern void keyboard_irq_stub(void);
_Static_assert(sizeof(struct idt_gate) == 8, "IDT gate");
_Static_assert(sizeof(struct idtr) == 6, "IDTR");

static void set_gate(unsigned vector, void (*handler)(void))
{
    unsigned address = (unsigned)handler;
    idt[vector] = (struct idt_gate){address & 0xffff, 0x08, 0, 0x8e, address >> 16};
}
void init_interrupts(void)
{
    struct idtr descriptor = {sizeof(idt) - 1, (unsigned)idt};
    set_gate(0x21, keyboard_irq_stub);
    cpu_load_idt(&descriptor);
    pic_init_keyboard_only();
}
void interrupts_enable(void) { cpu_irq_enable(); }
