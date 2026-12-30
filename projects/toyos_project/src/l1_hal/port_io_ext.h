#ifndef TOYOS_SRC_L1_HAL_PORT_IO_EXT_H
#define TOYOS_SRC_L1_HAL_PORT_IO_EXT_H

#include <stdint.h>
#include <stddef.h>

/* v0.4 word I/O interface (implementation in port_io.asm). Word I/O for ATA PIO; existing inb/outb remain in port_io.h.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
/* Ring 0 I/O port word read; bounded. */
uint16_t inw(uint16_t port);
/* Ring 0 I/O port word write; bounded. */
void outw(uint16_t port, uint16_t value);

#endif
