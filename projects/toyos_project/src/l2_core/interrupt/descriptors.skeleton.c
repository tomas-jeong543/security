#include "descriptors.h"
#include "entry.h"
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

/* TODO-04-1b: apply only after both TSSs and all GDT entries are valid. */
static DescriptorResult install_gdt(void)
{
    gdtr.base = (uint32_t)(uintptr_t)gdt;
    gdtr.limit = (uint16_t)(sizeof(gdt) - 1);
    cpu_load_gdt(&gdtr);
    cpu_load_segments(GDT_KERNEL_CODE, GDT_KERNEL_DATA);
    cpu_load_tr(GDT_NORMAL_TSS);
    return DESCRIPTOR_OK;
}

#ifdef TOYOS_INTERRUPT_TEST
void ie_test_encode_descriptor(uint8_t out[8], uint32_t base, uint32_t limit,
                               uint8_t access, uint8_t flags)
{
    encode_descriptor(out,base,limit,access,flags);
}
#endif

/* Intel 32-bit TSS: each segment selector has a reserved upper half. */
typedef struct __attribute__((packed)) {
    uint16_t backlink, reserved0;
    uint32_t esp0;
    uint16_t ss0, reserved1;
    uint32_t esp1;
    uint16_t ss1, reserved2;
    uint32_t esp2;
    uint16_t ss2, reserved3;
    uint32_t cr3, eip, eflags;
    uint32_t eax, ecx, edx, ebx, esp, ebp, esi, edi;
    uint16_t es, reserved4, cs, reserved5, ss, reserved6;
    uint16_t ds, reserved7, fs, reserved8, gs, reserved9;
    uint16_t ldt, reserved10, trap, iomap_base;
} Tss32;

_Static_assert(sizeof(Tss32) == 104, "TSS ABI");
_Static_assert(offsetof(Tss32, esp0) == 4, "TSS esp0");
_Static_assert(offsetof(Tss32, cr3) == 28, "TSS cr3");
_Static_assert(offsetof(Tss32, eip) == 32, "TSS eip");
_Static_assert(offsetof(Tss32, esp) == 56, "TSS esp");
_Static_assert(offsetof(Tss32, cs) == 76, "TSS cs");
_Static_assert(offsetof(Tss32, iomap_base) == 102, "TSS I/O map");

static Tss32 normal_tss __attribute__((aligned(4)));
static Tss32 df_tss __attribute__((aligned(4)));
static bool ready, df_directory_bound;

enum {
    PAGE_BYTES = 4096, STACK_BYTES = 16384,
    INITIAL_STACK_TOP = 0x90000,
    DF_RESERVED_START = 0x300000, DF_RESERVED_END = 0x400000
};

static bool boot_state_ok(void)
{
    IrqState saved = cpu_irq_save_disable();
    bool ok = !saved.was_enabled && !(cpu_read_cr0() & 0x80000000u);
    cpu_irq_restore(saved);
    return ok;
}

/* DD interval validation; exact production DF linker reservation is still
 * pending. Include the guard in the range; fixture may use 0x3f0000. */
static bool stacks_valid(VirtAddr initial, VirtAddr df)
{
    const uint32_t span = STACK_BYTES + PAGE_BYTES;
    if (initial.value != INITIAL_STACK_TOP ||
        (df.value & (PAGE_BYTES - 1u)) || df.value < span)
        return false;
    return df.value - span >= DF_RESERVED_START &&
           df.value <= DF_RESERVED_END &&
           df.value - span >= initial.value;
}

/* Clear reserved fields without a hosted libc dependency. */
static void clear_tss(Tss32 *tss)
{
    uint8_t *bytes = (uint8_t *)tss;
    for (size_t i = 0; i < sizeof(*tss); ++i)
        bytes[i] = 0;
}

/* TODO-04-1b: initialize both TSSs before building/applying the GDT. */
static DescriptorResult initialize_tss(VirtAddr initial_stack, VirtAddr df_stack)
{
    clear_tss(&normal_tss);
    clear_tss(&df_tss);

    // TODO 1: Set normal TSS ring-0 stack and I/O map boundary.
    normal_tss.esp0 = initial_stack.value;
    normal_tss.ss0 = GDT_KERNEL_DATA;
    normal_tss.iomap_base = (uint16_t)sizeof(Tss32);

    // TODO 2: Set DF TSS execution context (CR3, EIP, EFLAGS, ESP).
    df_tss.cr3 = cpu_read_cr3().value;
    df_tss.eip = (uint32_t)(uintptr_t)interrupt_double_fault_entry;
    df_tss.eflags = 0x2u;
    df_tss.esp = df_stack.value;

    // TODO 3: Set DF TSS segment selectors and I/O map boundary.
    df_tss.cs = GDT_KERNEL_CODE;
    df_tss.ss = GDT_KERNEL_DATA;
    df_tss.ds = GDT_KERNEL_DATA;
    df_tss.es = GDT_KERNEL_DATA;
    df_tss.fs = GDT_KERNEL_DATA;
    df_tss.gs = GDT_KERNEL_DATA;
    df_tss.iomap_base = (uint16_t)sizeof(Tss32);

    // TODO 4: Return DESCRIPTOR_OK only when both TSSs are initialized.
    return DESCRIPTOR_OK;
}

#ifdef TOYOS_INTERRUPT_TEST
/* Isolate the completed TSS stage without loading GDTR/TR or exposing internals. */
DescriptorResult ie_test_initialize_tss(VirtAddr initial_stack, VirtAddr df_stack,
                                        uint8_t normal[104], uint8_t df[104])
{
    DescriptorResult result = initialize_tss(initial_stack, df_stack);
    if (result == DESCRIPTOR_OK) {
        for (size_t i = 0; i < sizeof(Tss32); ++i) {
            normal[i] = ((const uint8_t *)&normal_tss)[i];
            df[i] = ((const uint8_t *)&df_tss)[i];
        }
    }
    return result;
}
#endif

DescriptorResult descriptors_init(VirtAddr initial_stack, VirtAddr df_stack)
{
    if (ready || !boot_state_ok())
        return DESCRIPTOR_BAD_STATE;
    if (!stacks_valid(initial_stack, df_stack))
        return DESCRIPTOR_INVALID_ARG;

    DescriptorResult result = initialize_tss(initial_stack, df_stack);
    if (result != DESCRIPTOR_OK)
        return result;

    build_gdt((uint32_t)(uintptr_t)&normal_tss,
              (uint32_t)(uintptr_t)&df_tss);
    result = install_gdt();
    if (result != DESCRIPTOR_OK)
        return result;

    ready = true;
    return DESCRIPTOR_OK;
}

DescriptorResult descriptors_bind_df_directory(PhysAddr directory)
{
    if (!ready)
        return DESCRIPTOR_NOT_READY;
    if (!boot_state_ok())
        return DESCRIPTOR_BAD_STATE;
    if (!directory.value || (directory.value & (PAGE_BYTES - 1u)))
        return DESCRIPTOR_INVALID_ARG;
    /* Actual PD ownership/mapping checks belong to Paging. */
    df_tss.cr3 = directory.value;
    df_directory_bound = true;
    return DESCRIPTOR_OK;
}

bool descriptors_is_ready(void)
{
    return ready;
}
