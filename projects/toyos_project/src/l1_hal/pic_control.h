#ifndef TOYOS_SRC_L1_HAL_PIC_CONTROL_H
#define TOYOS_SRC_L1_HAL_PIC_CONTROL_H

#include <stdint.h>
#include <stddef.h>

/* v0.4 interface candidate (not a runtime implementation). 8259 PIC mechanism, not interrupt policy.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
/* Remap to 0x20/0x28, all lines masked until Core enables them. */
void pic_init_masked(void);
/* Caller verifies line 0..15; serialize mask read/modify/write. */
void pic_mask_irq(uint8_t irq);
/* Caller verifies line and cascade readiness; IF state unchanged. */
void pic_unmask_irq(uint8_t irq);
/* Return mask snapshot, caller protects related updates. */
uint16_t pic_read_mask(void);

#endif
