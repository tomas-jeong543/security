/* Dedicated boot-test kernel. No test implementation is linked into os12.img. */
#include <stdint.h>
#include "common/values.h"
#include "l1_hal/cpu.h"
#include "l1_hal/cpu_control.h"
#include "l1_hal/port_io_ext.h"
#include "l1_hal/port_io.h"
#include "l1_hal/atomic.h"
#include "l1_hal/vga_hw.h"

extern void hal_unexpected_exception(void);
extern void hal_page_fault(void);
extern void hal_trigger_wp_fault(void);
extern volatile uint32_t hal_fault_count, hal_fault_error;
static _Noreturn void finish(unsigned code)
{
    /* Independent QEMU oracle: do not depend on the tested I/O implementation. */
    __asm__ volatile("outl %0, %1" :: "a"(code), "Nd"((uint16_t)0xF4));
    for (;;) __asm__ volatile("cli; hlt");
}
#define CHECK(condition, code) do { if (!(condition)) finish(code); } while (0)
typedef struct __attribute__((packed)) { uint16_t limit; uint32_t base; } TablePtr;
typedef struct __attribute__((packed)) {
    uint16_t low, selector; uint8_t zero, attr; uint16_t high;
} Gate;
_Static_assert(sizeof(TablePtr) == 6, "descriptor pointer size");
_Static_assert(sizeof(Gate) == 8, "gate size");
static Gate idt[256];
static uint64_t gdt[5] __attribute__((aligned(8)));
static uint32_t tss[26], df_tss[26];
static uint8_t df_stack[4096] __attribute__((aligned(16)));
static uint32_t directory[1024] __attribute__((aligned(4096)));
static uint32_t addr(const void *p) { return (uint32_t)(uintptr_t)p; }
static uint64_t tss_desc(uint32_t base)
{
    return 103u | ((uint64_t)(base & 0xFFFFFFu) << 16)
           | ((uint64_t)0x89 << 40) | ((uint64_t)(base >> 24) << 56);
}
static void gate(unsigned vector, void (*entry)(void))
{
    uint32_t p = (uint32_t)(uintptr_t)entry;
    idt[vector] = (Gate){(uint16_t)p, 8, 0, 0x8E, (uint16_t)(p >> 16)};
}
static void setup_tables(void)
{
    /* Test-owned flat GDT, TSS and fail-stop IDT, not production Descriptor Manager. */
    gdt[1] = 0x00CF9A000000FFFFULL;
    gdt[2] = 0x00CF92000000FFFFULL;
    tss[2] = 0x10; tss[25] = 104u << 16;
    df_tss[7] = addr(directory);
    df_tss[8] = (uint32_t)(uintptr_t)hal_unexpected_exception;
    df_tss[9] = 2;
    df_tss[14] = addr(df_stack + sizeof df_stack);
    df_tss[18] = 0x10; df_tss[19] = 8; df_tss[20] = 0x10;
    df_tss[21] = 0x10; df_tss[22] = 0x10; df_tss[23] = 0x10;
    df_tss[25] = 104u << 16;
    gdt[3] = tss_desc(addr(tss));
    gdt[4] = tss_desc(addr(df_tss));
    TablePtr gdtr = {sizeof gdt - 1, addr(gdt)}, observed;
    cpu_load_gdt(&gdtr);
    cpu_load_segments(8, 0x10);
    __asm__ volatile("sgdt %0" : "=m"(observed));
    CHECK(observed.limit == gdtr.limit && observed.base == gdtr.base, 0x21);
    uint16_t cs, ds, ss, es, fs, gs;
    __asm__ volatile("mov %%cs,%0; mov %%ds,%1; mov %%ss,%2" : "=r"(cs),"=r"(ds),"=r"(ss));
    __asm__ volatile("mov %%es,%0; mov %%fs,%1; mov %%gs,%2" : "=r"(es),"=r"(fs),"=r"(gs));
    CHECK(cs == 8 && ds == 0x10 && ss == 0x10 && es == 0x10 && fs == 0x10 && gs == 0x10, 0x21);
    cpu_load_tr(0x18);
    uint16_t tr; __asm__ volatile("str %0" : "=r"(tr));
    CHECK(tr == 0x18, 0x21);

    for (unsigned i = 0; i < 256; ++i) gate(i, hal_unexpected_exception);
    gate(14, hal_page_fault);
    idt[8] = (Gate){0, 0x20, 0, 0x85, 0}; /* DF task gate */
    TablePtr idtr = {sizeof idt - 1, addr(idt)};
    cpu_load_idt(&idtr);
    __asm__ volatile("sidt %0" : "=m"(observed));
    CHECK(observed.limit == idtr.limit && observed.base == idtr.base, 0x21);
}

_Noreturn void kernel_main(const void *boot_info)
{
    (void)boot_info;
    setup_tables();
    finish(0x10);
}
