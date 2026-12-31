/* Host-side black-box HAL contract tests. Fake only I/O and CPU IRQ primitives. */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "l1_hal/cpu.h"
#include "l1_hal/port_io.h"
#if defined(TEST_PIC)
#include "l1_hal/pic.h"
#elif defined(TEST_PIT)
#include "l1_hal/pit.h"
#elif defined(TEST_SERIAL)
#include "l1_hal/serial.h"
#elif defined(TEST_VGA)
#include "l1_hal/vga_hw.h"
#elif defined(TEST_ATOMIC)
#include "l1_hal/atomic.h"
#endif

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x); exit(1); } } while (0)
typedef struct { uint16_t port; uint8_t value; } Write;
static Write writes[128];
static unsigned nwrites, nreads, if_state, saves, restores, lsr_reads;
static uint8_t ports[65536];
static unsigned ready_on;
static bool scratch_bad, require_irq_off, pic_isr_selected[2];
static uint8_t pic_isr[2];

static void reset(void)
{
    memset(ports, 0, sizeof ports);
    memset(pic_isr, 0, sizeof pic_isr);
    memset(pic_isr_selected, 0, sizeof pic_isr_selected);
    nwrites = nreads = if_state = saves = restores = lsr_reads = 0;
    ready_on = 1;
    scratch_bad = require_irq_off = false;
}
static void clear_trace(void) { nwrites = nreads = saves = restores = lsr_reads = 0; }

uint8_t inb(uint16_t p)
{
    ++nreads;
    if (require_irq_off) CHECK(if_state == 0);
    if (p == 0x3FD) return (++lsr_reads >= ready_on) ? 0x20 : 0;
    if (p == 0x3FF && scratch_bad) return 0xFF;
    if (p == 0x20 || p == 0xA0) {
        unsigned i = p == 0xA0;
        return pic_isr_selected[i] ? pic_isr[i] : 0;
    }
    return ports[p];
}
void outb(uint16_t p, uint8_t v)
{
    if (require_irq_off) CHECK(if_state == 0);
    if (p == 0x80) return; /* optional legacy I/O delay; not a device write */
    CHECK(nwrites < sizeof writes / sizeof writes[0]);
    writes[nwrites++] = (Write){p, v};
    if (p == 0x20 || p == 0xA0) {
        unsigned i = p == 0xA0;
        if (v == 0x0B) pic_isr_selected[i] = true;
        if (v == 0x0A) pic_isr_selected[i] = false;
    }
    ports[p] = v;
}

/* Legacy token is used only to link the current PIT/UART skeletons.
 * The target API is mandatory for PIC and ring-0 contract tests. */
#if defined(TYPED_IRQ)
IrqState cpu_irq_save_disable(void)
{
    IrqState state = { .was_enabled = if_state };
    ++saves; if_state = 0; return state;
}
void cpu_irq_restore(IrqState state)
{
    CHECK(state.was_enabled <= 1);
    ++restores; if_state = state.was_enabled;
}
#else
unsigned cpu_irq_save_disable(void)
{
    unsigned state = if_state ? 0x200u : 0;
    ++saves; if_state = 0; return state;
}
void cpu_irq_restore(unsigned flags)
{
    ++restores; if_state = !!(flags & 0x200u);
}
#endif
void cpu_irq_enable(void) { if_state = 1; }
void cpu_irq_disable(void) { if_state = 0; }

static void expect_writes(const Write *expected, unsigned count)
{
    CHECK(nwrites == count);
    for (unsigned i = 0; i < count; ++i) {
        CHECK(writes[i].port == expected[i].port);
        CHECK(writes[i].value == expected[i].value);
    }
}
#define TRACE(...) do { const Write expected[] = {__VA_ARGS__}; expect_writes(expected, sizeof expected / sizeof expected[0]); } while (0)

#if defined(TEST_PIC)
static void pic_init_case(void)
{
    pic_init_masked();
    TRACE({0x21,0xFF},{0xA1,0xFF},{0x20,0x11},{0xA0,0x11},
          {0x21,0x20},{0xA1,0x28},{0x21,4},{0xA1,2},
          {0x21,1},{0xA1,1},{0x21,0xFF},{0xA1,0xFF});
    CHECK(pic_read_mask() == 0xFFFF);
    CHECK(if_state == 0);
}
static void pic_mask_case(void)
{
    ports[0x21] = ports[0xA1] = 0xFF;
    if_state = 1; require_irq_off = true;
    CHECK(pic_unmask_irq(1) == PIC_OK);
    CHECK(ports[0x21] == 0xFD && if_state == 1);
    clear_trace();
    CHECK(pic_unmask_irq(10) == PIC_OK);
    TRACE({0xA1,0xFB},{0x21,0xF9});
    CHECK(if_state == 1 && saves == restores && saves > 0);
    CHECK(pic_unmask_irq(15) == PIC_OK);
    CHECK(ports[0xA1] == 0x7B && ports[0x21] == 0xF9);
    CHECK(pic_mask_irq(10) == PIC_OK);
    CHECK(ports[0xA1] == 0x7F && ports[0x21] == 0xF9);
    CHECK(pic_mask_irq(15) == PIC_OK);
    CHECK(ports[0xA1] == 0xFF && ports[0x21] == 0xFD);
    CHECK(pic_mask_irq(15) == PIC_OK); /* idempotent */
    CHECK(pic_read_mask() == 0xFFFD && if_state == 1);
    if_state = 0;
    CHECK(pic_unmask_irq(8) == PIC_OK && if_state == 0);
    CHECK(pic_mask_irq(8) == PIC_OK && if_state == 0);
    CHECK(saves == restores);
}
static void pic_mask_invalid_case(void)
{
    CHECK(pic_mask_irq(2) == PIC_INVALID_ARG);
    CHECK(pic_unmask_irq(16) == PIC_INVALID_ARG);
    CHECK(pic_mask_irq(255) == PIC_INVALID_ARG);
    CHECK(nwrites == 0 && nreads == 0 && saves == 0 && restores == 0);
}
#ifndef TEST_PIC_MASK_ONLY
static void pic_invalid_case(void)
{
    bool accepted = true;
    pic_mask_invalid_case();
    CHECK(pic_accept_irq(7, NULL) == PIC_INVALID_ARG);
    CHECK(pic_accept_irq(2, &accepted) == PIC_INVALID_ARG && accepted);
    CHECK(pic_eoi(16) == PIC_INVALID_ARG);
    CHECK(nwrites == 0 && nreads == 0 && saves == 0 && restores == 0);
}
static void pic_irq_case(void)
{
    bool accepted = false;
    CHECK(pic_accept_irq(0, &accepted) == PIC_OK && accepted);
    CHECK(nwrites == 0);
    CHECK(pic_eoi(0) == PIC_OK);
    TRACE({0x20,0x20});
    clear_trace(); accepted = false; pic_isr[0] = 0x80;
    CHECK(pic_accept_irq(7, &accepted) == PIC_OK && accepted);
    TRACE({0x20,0x0B},{0x20,0x0A});
    clear_trace(); CHECK(pic_eoi(7) == PIC_OK); TRACE({0x20,0x20});
    clear_trace(); pic_isr[0] = 0; accepted = true;
    CHECK(pic_accept_irq(7, &accepted) == PIC_OK && !accepted);
    TRACE({0x20,0x0B},{0x20,0x0A});
    clear_trace(); pic_isr[1] = 0; accepted = true;
    CHECK(pic_accept_irq(15, &accepted) == PIC_OK && !accepted);
    TRACE({0xA0,0x0B},{0xA0,0x0A},{0x20,0x20});
    clear_trace(); pic_isr[1] = 0x80; accepted = false;
    CHECK(pic_accept_irq(15, &accepted) == PIC_OK && accepted);
    TRACE({0xA0,0x0B},{0xA0,0x0A});
    clear_trace(); CHECK(pic_eoi(15) == PIC_OK);
    TRACE({0xA0,0x20},{0x20,0x20});
    CHECK(if_state == 0 && saves == restores);
}
#endif /* TEST_PIC_MASK_ONLY */
#elif defined(TEST_PIT)
static void pit_valid(void)
{
    CHECK(pit_configure((FrequencyHz){200}) == PIT_OK);
    TRACE({0x43,0x34},{0x40,0x4D},{0x40,0x17});
    CHECK(if_state == 0);
    clear_trace();
    CHECK(pit_configure((FrequencyHz){596591}) == PIT_OK);
    TRACE({0x43,0x34},{0x40,2},{0x40,0});
}
static void pit_invalid(void)
{
    const uint32_t hz[] = {0, 1, 18, 1193182, UINT32_MAX};
    for (unsigned i = 0; i < sizeof hz / sizeof hz[0]; ++i) {
        CHECK(pit_configure((FrequencyHz){hz[i]}) == PIT_INVALID_ARG);
        CHECK(nwrites == 0 && nreads == 0 && if_state == 0);
    }
}
#elif defined(TEST_SERIAL)
static void serial_unready(void)
{
    CHECK(serial_try_write('x') == SERIAL_UNAVAILABLE);
    CHECK(nwrites == 0 && nreads == 0);
}
static void init_serial(void)
{
    ports[0x3FF] = 0x39;
    CHECK(serial_init() == SERIAL_OK);
    CHECK(ports[0x3FF] == 0x39 && if_state == 0);
    TRACE({0x3FF,0x5A},{0x3FF,0xA5},{0x3FF,0x39},
          {0x3FB,3},{0x3F9,0},{0x3FB,0x80},{0x3F8,1},
          {0x3F9,0},{0x3FB,3},{0x3FA,0},{0x3FC,3});
    clear_trace();
}
static void serial_init_case(void) { init_serial(); }
static void serial_bad(void)
{
    scratch_bad = true;
    CHECK(serial_init() == SERIAL_UNAVAILABLE);
    CHECK(ports[0x3FF] == 0xFF);
    for (unsigned i = 0; i < nwrites; ++i) CHECK(writes[i].port == 0x3FF);
    clear_trace();
    CHECK(serial_try_write('x') == SERIAL_UNAVAILABLE && nwrites == 0 && nreads == 0);
}
static void serial_ready(void)
{
    init_serial();
    if_state = 1; require_irq_off = true; ready_on = 1;
    CHECK(serial_try_write('A') == SERIAL_OK);
    TRACE({0x3F8,'A'});
    CHECK(lsr_reads == 1 && if_state == 1 && saves == 1 && restores == 1);
    clear_trace(); ready_on = 100000;
    CHECK(serial_try_write('B') == SERIAL_OK);
    TRACE({0x3F8,'B'});
    CHECK(lsr_reads == 100000 && if_state == 1 && saves == 100000 && restores == 100000);
}
static void serial_timeout(void)
{
    init_serial();
    for (unsigned initial = 0; initial <= 1; ++initial) {
        clear_trace(); if_state = initial; require_irq_off = true; ready_on = 100001;
        CHECK(serial_try_write('x') == SERIAL_TIMEOUT);
        CHECK(nwrites == 0 && lsr_reads == 100000 && if_state == initial);
        CHECK(saves == 100000 && restores == 100000);
    }
}
#elif defined(TEST_VGA)
static void vga_cursor_case(void)
{
    vga_hw_cursor(0);
    TRACE({0x3D4,0x0F},{0x3D5,0},{0x3D4,0x0E},{0x3D5,0});
    clear_trace();
    vga_hw_cursor(1999);
    TRACE({0x3D4,0x0F},{0x3D5,0xCF},{0x3D4,0x0E},{0x3D5,7});
}
#elif defined(TEST_ATOMIC)
static void atomic_case(void)
{
    unsigned word = 0;
    atomic_store_release(&word, 0x12345678u);
    CHECK(atomic_load_relaxed(&word) == 0x12345678u);
    CHECK(atomic_load_acquire(&word) == 0x12345678u);
    /* CPU memory exchange and actual memory ordering require target tests. */
}
#endif

typedef struct { const char *name; void (*run)(void); } Case;
static const Case cases[] = {
#if defined(TEST_PIC)
    {"PIC-init",pic_init_case},{"PIC-mask",pic_mask_case},
#ifdef TEST_PIC_MASK_ONLY
    {"PIC-mask-invalid",pic_mask_invalid_case},
#else
    {"PIC-invalid",pic_invalid_case},{"PIC-IRQ",pic_irq_case},
#endif
#elif defined(TEST_PIT)
    {"PIT-valid",pit_valid},{"PIT-invalid",pit_invalid},
#elif defined(TEST_SERIAL)
    {"UART-unready",serial_unready},{"UART-init",serial_init_case},{"UART-bad",serial_bad},
    {"UART-ready",serial_ready},{"UART-timeout",serial_timeout},
#elif defined(TEST_VGA)
    {"VGA-cursor",vga_cursor_case},
#elif defined(TEST_ATOMIC)
    {"atomic-load-store",atomic_case},
#endif
};
int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        if (strcmp(argv[1], cases[i].name) == 0) {
            reset(); cases[i].run(); puts("PASS"); return 0;
        }
    }
    return 2;
}
