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
#include "l1_hal/vga_hw.h"
#include "l1_hal/port_io.h"
#include "l2_core/keyboard.h"
#ifndef IE_CASE
#define IE_CASE 0
#endif
typedef struct __attribute__((packed)) { uint16_t limit; uint32_t base; } TablePtr;
extern uint32_t ie_probe_ud(void), ie_probe_gp(void);
extern char ie_ud_fault[],ie_ud_resume[],ie_gp_fault[],ie_gp_resume[];
extern void __real_interrupt_dispatch(InterruptFrame *);
static volatile unsigned exceptions, irq0, irq1, pf_seen;
static _Noreturn void finish(unsigned code){
    __asm__ volatile("outl %0,%1"::"a"(code),"Nd"((uint16_t)0xf4));
    for(;;)__asm__ volatile("cli;hlt");
}
#define CHECK(x,c) do { if(!(x)) finish(c); } while(0)
static uint32_t addr(const void *p){return (uint32_t)(uintptr_t)p;}
static unsigned irq_enabled(void){
    uint32_t flags; __asm__ volatile("pushfl; popl %0":"=r"(flags)); return flags&0x200;
}
/* Fatal-only observation boundary; production fault/log and real CPU/HAL still run. */
_Noreturn void __wrap_cpu_halt_forever(void){
    CHECK(!irq_enabled(),0x46);
    CHECK(vga_hw_read(1840)!=0x072e,0x47);
    if(IE_CASE==1) CHECK(pf_seen==1,0x48);
    else if(IE_CASE==2){
        uint16_t tr; uint32_t sp;
        __asm__ volatile("str %0; mov %%esp,%1":"=r"(tr),"=r"(sp));
        CHECK(tr==0x30 && sp>=0x3ec000 && sp<0x3f0000,0x49);
    } else finish(0x4a);
    finish(0x10);
}
static void key_wait_input(void){
    for(unsigned i=0;i<100000;i++) if(!(inb(0x64)&2))return;
    finish(0x41);
}
static uint8_t key_wait_output(void){
    for(unsigned i=0;i<100000;i++) if(inb(0x64)&1)return inb(0x60);
    finish(0x41);
}
static void key_inject(void){
    /* QEMU i8042 output-buffer command; no mock keyboard or IRQ handler. */
    cpu_irq_disable();
    for(unsigned i=0;i<32 && (inb(0x64)&1);i++) (void)inb(0x60);
    key_wait_input();outb(0x64,0x20);
    uint8_t config=key_wait_output();
    key_wait_input();outb(0x64,0x60);
    key_wait_input();outb(0x60,(uint8_t)((config|1)&~0x10));
    key_wait_input();outb(0x64,0xd2);
    key_wait_input();outb(0x60,0x1e);
    cpu_irq_enable();
}
static void test_paging(void){
    /* Isolated test-only directory/table in otherwise unused 32 MiB guest RAM.
     * Paging manager is not implemented; use existing HAL to load/activate it. */
    volatile uint32_t *pd=(volatile uint32_t *)0x200000;
    volatile uint32_t *pt=(volatile uint32_t *)0x201000;
    for(unsigned i=0;i<1024;i++){pd[i]=0;pt[i]=(i<<12)|3;}
    pd[0]=0x201003;
    CHECK(descriptors_bind_df_directory((PhysAddr){0x200000})==DESCRIPTOR_OK,0x42);
    cpu_set_cr3((PhysAddr){0x200000}); cpu_enable_paging_wp();
    CHECK((cpu_read_cr0()&0x80010000u)==0x80010000u,0x43);
}

void __wrap_interrupt_dispatch(InterruptFrame *f){
    if(IE_CASE==1 && f->vector==14){
        CHECK(f->error_code==2 && f->cs==8 && cpu_read_cr2()==0xdead0000,0x44);
        pf_seen++; __real_interrupt_dispatch(f); finish(0x45);
    }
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
    if(f->vector==0x21){CHECK(f->error_code==0 && f->cs==8,0x4b);irq1++;}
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
    for(unsigned i=0;i<2000;i++)vga_hw_write(i,0x072e);
    if(IE_CASE==1){
        test_paging();
        *(volatile uint32_t *)0xdead0000=0x12345678;
        finish(0x45);
    }
    if(IE_CASE==2){
        /* #GP while the #GP gate is not present -> contributory #NP -> #DF.
         * This tests genuine hardware task-gate entry, not production guard mapping. */
        gate[13*8+5]&=0x7f;
        (void)ie_probe_gp();
        finish(0x45);
    }
    log_emergency("X",(ByteCount){1});
    CHECK(vga_hw_read(1840)==0x4f58 && vga_hw_read(1839)==0x072e && !irq_enabled(),0x40);
    CHECK(ie_probe_ud()==0x12345678 && exceptions==1,0x37);
    CHECK(ie_probe_gp()==0xfff8 && exceptions==2,0x38);
    CHECK(interrupts_init_devices()==INTERRUPT_OK && pic_read_mask()==0xffff,0x3a);
    CHECK(timer_get_ticks().value==0,0x3b);
    CHECK(interrupts_start()==INTERRUPT_OK,0x3c);
    while(irq0<4) __asm__ volatile("hlt");
    cpu_irq_disable();
    CHECK(timer_get_ticks().value==irq0 && irq0>=4,0x3d);
    CHECK(pic_read_mask()==0xfffc,0x3e);
    key_inject();
    while(!irq1) __asm__ volatile("hlt");
    cpu_irq_disable();
    struct keyboard_event key;
    CHECK(keyboard_poll(&key)==1 && key.kind==KEY_CHAR && key.ch=='a',0x4c);
    CHECK(pic_read_mask()==0xfffc,0x4d);
    finish(0x10);
}
