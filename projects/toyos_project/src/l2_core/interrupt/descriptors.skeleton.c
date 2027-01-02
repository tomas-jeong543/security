#include "descriptors.h"
#include "l1_hal/cpu.h"

enum {
    GDT_ENTRY_BYTES = 8,
    GDT_ENTRY_COUNT = 7,
    GDT_FLAT_LIMIT = 0xFFFFF,
    GDT_FLAT_FLAGS = 0xC,
    GDT_TSS_LIMIT = 103,
    GDT_KERNEL_CODE = 0x08,
    GDT_KERNEL_DATA = 0x10,
    GDT_NORMAL_TSS = 0x28
};

typedef uint8_t GdtEntry[GDT_ENTRY_BYTES];
typedef struct __attribute__((packed)) {
    uint16_t limit;
    uint32_t base;
} Gdtr;

static GdtEntry gdt[GDT_ENTRY_COUNT] __attribute__((aligned(8)));
static Gdtr gdtr;

_Static_assert(sizeof(GdtEntry) == 8, "GDT entry ABI");
_Static_assert(sizeof(gdt) - 1 == 55, "GDT limit");
_Static_assert(sizeof(Gdtr) == 6, "GDTR ABI");
_Static_assert(offsetof(Gdtr, base) == 2, "GDTR base offset");

/* TODO-04-1a: Encode one GDT descriptor. Inputs are validated by callers. */
static inline void encode_descriptor(uint8_t out[8], uint32_t base,
                                     uint32_t limit, uint8_t access, uint8_t flags)
{
    out[0] = limit & 0xff;
    out[1] = (limit >> 8) & 0xff;
    out[2] = base & 0xff;
    out[3] = (base >> 8) & 0xff;
    out[4] = (base >> 16) & 0xff;
    out[5] = access;
    out[6] = ((flags & 0x0f) << 4) | ((limit >> 16) & 0x0f);
    out[7] = base >> 24;
}

/* TODO-04-1b will supply validated addresses of the two initialized TSSs. */
static inline void build_gdt(uint32_t normal_tss_base, uint32_t df_tss_base)
{
    encode_descriptor(gdt[0], 0, 0, 0, 0);
    encode_descriptor(gdt[1], 0, GDT_FLAT_LIMIT, 0x9A, GDT_FLAT_FLAGS);
    encode_descriptor(gdt[2], 0, GDT_FLAT_LIMIT, 0x92, GDT_FLAT_FLAGS);
    encode_descriptor(gdt[3], 0, GDT_FLAT_LIMIT, 0xFA, GDT_FLAT_FLAGS);
    encode_descriptor(gdt[4], 0, GDT_FLAT_LIMIT, 0xF2, GDT_FLAT_FLAGS);
    encode_descriptor(gdt[5], normal_tss_base, GDT_TSS_LIMIT, 0x89, 0);
    encode_descriptor(gdt[6], df_tss_base, GDT_TSS_LIMIT, 0x89, 0);
}

/* Call once, only after both TSSs and GDT are valid, IF=0 and PG=0. */
static inline void install_gdt(void)
{
    gdtr.limit = (uint16_t)(sizeof(gdt) - 1);
    gdtr.base = (uint32_t)(uintptr_t)gdt;
    cpu_load_gdt(&gdtr);
    cpu_load_segments(GDT_KERNEL_CODE, GDT_KERNEL_DATA);
    cpu_load_tr(GDT_NORMAL_TSS);
}

#ifdef TOYOS_INTERRUPT_TEST
void ie_test_encode_descriptor(uint8_t out[8], uint32_t base, uint32_t limit,
                               uint8_t access, uint8_t flags)
{
    encode_descriptor(out,base,limit,access,flags);
}
#endif

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

DescriptorResult descriptors_init(VirtAddr initial_stack, VirtAddr df_stack)
{
    (void)initial_stack;
    (void)df_stack;
    /* TODO-04-1b: validate boot state and stacks, initialize both TSSs,
     * then build_gdt(), install_gdt() and publish readiness.
     * Never load a table referring to uninitialized TSSs. */
    return DESCRIPTOR_NOT_IMPLEMENTED;
}

DescriptorResult descriptors_bind_df_directory(PhysAddr directory)
{
    (void)directory;
    /* TODO(DESCRIPTOR): descriptors_bind_df_directory — Boot before paging; install verified kernel directory in emergency TSS. */
    return DESCRIPTOR_NOT_IMPLEMENTED;
}



bool descriptors_is_ready(void)
{
    return false; /* Fail closed until the real manager publishes ready. */
}
