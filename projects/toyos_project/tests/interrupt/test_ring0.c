/* Runs on the real 32-bit protected-mode CPU inside QEMU.
 * Only exception recovery is test-owned (linker --wrap); IRQs use real L2. */
#include <stdint.h>
#include "l2_core/interrupt/frame.h"
#include "l2_core/interrupt/descriptors.h"
#include "l2_core/interrupt/interrupt_control.h"
#include "l2_core/interrupt/timer.h"
#include "l2_core/console/log.h"
#include "l1_hal/cpu.h"
#include "l1_hal/pic.h"
typedef struct __attribute__((packed)) { uint16_t limit; uint32_t base; } TablePtr;
extern uint32_t ie_probe_ud(void), ie_probe_gp(void);
extern char ie_ud_fault[],ie_ud_resume[],ie_gp_fault[],ie_gp_resume[];
extern void __real_interrupt_dispatch(InterruptFrame *);
static volatile unsigned exceptions, irq0;
static _Noreturn void finish(unsigned code){
    __asm__ volatile("outl %0,%1"::"a"(code),"Nd"((uint16_t)0xf4));
    for(;;)__asm__ volatile("cli;hlt");
}
#define CHECK(x,c) do { if(!(x)) finish(c); } while(0)
static uint32_t addr(const void *p){return (uint32_t)(uintptr_t)p;}
void __wrap_interrupt_dispatch(InterruptFrame *f){
    if(f->vector==6 || f->vector==13){
        CHECK(f->cs==8 && f->ds==0x10 && f->es==0x10,0x36);
        if(f->vector==6){
            CHECK(f->error_code==0 && f->eip==addr(ie_ud_fault) && f->eax==0x12345678,0x37);
            f->eip=addr(ie_ud_resume);
        }else{
            CHECK(f->error_code==0xfff8 && f->eip==addr(ie_gp_fault),0x38);
            f->eip=addr(ie_gp_resume);
        }
        exceptions++;return;
    }
    if(f->vector==0x20){CHECK(f->error_code==0 && f->cs==8,0x39);irq0++;}
    __real_interrupt_dispatch(f);
}
_Noreturn void kernel_main(const void *bootinfo){
    (void)bootinfo;
    CHECK(log_init()==LOG_OK,0x30);
    /* Test-only 16 KiB DF stack in otherwise unused QEMU RAM; production
     * placement and guard are deferred until Paging/linker reservation. */
    CHECK(descriptors_init((VirtAddr){0x90000},(VirtAddr){0x3f0000})==DESCRIPTOR_OK,0x31);
    TablePtr gdt,idt; uint16_t tr,cs,ds;
    __asm__ volatile("sgdt %0":"=m"(gdt));
    __asm__ volatile("str %0;mov %%cs,%1;mov %%ds,%2":"=r"(tr),"=r"(cs),"=r"(ds));
    CHECK(gdt.limit==55 && tr==0x28 && cs==8 && ds==16,0x32);
    CHECK(((volatile uint8_t *)(uintptr_t)gdt.base)[45]==0x8b,0x33);
    CHECK(interrupts_init_early()==INTERRUPT_OK,0x34);
    __asm__ volatile("sidt %0":"=m"(idt));
    CHECK(idt.limit==2047,0x35);
    volatile uint8_t *gate=(volatile uint8_t *)(uintptr_t)idt.base;
    CHECK(gate[8*8+2]==0x30 && gate[8*8+5]==0x85 && gate[0x80*8+5]==0,0x35);
    CHECK(ie_probe_ud()==0x12345678 && exceptions==1,0x37);
    CHECK(ie_probe_gp()==0xfff8 && exceptions==2,0x38);
    CHECK(interrupts_init_devices()==INTERRUPT_OK && pic_read_mask()==0xffff,0x3a);
    CHECK(timer_get_ticks().value==0,0x3b);
    CHECK(interrupts_start()==INTERRUPT_OK,0x3c);
    while(irq0<4) __asm__ volatile("hlt");
    cpu_irq_disable();
    CHECK(timer_get_ticks().value==irq0 && irq0>=4,0x3d);
    CHECK(pic_read_mask()==0xfffc,0x3e);
    finish(0x10);
}
