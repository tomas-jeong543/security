/* Separate boot images: actual fatal #PF and guard-induced #DF.
 * Test-owned identity page tables, production HAL/IDT/entry/fault/log.
 * The only intercepted terminal action is HAL halt (test exit). */
#include <stdint.h>
#include "l1_hal/cpu.h"
#include "l1_hal/vga_hw.h"
#include "l2_core/interrupt/descriptors.h"
#include "l2_core/interrupt/interrupt_control.h"
#include "l2_core/interrupt/frame.h"
#include "l2_core/console/log.h"
static uint32_t pd[1024] __attribute__((aligned(4096)));
static uint32_t pt[1024] __attribute__((aligned(4096)));
static volatile unsigned pf_seen, df_mode;
extern void __real_interrupt_dispatch(InterruptFrame *f);
static _Noreturn void finish(unsigned code){
    __asm__ volatile("outl %0,%1"::"a"(code),"Nd"((uint16_t)0xf4));
    for(;;)__asm__ volatile("cli;hlt");
}
#define CHECK(x,c) do{if(!(x))finish(c);}while(0)
static uint32_t addr(const void *p){return (uint32_t)(uintptr_t)p;}
void __wrap_interrupt_dispatch(InterruptFrame *f){
    CHECK(!df_mode && f->vector==14 && f->error_code==2 && f->cs==8,0x50);
    CHECK(cpu_read_cr2()==0xdead0000,0x51);pf_seen++;
    __real_interrupt_dispatch(f);
    finish(0x52);
}
_Noreturn void __wrap_cpu_halt_forever(void){
    uint32_t esp,flags;uint16_t tr;
    __asm__ volatile("mov %%esp,%0;pushfl;popl %1;str %2":"=r"(esp),"=r"(flags),"=r"(tr));
    CHECK(!(flags&0x200),0x53);
    if(df_mode){
        CHECK(tr==0x30 && esp>=0x3ec000 && esp<0x3f0000,0x54);
        CHECK(cpu_read_cr3().value==addr(pd) && !pf_seen,0x55);
    }else CHECK(tr==0x28 && pf_seen==1,0x56);
    /* VGA emergency region must contain actual output; no fake panic path. */
    unsigned written=0;
    for(unsigned i=1840;i<2000;i++)if((vga_hw_read(i)>>8)==0x4f)written++;
    CHECK(written>0,0x57);
    finish(0x10);
}
_Noreturn void kernel_main(const void *bootinfo){
    (void)bootinfo;
    CHECK(log_init()==LOG_OK,0x58);
    CHECK(descriptors_init((VirtAddr){0x90000},(VirtAddr){0x3f0000})==DESCRIPTOR_OK,0x59);
    CHECK(interrupts_init_early()==INTERRUPT_OK,0x5a);
    for(unsigned i=1840;i<2000;i++)vga_hw_write(i,0x0720);
    for(unsigned i=0;i<1024;i++)pt[i]=(i<<12)|3;
    pt[0x8b]=0; /* guard for normal kernel stack */
    pd[0]=addr(pt)|3;
    CHECK(descriptors_bind_df_directory((PhysAddr){addr(pd)})==DESCRIPTOR_OK,0x5b);
    cpu_set_cr3((PhysAddr){addr(pd)});cpu_enable_paging_wp();
    CHECK((cpu_read_cr0()&0x80010000u)==0x80010000u,0x5d);
#if defined(IE_TEST_DOUBLE_FAULT_DELIVERY)
    df_mode=1;
    struct __attribute__((packed)){uint16_t limit;uint32_t base;} idtr;
    __asm__ volatile("sidt %0":"=m"(idtr));
    ((volatile uint8_t *)(uintptr_t)idtr.base)[13*8+5]&=0x7f;
    __asm__ volatile("mov $0xfff8,%%ax;mov %%ax,%%ds":::"eax","memory");
#elif defined(IE_TEST_DOUBLE_FAULT)
    df_mode=1;
    /* First exception's stack push faults on the non-present guard;
     * delivery of that page fault faults again, invoking the DF task gate. */
    __asm__ volatile("mov $0x8c000,%%esp;ud2":::"memory");
#else
    __asm__ volatile("movl $1,0xdead0000":::"memory");
#endif
    finish(0x5c);
}
