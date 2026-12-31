/* HAL-DD-01/05: canonical public headers coexist; fixed API signatures. */
#include "l1_hal/cpu.h"
#include "l1_hal/port_io.h"
#include "l1_hal/pic.h"
#include "l1_hal/pit.h"
#include "l1_hal/serial.h"
#include "l1_hal/vga_hw.h"
#include "l1_hal/atomic.h"
#define TYPE(fn, ...) _Static_assert(__builtin_types_compatible_p(__typeof__(&fn), __VA_ARGS__), #fn " contract")
TYPE(pic_mask_irq, PicResult (*)(uint8_t));
TYPE(pic_unmask_irq, PicResult (*)(uint8_t));
TYPE(pic_accept_irq, PicResult (*)(uint8_t, bool *));
TYPE(pic_eoi, PicResult (*)(uint8_t));
TYPE(inb, uint8_t (*)(uint16_t));
TYPE(outb, void (*)(uint16_t, uint8_t));
TYPE(inw, uint16_t (*)(uint16_t));
TYPE(outw, void (*)(uint16_t, uint16_t));
TYPE(cpu_load_gdt, void (*)(const void *));
TYPE(cpu_load_idt, void (*)(const void *));
TYPE(cpu_load_tr, void (*)(uint16_t));
TYPE(cpu_load_segments, void (*)(uint16_t, uint16_t));
TYPE(cpu_irq_save_disable, IrqState (*)(void));
TYPE(cpu_irq_restore, void (*)(IrqState));
TYPE(cpu_read_cr3, PhysAddr (*)(void));
TYPE(cpu_set_cr3, void (*)(PhysAddr));
TYPE(cpu_invlpg, void (*)(VirtAddr));
TYPE(cpu_atomic_exchange, unsigned (*)(volatile unsigned *, unsigned));
