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
extern unsigned hal_check_abi(void);
extern volatile uint32_t hal_fault_count, hal_fault_error;
static void mark(uint8_t c)
{
    __asm__ volatile("outb %0, $0xe9" :: "a"(c));
}
static _Noreturn void finish(unsigned code)
{
    mark('F');
    mark("0123456789ABCDEF"[(code >> 4) & 15]);
    mark("0123456789ABCDEF"[code & 15]);
    mark('\n');
    /* Independent QEMU oracle: do not depend on the tested I/O implementation. */
    __asm__ volatile("outl %0, %1" :: "a"(code), "Nd"((uint16_t)0xF4));
    for (;;) __asm__ volatile("cli; hlt");
}
#define CHECK(condition, code) do { if (!(condition)) finish(code); } while (0)
#if !defined(HAL_IRQ_ONLY) && !defined(HAL_PAGING_ONLY)
static void test_atomic(void)
{
    CHECK(hal_check_abi() == 0, 0x26);
    unsigned word = 5;
    CHECK(cpu_atomic_exchange(&word, 9) == 5 && word == 9, 0x26);
    atomic_store_release(&word, 20);
    CHECK(atomic_load_acquire(&word) == 20, 0x26);
}
#endif

#ifdef HAL_ATOMIC_ONLY
_Noreturn void kernel_main(const void *boot_info)
{
    (void)boot_info;
    /* Bootloader enters protected mode with IF off. No descriptor/port API dependency. */
    test_atomic();
    finish(0x10);
}
#else
typedef struct __attribute__((packed)) { uint16_t limit; uint32_t base; } TablePtr;
typedef struct __attribute__((packed)) {
    uint16_t low, selector; uint8_t zero, attr; uint16_t high;
} Gate;
_Static_assert(sizeof(TablePtr) == 6, "descriptor pointer size");
_Static_assert(sizeof(Gate) == 8, "gate size");
static Gate idt[256];
#if !defined(HAL_IRQ_ONLY) && !defined(HAL_PAGING_ONLY)
static uint64_t gdt[5] __attribute__((aligned(8)));
static uint32_t tss[26], df_tss[26];
static uint8_t df_stack[4096] __attribute__((aligned(16)));
#endif
#ifndef HAL_IRQ_ONLY
static uint32_t directory[1024] __attribute__((aligned(4096)));
static uint32_t identity_pt[1024] __attribute__((aligned(4096)));
static uint32_t test_pt[1024] __attribute__((aligned(4096)));
static uint32_t page_a[1024] __attribute__((aligned(4096)));
static uint32_t page_b[1024] __attribute__((aligned(4096)));

static uint32_t addr(const void *p) { return (uint32_t)(uintptr_t)p; }
#endif
#if !defined(HAL_IRQ_ONLY) && !defined(HAL_PAGING_ONLY)
static uint64_t tss_desc(uint32_t base)
{
    return 103u | ((uint64_t)(base & 0xFFFFFFu) << 16)
           | ((uint64_t)0x89 << 40) | ((uint64_t)(base >> 24) << 56);
}
#endif
static void gate(unsigned vector, void (*entry)(void))
{
    uint32_t p = (uint32_t)(uintptr_t)entry;
    idt[vector] = (Gate){(uint16_t)p, 8, 0, 0x8E, (uint16_t)(p >> 16)};
}
#ifndef HAL_PAGING_ONLY
static uint32_t flags(void)
{
    uint32_t value; __asm__ volatile("pushfl; popl %0" : "=r"(value) :: "memory");
    return value;
}
static unsigned iff(void) { return !!(flags() & 0x200); }
#endif
#ifndef HAL_IRQ_ONLY
static uint32_t raw_cr0(void)
{
    uint32_t value; __asm__ volatile("mov %%cr0, %0" : "=r"(value)); return value;
}
#endif

#if !defined(HAL_IRQ_ONLY) && !defined(HAL_PAGING_ONLY)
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
    uint16_t cs, ds, ss;
    __asm__ volatile("mov %%cs,%0; mov %%ds,%1; mov %%ss,%2" : "=r"(cs),"=r"(ds),"=r"(ss));
    CHECK(cs == 8 && ds == 0x10 && ss == 0x10, 0x21);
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

#else
static void setup_tables(void)
{
    /* Bootloader already installed a valid flat GDT. Use a test-owned IDT,
       independent of the not-yet-implemented Descriptor Manager. */
    for (unsigned i = 0; i < 256; ++i) gate(i, hal_unexpected_exception);
#ifdef HAL_PAGING_ONLY
    gate(14, hal_page_fault);
#endif
    TablePtr idtr = {sizeof idt - 1, (uint32_t)(uintptr_t)idt}, observed;
    __asm__ volatile("lidt %0" :: "m"(idtr) : "memory");
    __asm__ volatile("sidt %0" : "=m"(observed));
#ifdef HAL_PAGING_ONLY
    CHECK(observed.limit == idtr.limit && observed.base == idtr.base, 0x23);
#else
    CHECK(observed.limit == idtr.limit && observed.base == idtr.base, 0x22);
#endif
}
#endif

#ifndef HAL_PAGING_ONLY
static void test_irq(void)
{
    cpu_irq_disable();
    CHECK(iff() == 0, 0x22);
    IrqState off = cpu_irq_save_disable();
    CHECK(off.was_enabled == 0 && iff() == 0, 0x22);
    cpu_irq_restore(off);
    CHECK(iff() == 0, 0x22);
    cpu_irq_enable();
    CHECK(iff() == 1, 0x22);
    IrqState outer = cpu_irq_save_disable();
    IrqState inner = cpu_irq_save_disable();
    CHECK(outer.was_enabled == 1 && inner.was_enabled == 0 && iff() == 0, 0x22);
    cpu_irq_restore(inner); CHECK(iff() == 0, 0x22);
    cpu_irq_restore(outer); CHECK(iff() == 1, 0x22);
    cpu_irq_disable();
}
#endif
#if !defined(HAL_IRQ_ONLY) && !defined(HAL_PAGING_ONLY)
_Static_assert(__builtin_types_compatible_p(__typeof__(&inw), uint16_t (*)(uint16_t)), "inw contract");
_Static_assert(__builtin_types_compatible_p(__typeof__(&outw), void (*)(uint16_t, uint16_t)), "outw contract");

/* Independent word-I/O oracle: QEMU PC PCI configuration mechanism #1. */
static void test_port_word(void)
{
    uint32_t saved;
    uint32_t config = 0x80000000u;
    uint16_t expected;
    __asm__ volatile("inl %%dx, %%eax" : "=a"(saved) : "d"((uint16_t)0xCF8));
    __asm__ volatile("outl %%eax, %%dx" :: "a"(config), "d"((uint16_t)0xCF8));
    __asm__ volatile("inw %%dx, %%ax" : "=a"(expected) : "d"((uint16_t)0xCFC));
    uint16_t actual = inw(0xCFC);
    __asm__ volatile("outl %%eax, %%dx" :: "a"(saved), "d"((uint16_t)0xCF8));
    CHECK(expected != 0xFFFF && actual == expected, 0x29);

    /* fw_cfg selector is a word port; signature is read independently. */
    outw(0x510, 0);
    const char signature[] = "QEMU";
    for (unsigned i = 0; i < 4; ++i) {
        uint8_t byte;
        __asm__ volatile("inb %%dx, %%al" : "=a"(byte) : "d"((uint16_t)0x511));
        CHECK(byte == (uint8_t)signature[i], 0x29);
    }
}

static void test_port_byte(void)
{
    uint8_t old = inb(0x3FF);
    outb(0x3FF, 0x5A);
    CHECK(inb(0x3FF) == 0x5A, 0x28);
    outb(0x3FF, old);
}
#endif
#ifndef HAL_IRQ_ONLY
static void test_paging(void)
{
    /* Identity map first 4 MiB (kernel, stacks, descriptor tables, VGA).
       A separate alias at 4 MiB exercises invalidation and supervisor WP. */
    for (unsigned i = 0; i < 1024; ++i) identity_pt[i] = (i << 12) | 3;
    directory[0] = addr(identity_pt) | 3;
    directory[1] = addr(test_pt) | 3;
    page_a[0] = 0x12345678; page_b[0] = 0xABCDEF01;
    test_pt[0] = addr(page_a) | 3;
    uint32_t before = raw_cr0();
    CHECK(cpu_read_cr0() == before && !(before & 0x80000000u), 0x23);
    cpu_set_cr3((PhysAddr){addr(directory)});
    CHECK(cpu_read_cr3().value == addr(directory), 0x23);
    cpu_enable_paging_wp();
    CHECK(raw_cr0() == (before | 0x80010000u), 0x23);
    volatile uint32_t *alias = (volatile uint32_t *)0x400000;
    CHECK(*alias == page_a[0], 0x23);
    test_pt[0] = addr(page_b) | 3;
    cpu_invlpg((VirtAddr){0x400000});
    CHECK(*alias == page_b[0], 0x24);
    test_pt[0] = addr(page_a) | 3;
    cpu_reload_cr3();
    CHECK(*alias == page_a[0], 0x24);
    test_pt[0] = addr(page_a) | 1; /* present, supervisor RO */
    cpu_invlpg((VirtAddr){0x400000});
    mark('W');
    hal_trigger_wp_fault();
    mark('P');
    CHECK(hal_fault_count == 1 && (hal_fault_error & 7) == 3, 0x25);
    CHECK(cpu_read_cr2() == 0x400000 && *alias == 0x12345678, 0x25);
}
#endif
_Noreturn void kernel_main(const void *boot_info)
{
    (void)boot_info;
    /* Mask legacy PICs independently before an IF test. */
    __asm__ volatile("outb %0, %1; outb %0, %2" :: "a"((uint8_t)0xFF),
                     "Nd"((uint16_t)0x21), "Nd"((uint16_t)0xA1));
    setup_tables();
#ifndef HAL_PAGING_ONLY
    test_irq();
#endif
#ifdef HAL_PAGING_ONLY
    test_paging();
#elif !defined(HAL_IRQ_ONLY)
    test_atomic();
    test_port_byte();
    mark('I');
    test_port_word();
    mark('O');
    test_paging();
    mark('V');
    vga_hw_write(0, 0x1F41); vga_hw_write(1999, 0x2E5A);
    CHECK(vga_hw_read(0) == 0x1F41 && vga_hw_read(1999) == 0x2E5A, 0x27);
    volatile uint16_t *vga = (volatile uint16_t *)0xB8000;
    CHECK(vga[0] == 0x1F41 && vga[1999] == 0x2E5A, 0x27);
#endif
    finish(0x10);
}
#endif /* HAL_ATOMIC_ONLY */
