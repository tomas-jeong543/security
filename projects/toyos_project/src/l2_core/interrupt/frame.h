#ifndef TOYOS_INTERRUPT_FRAME_H
#define TOYOS_INTERRUPT_FRAME_H
#include "l2_core/core_types.h"

/* DD-INT §5.2: the CPU owns the optional CPL3 tail; it is not part of sizeof. */
struct InterruptFrame {
    uint32_t gs, fs, es, ds;
    uint32_t edi, esi, ebp, esp_saved, ebx, edx, ecx, eax;
    uint32_t vector, error_code;
    uint32_t eip, cs, eflags;
};
#define FRAME_OFFSET(field, n) _Static_assert(offsetof(InterruptFrame, field) == (n), #field)
FRAME_OFFSET(gs,0); FRAME_OFFSET(fs,4); FRAME_OFFSET(es,8); FRAME_OFFSET(ds,12);
FRAME_OFFSET(edi,16); FRAME_OFFSET(esi,20); FRAME_OFFSET(ebp,24); FRAME_OFFSET(esp_saved,28);
FRAME_OFFSET(ebx,32); FRAME_OFFSET(edx,36); FRAME_OFFSET(ecx,40); FRAME_OFFSET(eax,44);
FRAME_OFFSET(vector,48); FRAME_OFFSET(error_code,52); FRAME_OFFSET(eip,56);
FRAME_OFFSET(cs,60); FRAME_OFFSET(eflags,64);
#undef FRAME_OFFSET
_Static_assert(sizeof(InterruptFrame) == 68, "Ring0 frame size");
#endif
