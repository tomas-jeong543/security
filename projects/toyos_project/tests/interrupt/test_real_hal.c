/* L2 integration with existing L1 C drivers and the actual keyboard queue.
 * Only privileged CPU primitives, port registers and physical VGA mapping
 * are emulated; no PIC/PIT/UART/VGA/keyboard driver is replaced. */
#define _GNU_SOURCE
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include <sys/mman.h>
#include "l1_hal/cpu.h"
#include "l1_hal/port_io.h"
#include "l1_hal/pic.h"
#include "l1_hal/pit.h"
#include "l1_hal/serial.h"
#include "l1_hal/vga_hw.h"
#include "l2_core/interrupt/descriptors.h"
#include "l2_core/interrupt/entry.h"
#include "l2_core/interrupt/frame.h"
#include "l2_core/interrupt/interrupt_control.h"
#include "l2_core/interrupt/timer.h"
#include "l2_core/interrupt/fault.h"
#include "l2_core/console/log.h"
#include "l2_core/keyboard.h"
#include "l2_core/console.h"
#include "l3_services/shell.h"
#include "test_hooks.h"

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL %s:%d: %s\n",__FILE__,__LINE__,#x); exit(1); } } while (0)
static uint8_t ports[65536], isr_master, isr_slave;
static unsigned iflag, pit_count, eoi_master, eoi_slave, uart_bytes, key_reads, active;
static uint8_t pit_bytes[3];
static bool uart_down, uart_timeout, halt_expected;
static unsigned uart_polls, cursor, crt_index;
static jmp_buf halt_env;
static char trace[4096], uart[1024];
static unsigned nt;
static void event(char c) { CHECK(nt+1<sizeof trace); trace[nt++]=c; trace[nt]=0; }
static void clear_events(void) { nt=0; trace[0]=0; eoi_master=eoi_slave=uart_bytes=key_reads=0; uart[0]=0; }

uint8_t inb(uint16_t p) {
    if (p==0x20 && ports[p]==0x0b) return isr_master;
    if (p==0xa0 && ports[p]==0x0b) return isr_slave;
    if (p==0x3ff && uart_down) return 0;
    if (p==0x3fd) { uart_polls++;return uart_down||uart_timeout?0:0x20; }
    if (p==0x60) { key_reads++; event('k'); }
    return ports[p];
}
void outb(uint16_t p,uint8_t v) {
    if (p==0x43 || p==0x40) { CHECK(pit_count<3); pit_bytes[pit_count++]=v; }
    if (active && (p==0x21 || p==0xa1)) event('x');
    if (p==0x20 && v==0x20) { eoi_master++; event('m'); }
    if (p==0xa0 && v==0x20) { eoi_slave++; event('s'); }
    if (p==0x3f8 && !(ports[0x3fb]&0x80)) { CHECK(uart_bytes+1<sizeof uart); uart[uart_bytes++]=(char)v; uart[uart_bytes]=0; event('u'); }
    if(p==0x3d4)crt_index=v;
    if(p==0x3d5){if(crt_index==0x0f)cursor=(cursor&0xff00)|v;else if(crt_index==0x0e)cursor=(cursor&255)|(v<<8);}
    ports[p]=v;
}
uint32_t irq_save_disable_raw(void) { unsigned old=iflag; iflag=0; return old; }
void irq_restore_raw(uint32_t old) { iflag=old; }
void cpu_irq_enable(void) { iflag=1; event('+'); }
void cpu_irq_disable(void) { iflag=0; event('-'); }
void cpu_load_gdt(const void *p) { CHECK(p); }
void cpu_load_idt(const void *p) { CHECK(p); }
void cpu_load_segments(uint16_t c,uint16_t d) { CHECK(c==8 && d==16); }
void cpu_load_tr(uint16_t s) { CHECK(s==0x28); }
uint32_t cpu_read_cr0(void) { return 0; }
unsigned cpu_read_cr2(void) { event('c'); return 0xdead0000; }
uint32_t cpu_read_cr3_raw(void) { return 0x100000; }
void cpu_set_cr3_raw(uint32_t a) { (void)a; CHECK(0); }
void cpu_invlpg_raw(uint32_t a) { (void)a; CHECK(0); }
void cpu_reload_cr3(void) { CHECK(0); }
void cpu_enable_paging_wp(void) { CHECK(0); }
unsigned cpu_atomic_exchange(volatile unsigned *p,unsigned v) { return __atomic_exchange_n(p,v,__ATOMIC_SEQ_CST); }
void cpu_idle_wait(void) { CHECK(0); }
_Noreturn void cpu_halt_forever(void) { CHECK(halt_expected && !iflag); longjmp(halt_env,1); }

/* Only ASM entry addresses are stand-ins in this hosted executable. */
static void stub(void) {}
void interrupt_double_fault_entry(void) { CHECK(0); }
#define E stub
InterruptEntry const interrupt_entry_table[48] = {
 E,E,E,E,E,E,E,E,0,E,E,E,E,E,E,E,
 E,E,E,E,E,E,E,E,E,E,E,E,E,E,E,E,
 E,E,E,E,E,E,E,E,E,E,E,E,E,E,E,E
};
#undef E
void ie_test_snapshot_hook(unsigned attempt) { (void)attempt; }

static void setup_vga(void) {
    void *p=mmap((void *)0xb8000,4096,PROT_READ|PROT_WRITE,
                 MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);
    CHECK(p==(void *)0xb8000);
    for(unsigned i=0;i<2000;i++) vga_hw_write(i,0x072e);
}
static void setup_irq(bool needs_log) {
    if(needs_log) CHECK(log_init()==LOG_OK);
    CHECK(descriptors_init((VirtAddr){0x90000},(VirtAddr){0x3f0000})==DESCRIPTOR_OK);
    CHECK(interrupts_init_early()==INTERRUPT_OK);
    CHECK(interrupts_init_devices()==INTERRUPT_OK);
    CHECK(pic_read_mask()==0xffff && pit_count==3);
    CHECK(pit_bytes[0]==0x34 && pit_bytes[1]==0x4d && pit_bytes[2]==0x17);
    CHECK(interrupts_start()==INTERRUPT_OK && pic_read_mask()==0xfffc && iflag==1);
    iflag=0; active=1; clear_events();
}
static void dispatch(unsigned vector) {
    InterruptFrame frame={.cs=8,.vector=vector};
    interrupt_dispatch(&frame);
    CHECK(iflag==0);
}
static void irq_case(const char *name) {
    setup_irq(!strncmp(name,"hal-unregistered",16));
    if (!strcmp(name,"hal-irq0")) {
        dispatch(0x20); CHECK(timer_get_ticks().value==1);
        CHECK(eoi_master==1 && !eoi_slave && !key_reads && !strcmp(trace,"m"));
    } else if (!strcmp(name,"hal-irq1")) {
        struct keyboard_event key;
        ports[0x60]=0x1e; dispatch(0x21);
        CHECK(key_reads==1 && eoi_master==1 && !eoi_slave && !strcmp(trace,"+k-m"));
        CHECK(keyboard_poll(&key)==1 && key.kind==KEY_CHAR && key.ch=='a');
        CHECK(keyboard_poll(&key)==0);
    } else if (!strcmp(name,"hal-unregistered3") || !strcmp(name,"hal-unregistered15")) {
        unsigned irq=!strcmp(name,"hal-unregistered3")?3:15;
        CHECK(pic_unmask_irq((uint8_t)irq)==PIC_OK);
        CHECK(!(pic_read_mask()&(1u<<irq)));
        isr_slave=0x80; clear_events(); dispatch(0x20+irq);
        CHECK(pic_read_mask()&(1u<<irq));
        CHECK(eoi_master==1 && eoi_slave==(irq==15) && !key_reads && uart_bytes>0);
        char *m=strchr(trace,'x'), *u=strchr(trace,'u'), *e=strchr(trace,irq==15?'s':'m');
        CHECK(m && u && e && m<u && u<e);
        if(irq==15) CHECK(strstr(trace,"sm")!=NULL);
    } else {
        unsigned irq=!strcmp(name,"hal-spurious7")?7:15;
        dispatch(0x20+irq);
        CHECK(!key_reads && !eoi_slave && eoi_master==(irq==15));
        CHECK(timer_get_ticks().value==0);
    }
}
static void log_case(bool down) {
    uart_down=down;
    CHECK(log_init()==LOG_OK);
    clear_events();
    iflag=1;
    char data[161]; memset(data,'X',sizeof data);
    log_emergency(data,(ByteCount){sizeof data});
    CHECK(iflag==1 && uart_bytes==(down?0:160));
    for(unsigned i=0;i<1840;i++) CHECK(vga_hw_read(i)==0x072e);
    for(unsigned i=1840;i<2000;i++) CHECK(vga_hw_read(i)==0x4f58);
    log_emergency("Z",(ByteCount){1});
    CHECK(vga_hw_read(1840)==0x4f5a && iflag==1);
}
static void fatal_case(bool df) {
    CHECK(log_init()==LOG_OK);
    clear_events(); halt_expected=true;
    if (!setjmp(halt_env)) {
        if(df) fault_double_fault();
        kernel_panic("panic-test",NULL);
        CHECK(0);
    }
    CHECK(!iflag && uart_bytes>0 && uart_bytes<=512 && !eoi_master && !eoi_slave);
    CHECK(vga_hw_read(1840)!=0x072e);
    for(unsigned i=0;i<1840;i++) CHECK(vga_hw_read(i)==0x072e);
}
static void screen_has(const char *s){
    char screen[2001];for(unsigned i=0;i<2000;i++)screen[i]=(char)(vga_hw_read(i)&255);
    screen[2000]=0;CHECK(strstr(screen,s));
}
static void shell_case(bool candidate){
    if(candidate)setup_irq(false);
    clear_screen();shell_init();screen_has("Toy_OS> ");
    const uint8_t scan[]={0x23,0x12,0x26,0x19,0x1c};
    for(unsigned i=0;i<sizeof scan;i++){
        ports[0x60]=scan[i];if(candidate)dispatch(0x21);else keyboard_handler();
    }
    struct keyboard_event e;
    while(keyboard_poll(&e)){CHECK(e.kind==KEY_CHAR);shell_handle_char(e.ch);}
    screen_has("Show available commands");CHECK(key_reads==5 && eoi_master==(candidate?5:0));
    if(candidate){
        ports[0x60]=0x9e;dispatch(0x21);CHECK(!keyboard_poll(&e));
        dispatch(0x20);CHECK(timer_get_ticks().value==1 && eoi_master==7 && key_reads==6 && !eoi_slave);
    }
}
static void timer_pit(void){
    CHECK(timer_init()==TIMER_OK);
    CHECK(pit_count==3 && pit_bytes[0]==0x34 && pit_bytes[1]==0x4d && pit_bytes[2]==0x17);
    for(unsigned i=1;i<=100;i++){timer_irq();CHECK(timer_get_ticks().value==i);}
    iflag=1;CHECK(timer_get_ticks().value==100 && iflag==1);
}
static void log_console(bool timeout){
    clear_screen();put_char('A');CHECK(cursor==1);
    CHECK(log_init()==LOG_OK);clear_events();uart_timeout=timeout;uart_polls=0;iflag=1;
    log_emergency("X\nY",(ByteCount){3});
    CHECK(vga_hw_read(1840)==0x4f58 && vga_hw_read(1920)==0x4f59);
    CHECK(cursor==1 && vga_hw_read(0)==0x0741 && iflag==1);
    put_char('B');CHECK(vga_hw_read(1)==0x0742 && cursor==2);
    if(timeout)CHECK(uart_bytes==0 && uart_polls==300000);
    else CHECK(!strcmp(uart,"X\nY") && uart_polls==3);
}
static void boundary_case(void) {
    pic_init_masked(); CHECK(pic_read_mask()==0xffff);
    CHECK(pic_unmask_irq(1)==PIC_OK && pic_read_mask()==0xfffd);
    CHECK(pit_configure((FrequencyHz){200})==PIT_OK);
    CHECK(pit_count==3 && pit_bytes[0]==0x34 && pit_bytes[1]==0x4d && pit_bytes[2]==0x17);
    CHECK(serial_init()==SERIAL_OK && serial_try_write('A')==SERIAL_OK);
    CHECK(uart_bytes==1 && uart[0]=='A');
    vga_hw_write(1999,0x4f41); CHECK(vga_hw_read(1999)==0x4f41);
    struct keyboard_event k; ports[0x60]=0x1e; keyboard_handler();
    CHECK(keyboard_poll(&k)==1 && k.kind==KEY_CHAR && k.ch=='a');
    CHECK(keyboard_poll(&k)==0);
    CHECK(pic_eoi(15)==PIC_OK && eoi_slave==1 && eoi_master==1);
}
int main(int argc,char **argv) {
    CHECK(argc==2); setup_vga();
    const char *n=argv[1];
    if(!strcmp(n,"hal-boundary")) boundary_case();
    else if(!strcmp(n,"hal-log")) log_case(false);
    else if(!strcmp(n,"hal-log-down")) log_case(true);
    else if(!strcmp(n,"hal-panic")) fatal_case(false);
    else if(!strcmp(n,"hal-df")) fatal_case(true);
    else if(!strcmp(n,"completed")) shell_case(false);
    else if(!strcmp(n,"irq-shell")) shell_case(true);
    else if(!strcmp(n,"timer-pit")) timer_pit();
    else if(!strcmp(n,"log-console")) log_console(false);
    else if(!strcmp(n,"log-uart-timeout")) log_console(true);
    else irq_case(n);
    printf("PASS %s\n",n); return 0;
}
