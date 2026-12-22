#ifndef VGA_HW_H
#define VGA_HW_H
void vga_hw_write(unsigned index, unsigned short cell);
unsigned short vga_hw_read(unsigned index);
void vga_hw_cursor(unsigned index);
#endif
