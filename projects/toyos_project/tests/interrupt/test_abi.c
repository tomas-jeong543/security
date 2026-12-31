#include "l2_core/interrupt/frame.h"
#include "l2_core/interrupt/entry.h"
#include "l2_core/interrupt/descriptors.h"
#include "l2_core/interrupt/interrupt_control.h"
#include "l2_core/interrupt/timer.h"
#include "l2_core/interrupt/fault.h"
#include "l2_core/console/log.h"
#include "l1_hal/cpu.h"
#include "l1_hal/pic.h"
#include "l1_hal/pit.h"
#include "l2_core/interrupts.h"
#define SIG(fn, type) _Static_assert(__builtin_types_compatible_p(__typeof__(&fn), type), #fn)
SIG(descriptors_is_ready, bool (*)(void));
SIG(descriptors_init, DescriptorResult (*)(VirtAddr,VirtAddr));
SIG(descriptors_bind_df_directory, DescriptorResult (*)(PhysAddr));
SIG(interrupts_init_early, InterruptResult (*)(void));
SIG(interrupts_init_devices, InterruptResult (*)(void));
SIG(interrupts_start, InterruptResult (*)(void));
SIG(interrupts_register_syscall, InterruptResult (*)(VirtAddr));
SIG(interrupt_dispatch, void (*)(InterruptFrame *));
SIG(timer_init, TimerResult (*)(void));
SIG(timer_irq, void (*)(void));
SIG(timer_get_ticks, TickCount (*)(void));
SIG(fault_dispatch, void (*)(InterruptFrame *));
SIG(log_emergency, void (*)(const char *,ByteCount));
_Static_assert(sizeof(void *)==4,"32-bit ABI");
_Static_assert(sizeof(interrupt_entry_table)==48*4,"entry table");
