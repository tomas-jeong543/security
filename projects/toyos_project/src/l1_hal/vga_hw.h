#ifndef VGA_HW_H
#define VGA_HW_H
/* VGA 80x25 text mode; caller validates index 0..1999 and serializes
 * compound cell/cursor operations. After paging, 0xB8000 must remain mapped
 * supervisor read/write to VGA physical memory. Cell = attribute:8 | character:8. */
void vga_hw_write(unsigned index, unsigned short cell);
unsigned short vga_hw_read(unsigned index);
void vga_hw_cursor(unsigned index);
#endif
