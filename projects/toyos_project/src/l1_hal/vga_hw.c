#include "vga_hw.h"
#include "port_io.h"

static volatile unsigned short *const cells = (volatile unsigned short *)0xB8000;

void vga_hw_write(unsigned index, unsigned short cell) { cells[index] = cell; }
unsigned short vga_hw_read(unsigned index) { return cells[index]; }
void vga_hw_cursor(unsigned index)
{
    outb(0x3D4, 0x0F);
    outb(0x3D5, index & 0xFF);
    outb(0x3D4, 0x0E);
    outb(0x3D5, (index >> 8) & 0xFF);
}
