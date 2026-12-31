#ifndef HAL_PIC_H
#define HAL_PIC_H
#include <stdint.h>
#include <stdbool.h>
typedef enum {
    PIC_OK = 0,
    PIC_INVALID_ARG = -1,
    PIC_NOT_IMPLEMENTED = -127
} PicResult;
void pic_init_masked(void);
PicResult pic_mask_irq(uint8_t irq);
PicResult pic_unmask_irq(uint8_t irq);
uint16_t pic_read_mask(void);
PicResult pic_accept_irq(uint8_t irq, bool *accepted);
PicResult pic_eoi(uint8_t irq);
/* Compatibility initialization used by the current keyboard-only kernel. */
void pic_init_keyboard_only(void);
#endif
