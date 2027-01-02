/* Runs on the real 32-bit protected-mode CPU inside QEMU.
 * Only exception recovery is test-owned (linker --wrap); IRQs use real L2. */
#include <stdint.h>
#include "l2_core/interrupt/frame.h"
#include "l2_core/interrupt/entry.h"
#include "l2_core/interrupt/descriptors.h"
#include "l2_core/interrupt/interrupt_control.h"
#include "l2_core/interrupt/timer.h"
#include "l2_core/console/log.h"
#include "l1_hal/cpu.h"
#include "l1_hal/pic.h"
#include "l1_hal/port_io.h"
#include "l1_hal/vga_hw.h"
#include "l2_core/keyboard.h"
#include "l2_core/console.h"
#include "l3_services/shell.h"
typedef struct __attribute__((packed)) { uint16_t limit; uint32_t base; } TablePtr;
extern uint32_t ie_probe_ud(void), ie_probe_gp(void);
extern char ie_ud_fault[],ie_ud_resume[],ie_gp_fault[],ie_gp_resume[];
extern void __real_interrupt_dispatch(InterruptFrame *);
/* Test-only weak references let the pre-implementation image reach QEMU.
 * No replacement definition: once logging works, absence is explicitly RED.
 * Production source references remain strong and are never suppressed. */
extern InterruptEntry const interrupt_entry_table[48] __attribute__((weak));
extern void interrupt_double_fault_entry(void) __attribute__((weak));
static volatile unsigned exceptions, irq0, irq1, nested_irq;
static volatile unsigned inside_keyboard;
extern void __real_keyboard_handler(void);
static _Noreturn void finish(unsigned code){
    __asm__ volatile("outl %0,%1"::"a"(code),"Nd"((uint16_t)0xf4));
    for(;;)__asm__ volatile("cli;hlt");
}
#define CHECK(x,c) do { if(!(x)) finish(c); } while(0)
static uint32_t addr(const void *p){return (uint32_t)(uintptr_t)p;}
/* The wrapper does not replace keyboard behavior: it calls production
 * handler then extends this one IRQ1 window to observe a real PIT IRQ0. */
void __wrap_keyboard_handler(void){
    uint32_t flags;__asm__ volatile("pushfl;popl %0":"=r"(flags));
    CHECK(flags&0x200,0x40);
    inside_keyboard=1;
    unsigned before=irq0;
    __real_keyboard_handler();
    while(irq0==before)__asm__ volatile("hlt");
    inside_keyboard=0;
}
static void key_setup(void){
    /* Configure i8042 IRQ1 explicitly rather than trusting BIOS settings. */
    for(unsigned i=0;i<32 && (inb(0x64)&1);i++)(void)inb(0x60);
    for(unsigned i=0;inb(0x64)&2;i++)CHECK(i<100000,0x41);
    outb(0x64,0x20);
    for(unsigned i=0;!(inb(0x64)&1);i++)CHECK(i<100000,0x41);
    uint8_t config=inb(0x60);
    for(unsigned i=0;inb(0x64)&2;i++)CHECK(i<100000,0x41);
    outb(0x64,0x60);
    for(unsigned i=0;inb(0x64)&2;i++)CHECK(i<100000,0x41);
    outb(0x60,(uint8_t)((config|1)&~0x10));
}
static void inject_key(uint8_t scan){
    /* QEMU i8042 write-output-buffer command generates hardware IRQ1. */
    unsigned before=irq1;
    for(unsigned i=0;inb(0x64)&2;i++)CHECK(i<100000,0x41);
    outb(0x64,0xd2);
    for(unsigned i=0;inb(0x64)&2;i++)CHECK(i<100000,0x41);
    outb(0x60,scan);
    while(irq1==before)__asm__ volatile("hlt");
}
static int screen_has(const char *s){
    for(unsigned i=0;i<2000;i++){
        unsigned j=0;while(s[j] && i+j<2000 && (vga_hw_read(i+j)&255)==(uint8_t)s[j])j++;
        if(!s[j])return 1;
    }return 0;
}
void __wrap_interrupt_dispatch(InterruptFrame *f){
    if(f->vector==6 || f->vector==13){
        CHECK(f->cs==8 && f->ds==0x10 && f->es==0x10,0x36);
        if(f->vector==6){
            CHECK(f->error_code==0 && f->eip==addr(ie_ud_fault) && f->eax==0x12345678,0x37);
            CHECK(f->ebx==0x11223344 && f->ecx==0x22334455 && f->edx==0x33445566
                  && f->esi==0x44556677 && f->edi==0x55667788 && f->ebp==0x66778899,0x4a);
            CHECK(f->fs==0x23 && f->gs==0 && (f->eflags&0x601)==0x401,0x4b);
            uint32_t flags;__asm__ volatile("pushfl;popl %0":"=r"(flags));
            CHECK(!(flags&0x400),0x4c);
            f->eip=addr(ie_ud_resume);
        }else{
            CHECK(f->error_code==0xfff8 && f->eip==addr(ie_gp_fault),0x38);
            f->eip=addr(ie_gp_resume);
        }
        exceptions++;return;
    }
    if(f->vector==0x20){CHECK(f->error_code==0 && f->cs==8,0x39);irq0++;if(inside_keyboard)nested_irq++;}
    if(f->vector==0x21){CHECK(f->error_code==0 && f->cs==8,0x42);irq1++;}
    __real_interrupt_dispatch(f);
}
_Noreturn void kernel_main(const void *bootinfo){
    (void)bootinfo;
#ifndef IE_TEST_DESCRIPTOR_ONLY
    CHECK(log_init()==LOG_OK,0x30);
    CHECK(interrupt_entry_table && interrupt_double_fault_entry,0x4f);
#endif
    /* Test-only 16 KiB DF stack in otherwise unused QEMU RAM; production
     * placement and guard are deferred until Paging/linker reservation. */
    CHECK(descriptors_init((VirtAddr){0x90000},(VirtAddr){0x3f0000})==DESCRIPTOR_OK,0x31);
    TablePtr gdt,idt; uint16_t tr,cs,ds;
    __asm__ volatile("sgdt %0":"=m"(gdt));
    __asm__ volatile("str %0;mov %%cs,%1;mov %%ds,%2":"=r"(tr),"=r"(cs),"=r"(ds));
    CHECK(gdt.limit==55 && tr==0x28 && cs==8 && ds==16,0x32);
    CHECK(((volatile uint8_t *)(uintptr_t)gdt.base)[45]==0x8b,0x33);
#ifdef IE_TEST_DESCRIPTOR_ONLY
    uint16_t ss,es,fs,gs;
    __asm__ volatile("mov %%ss,%0;mov %%es,%1;mov %%fs,%2;mov %%gs,%3"
                     :"=r"(ss),"=r"(es),"=r"(fs),"=r"(gs));
    CHECK(ss==16 && es==16 && fs==16 && gs==16,0x60);
    CHECK(descriptors_is_ready(),0x61);
    CHECK(descriptors_init((VirtAddr){0x90000},(VirtAddr){0x3f0000})==DESCRIPTOR_BAD_STATE,0x62);
    finish(0x10);
#endif
    CHECK(interrupts_init_early()==INTERRUPT_OK,0x34);
    __asm__ volatile("sidt %0":"=m"(idt));
    CHECK(idt.limit==2047,0x35);
    volatile uint8_t *gate=(volatile uint8_t *)(uintptr_t)idt.base;
    CHECK(gate[8*8+2]==0x30 && gate[8*8+5]==0x85 && gate[0x80*8+5]==0,0x35);
    for(unsigned i=0;i<32;i++)if(i!=8){
        volatile uint8_t *g=gate+i*8;
        uint32_t offset=g[0]|((uint32_t)g[1]<<8)|((uint32_t)g[6]<<16)|((uint32_t)g[7]<<24);
        CHECK(offset==addr(interrupt_entry_table[i]) && g[2]==8 && !g[3] && !g[4] && g[5]==0x8e,0x4d);
    }
    vga_hw_write(1839,0x072e);log_emergency("X",(ByteCount){1});
    CHECK(vga_hw_read(1839)==0x072e && vga_hw_read(1840)==0x4f58,0x4e);
    CHECK(ie_probe_ud()==0x12345678 && exceptions==1,0x37);
    CHECK(ie_probe_gp()==0xfff8 && exceptions==2,0x38);
    CHECK(interrupts_init_devices()==INTERRUPT_OK && pic_read_mask()==0xffff,0x3a);
    CHECK(timer_get_ticks().value==0,0x3b);
    key_setup();
    CHECK(interrupts_start()==INTERRUPT_OK,0x3c);
    while(irq0<4) __asm__ volatile("hlt");
    cpu_irq_disable();
    CHECK(timer_get_ticks().value==irq0 && irq0>=4,0x3d);
    CHECK(pic_read_mask()==0xfffc,0x3e);
    /* Actual IRQ1 -> real keyboard queue -> shell -> console -> VGA. */
    clear_screen();shell_init();CHECK(screen_has("Toy_OS> "),0x43);
    /* Drain boot/BIOS residual controller bytes before injecting scan codes. */
    while(inb(0x64)&1)(void)inb(0x60);
    struct keyboard_event e;while(keyboard_poll(&e)){}
    cpu_irq_enable();
    const uint8_t help[]={0x23,0x12,0x26,0x19,0x1c};
    unsigned initial_irq1=irq1, initial_nested=nested_irq;
    for(unsigned i=0;i<sizeof help;i++){
        inject_key(help[i]);
        CHECK(keyboard_poll(&e) && e.kind==KEY_CHAR && e.ch=="help\n"[i],0x44);
        shell_handle_char(e.ch);
    }
    CHECK(screen_has("Show available commands"),0x45);
    inject_key(0x9e);CHECK(!keyboard_poll(&e),0x46);
    cpu_irq_disable();
    CHECK(irq1==initial_irq1+6 && nested_irq>=initial_nested+6,0x47);
    CHECK(timer_get_ticks().value==irq0 && pic_read_mask()==0xfffc,0x48);
    /* ISR bit 0/1 cleared: EOI completed for both actual devices. */
    outb(0x20,0x0b);uint8_t isr=inb(0x20);outb(0x20,0x0a);
    CHECK(!(isr&3),0x49);
    finish(0x10);
}
