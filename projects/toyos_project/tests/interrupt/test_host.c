/* DD-INT contract tests: real L2 candidates; only L1/hardware is mocked.
 * Each case runs in a fresh process (one-shot boot state). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include <stdbool.h>
#include "l2_core/interrupt/frame.h"
#include "l2_core/interrupt/entry.h"
#include "l2_core/interrupt/descriptors.h"
#include "l2_core/interrupt/interrupt_control.h"
#include "l2_core/interrupt/timer.h"
#include "l2_core/interrupt/fault.h"
#include "l2_core/console/log.h"
#include "l2_core/keyboard.h"
#include "l1_hal/cpu.h"
#include "l1_hal/pic.h"
#include "l1_hal/pit.h"
#include "l1_hal/serial.h"
#include "l1_hal/vga_hw.h"
#include "test_hooks.h"
extern void ie_test_seed_ticks(uint32_t,uint32_t) __attribute__((weak));
extern bool ie_test_fault_snapshot(IeTestFaultSnapshot *) __attribute__((weak));

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); exit(1); } } while(0)
#define CHECK_EQ(x,y) do { long long actual_=(x), expected_=(y); if(actual_!=expected_) { fprintf(stderr,"FAIL line %d: %s=%lld expected %lld\n",__LINE__,#x,actual_,expected_); exit(1); } } while(0)
typedef struct __attribute__((packed)) { uint16_t limit; uint32_t base; } TablePtr;
static TablePtr gdtr, idtr;
static unsigned iflag, loads, segs, tr, pit_hz, key_count, eoi_count;
static unsigned inject_wraps, fallback_calls;
static uint16_t mask=0xffff;
static bool accept=true, nested, serial_fail, accept_error, mask_error, eoi_error;
static PitResult pit_result=PIT_OK;
static char trace[4096], serial_text[1024];
static unsigned events, serial_count, vga_count, cr2_reads, halted;
static jmp_buf halt_env;
static bool expect_halt;
static void event(char c) { CHECK(events+1<sizeof trace); trace[events++]=c; trace[events]=0; }
static void reset_trace(void) { events=0; trace[0]=0; }
static unsigned addr32(const void *p) { CHECK((uintptr_t)p<=UINT32_MAX); return (uint32_t)(uintptr_t)p; }
static uint8_t *table(TablePtr p) { CHECK(p.base!=0); return (uint8_t *)(uintptr_t)p.base; }
static uint32_t u32(const uint8_t *p) { uint32_t value; memcpy(&value,p,4); return value; }
static uint16_t u16(const uint8_t *p) { uint16_t value; memcpy(&value,p,2); return value; }
static uint32_t descbase(const uint8_t *p) { return u16(p+2)|((uint32_t)p[4]<<16)|((uint32_t)p[7]<<24); }

void cpu_load_gdt(const void *p) { memcpy(&gdtr,p,6); loads++; event('G'); }
void cpu_load_idt(const void *p) { memcpy(&idtr,p,6); event('I'); }
void cpu_load_segments(uint16_t c,uint16_t d) { CHECK(c==8 && d==16); segs++; event('S'); }
void cpu_load_tr(uint16_t s) { tr=s; event('T'); }
void cpu_irq_enable(void) { iflag=1; event('+'); }
void cpu_irq_disable(void) { iflag=0; event('-'); }
IrqState cpu_irq_save_disable(void){ fallback_calls++; IrqState s={iflag}; iflag=0; return s; }
void cpu_irq_restore(IrqState s){ iflag=s.was_enabled; }
uint32_t cpu_read_cr0(void){return 0;}
PhysAddr cpu_read_cr3(void){return (PhysAddr){0x100000};}
unsigned cpu_read_cr2(void){cr2_reads++; event('C'); return 0xdead0000;}
void cpu_set_cr3(PhysAddr p){(void)p;CHECK(0);}
void cpu_reload_cr3(void){CHECK(0);}
void cpu_enable_paging_wp(void){CHECK(0);}
void cpu_invlpg(VirtAddr a){(void)a;CHECK(0);}
unsigned cpu_atomic_exchange(volatile unsigned *p,unsigned v){unsigned old=*p;*p=v;return old;}
void cpu_idle_wait(void){CHECK(0);}
_Noreturn void cpu_halt_forever(void){CHECK(expect_halt); CHECK(!iflag); halted++; longjmp(halt_env,1);}
void pic_init_masked(void){mask=0xffff; event('M');}
uint16_t pic_read_mask(void){return mask;}
PicResult pic_mask_irq(uint8_t n){CHECK(n<16 && n!=2); if(mask_error)return PIC_INVALID_ARG; mask|=1u<<n; event('m'); return PIC_OK;}
PicResult pic_unmask_irq(uint8_t n){CHECK(n<16 && n!=2); mask&=~(1u<<n); event('u');return PIC_OK;}
PicResult pic_accept_irq(uint8_t n,bool *a){CHECK(n<16 && n!=2 && a);event('a'); if(accept_error)return PIC_INVALID_ARG;*a=accept;return PIC_OK;}
PicResult pic_eoi(uint8_t n){CHECK(!iflag);if(eoi_error)return PIC_INVALID_ARG;eoi_count++;event(n==0?'0':n==1?'1':'e');return PIC_OK;}
void pic_init_keyboard_only(void){CHECK(0);}
PitResult pit_configure(FrequencyHz h){CHECK(!iflag);pit_hz=h.value;return pit_result;}
SerialResult serial_init(void){return serial_fail?SERIAL_UNAVAILABLE:SERIAL_OK;}
SerialResult serial_try_write(uint8_t c){CHECK(serial_count+1<sizeof serial_text);serial_text[serial_count++]=(char)c;serial_text[serial_count]=0;return serial_fail?SERIAL_TIMEOUT:SERIAL_OK;}
void vga_hw_write(unsigned i,unsigned short c){CHECK(i>=1840 && i<2000);CHECK((c>>8)==0x4f);vga_count++;}
unsigned short vga_hw_read(unsigned i){(void)i;return 0;}
void vga_hw_cursor(unsigned i){(void)i;CHECK(0);}
void keyboard_handler(void){
    key_count++; event('K');
    if(nested){CHECK(iflag); iflag=0; InterruptFrame f={.vector=0x20,.cs=8}; interrupt_dispatch(&f); CHECK(!iflag); iflag=1;}
}
int keyboard_poll(struct keyboard_event *e){(void)e;return 0;}

/* Isolated host-only stub address stand-in. Future ASM export names must be
 * bound explicitly; no fake dispatch implementation is supplied. */
static void interrupt_test_entry(void){}
void interrupt_double_fault_entry(void){ CHECK(0); }
#define E interrupt_test_entry
InterruptEntry const interrupt_entry_table[48] = {
 E,E,E,E,E,E,E,E,0,E,E,E,E,E,E,E,
 E,E,E,E,E,E,E,E,E,E,E,E,E,E,E,E,
 E,E,E,E,E,E,E,E,E,E,E,E,E,E,E,E
};
#undef E
static void setup_desc(void){
    /* TEST ONLY: 0x3f0000 is within DD's reserved area, not a production linker decision. */
    CHECK(!descriptors_is_ready());
    CHECK_EQ(descriptors_init((VirtAddr){0x90000},(VirtAddr){0x3f0000}),DESCRIPTOR_OK);
    CHECK(descriptors_is_ready());
}
static void setup_ctrl(void){setup_desc();CHECK_EQ(interrupts_init_early(),INTERRUPT_OK);CHECK_EQ(interrupts_init_devices(),INTERRUPT_OK);CHECK_EQ(interrupts_start(),INTERRUPT_OK);iflag=0;}
static void desc_invalid(void){
    CHECK_EQ(descriptors_bind_df_directory((PhysAddr){0x100000}),DESCRIPTOR_NOT_READY);
    CHECK_EQ(descriptors_init((VirtAddr){0x90001},(VirtAddr){0x3f0000}),DESCRIPTOR_INVALID_ARG);
    CHECK_EQ(descriptors_init((VirtAddr){0x90000},(VirtAddr){0x90000}),DESCRIPTOR_INVALID_ARG);
    CHECK_EQ(descriptors_init((VirtAddr){0},(VirtAddr){0x3f0000}),DESCRIPTOR_INVALID_ARG);
    CHECK_EQ(descriptors_init((VirtAddr){0x90000},(VirtAddr){0x200000}),DESCRIPTOR_INVALID_ARG);
    CHECK_EQ(loads,0); CHECK_EQ(segs,0); CHECK_EQ(tr,0);
}
static void desc_layout(void){
    setup_desc(); CHECK_EQ(gdtr.limit,55);CHECK_EQ(tr,0x28);CHECK_EQ(loads,1);CHECK_EQ(segs,1);CHECK(!strcmp(trace,"GST"));
    uint8_t *g=table(gdtr);
    const uint8_t expected[5][8]={{0},{255,255,0,0,0,0x9a,0xcf,0},{255,255,0,0,0,0x92,0xcf,0},{255,255,0,0,0,0xfa,0xcf,0},{255,255,0,0,0,0xf2,0xcf,0}};
    CHECK(!memcmp(g,expected,sizeof expected));
    for(unsigned i=5;i<7;i++){uint8_t *d=g+i*8;CHECK_EQ(u16(d),103);CHECK_EQ(d[5],0x89);CHECK_EQ(d[6],0);}
    uint8_t *n=(uint8_t *)(uintptr_t)descbase(g+40),*d=(uint8_t *)(uintptr_t)descbase(g+48);
    CHECK(n!=d && n && d); CHECK_EQ(u32(n+4),0x90000); CHECK_EQ(u16(n+8),0x10);CHECK_EQ(u16(n+102),104);
    CHECK_EQ(u32(d+28),0x100000);CHECK(u32(d+32)!=0);CHECK_EQ(u32(d+36),2);CHECK_EQ(u32(d+56),0x3f0000);CHECK_EQ(u16(d+76),8);CHECK_EQ(u16(d+80),16);CHECK_EQ(u16(d+102),104);
    CHECK_EQ(descriptors_bind_df_directory((PhysAddr){0x100001}),DESCRIPTOR_INVALID_ARG);CHECK_EQ(u32(d+28),0x100000);
    CHECK_EQ(descriptors_bind_df_directory((PhysAddr){0x120000}),DESCRIPTOR_OK);CHECK_EQ(u32(d+28),0x120000);
    CHECK_EQ(descriptors_init((VirtAddr){0x90000},(VirtAddr){0x3f0000}),DESCRIPTOR_BAD_STATE);CHECK_EQ(loads,1);
}
static void ctrl_order(void){
    CHECK_EQ(interrupts_start(),INTERRUPT_NOT_READY);CHECK_EQ(interrupts_init_devices(),INTERRUPT_NOT_READY);
    CHECK_EQ(interrupts_init_early(),INTERRUPT_NOT_READY);CHECK_EQ(iflag,0);CHECK_EQ(mask,0xffff);
}
static void ctrl_gates(void){
    setup_desc();CHECK_EQ(interrupts_init_early(),INTERRUPT_OK);CHECK_EQ(idtr.limit,2047);
    uint8_t *g=table(idtr);
    for(unsigned i=0;i<32;i++){uint8_t *p=g+i*8;CHECK_EQ(u16(p+2),i==8?0x30:8);CHECK_EQ(p[4],0);CHECK_EQ(p[5],i==8?0x85:0x8e);if(i==8){CHECK_EQ(u16(p),0);CHECK_EQ(u16(p+6),0);}else CHECK(u16(p)||u16(p+6));}
    for(unsigned i=32;i<256;i++)CHECK_EQ(u32(g+i*8)|u32(g+i*8+4),0);
    CHECK_EQ(interrupts_register_syscall((VirtAddr){0}),INTERRUPT_INVALID_ARG);CHECK_EQ(u32(g+0x80*8+4),0);
    CHECK_EQ(interrupts_register_syscall((VirtAddr){addr32(interrupt_test_entry)}),INTERRUPT_OK);
    CHECK_EQ(g[0x80*8+5],0xee);
    CHECK_EQ(interrupts_init_devices(),INTERRUPT_OK);CHECK_EQ(mask,0xffff);CHECK_EQ(iflag,0);
    for(unsigned i=32;i<48;i++){CHECK_EQ(g[i*8+5],0x8e);CHECK_EQ(u16(g+i*8+2),8);}
    CHECK_EQ(interrupts_start(),INTERRUPT_OK);CHECK_EQ(mask,0xfffc);CHECK_EQ(iflag,1);
}
static void ctrl_repeat(void){
    setup_desc(); CHECK_EQ(interrupts_init_early(),INTERRUPT_OK);
    uint8_t saved[2048]; memcpy(saved,table(idtr),sizeof saved);
    CHECK(interrupts_init_early()!=INTERRUPT_OK);
    CHECK(!memcmp(saved,table(idtr),sizeof saved) && !iflag && mask==0xffff);
    CHECK_EQ(interrupts_register_syscall((VirtAddr){addr32(interrupt_test_entry)}),INTERRUPT_OK);
    memcpy(saved,table(idtr),sizeof saved);
    CHECK(interrupts_register_syscall((VirtAddr){addr32(interrupt_double_fault_entry)})!=INTERRUPT_OK);
    CHECK(!memcmp(saved,table(idtr),sizeof saved));
    pit_result=PIT_IO_ERROR;
    CHECK(interrupts_init_devices()!=INTERRUPT_OK);
    CHECK(!iflag && mask==0xffff);
    CHECK(interrupts_start()!=INTERRUPT_OK && !iflag && mask==0xffff);
}
static void timer_preinit(void){
    expect_halt=true;
    if(!setjmp(halt_env)){ timer_irq(); CHECK(0); }
    CHECK_EQ(halted,1); CHECK_EQ(iflag,0); CHECK_EQ(eoi_count,0);
}
static void irq_test(const char *mode){
    setup_ctrl(); reset_trace(); unsigned vector=0x21;
    if(!strcmp(mode,"irq0"))vector=0x20;
    if(!strcmp(mode,"unregistered"))vector=0x23;
    if(!strcmp(mode,"spurious7")){vector=0x27;accept=false;}
    if(!strcmp(mode,"spurious15")){vector=0x2f;accept=false;}
    if(!strcmp(mode,"nested"))nested=true;
    if(!strcmp(mode,"irq2") || !strcmp(mode,"accept-error") ||
       !strcmp(mode,"mask-error") || !strcmp(mode,"eoi-error") || !strcmp(mode,"bad-vector")){
        vector=!strcmp(mode,"irq2")?0x22:!strcmp(mode,"bad-vector")?0x30:
               !strcmp(mode,"mask-error")?0x23:!strcmp(mode,"eoi-error")?0x20:0x21;
        accept_error=!strcmp(mode,"accept-error"); mask_error=!strcmp(mode,"mask-error");
        eoi_error=!strcmp(mode,"eoi-error"); expect_halt=true;
        if(!setjmp(halt_env)){
            InterruptFrame bad={.cs=8,.vector=vector};
            interrupt_dispatch(&bad); CHECK(0);
        }
        CHECK_EQ(halted,1); CHECK_EQ(eoi_count,0); CHECK_EQ(key_count,0); return;
    }
    InterruptFrame f={.cs=8,.vector=vector};
    interrupt_dispatch(&f); CHECK_EQ(iflag,0);
    if(vector==0x20){CHECK_EQ(timer_get_ticks().value,1);CHECK(!strcmp(trace,"a0"));}
    else if(vector==0x23){CHECK_EQ(eoi_count,1);CHECK(strstr(trace,"ame"));CHECK(mask&(1u<<3));}
    else if(!accept){CHECK_EQ(eoi_count,0);CHECK_EQ(key_count,0);CHECK(!strcmp(trace,"a"));}
    else {CHECK_EQ(key_count,1);CHECK_EQ(eoi_count,nested?2:1);CHECK(strstr(trace,nested?"a+Ka0-1":"a+K-1"));if(nested)CHECK_EQ(timer_get_ticks().value,1);}
}
void ie_test_snapshot_hook(unsigned attempt){
    (void)attempt;
    if(inject_wraps){unsigned saved=iflag; iflag=0; timer_irq(); inject_wraps--; if(inject_wraps) ie_test_seed_ticks(7,UINT32_MAX); iflag=saved;}
}
static void timer_rollover(void){
    CHECK_EQ(timer_init(),TIMER_OK);CHECK(ie_test_seed_ticks);
    ie_test_seed_ticks(3,UINT32_MAX);timer_irq();CHECK_EQ(timer_get_ticks().value,UINT64_C(4)<<32);
    ie_test_seed_ticks(5,UINT32_MAX);inject_wraps=1;iflag=1;
    CHECK_EQ(timer_get_ticks().value,UINT64_C(6)<<32);CHECK_EQ(inject_wraps,0);CHECK_EQ(iflag,1);
    /* A second wrap cannot naturally occur during a bounded reader; inject
     * a second synthetic near-wrap on the next attempt to drive fallback. */
    iflag=0;ie_test_seed_ticks(6,UINT32_MAX);inject_wraps=2;iflag=1;fallback_calls=0;
    CHECK_EQ(timer_get_ticks().value,UINT64_C(8)<<32);CHECK_EQ(inject_wraps,0);CHECK_EQ(fallback_calls,1);CHECK_EQ(iflag,1);
    iflag=0;ie_test_seed_ticks(9,UINT32_MAX);inject_wraps=1;
    CHECK_EQ(timer_get_ticks().value,UINT64_C(10)<<32);CHECK_EQ(iflag,0);
}
static void timer_test(bool fail){
    CHECK_EQ(timer_get_ticks().value,0);pit_result=fail?PIT_IO_ERROR:PIT_OK;
    CHECK_EQ(timer_init(),fail?TIMER_IO_ERROR:TIMER_OK);CHECK_EQ(pit_hz,200);CHECK_EQ(iflag,0);
    if(fail){CHECK_EQ(timer_get_ticks().value,0);pit_result=PIT_OK;CHECK_EQ(timer_init(),TIMER_OK);return;}
    for(unsigned i=1;i<=100;i++){timer_irq();CHECK_EQ(timer_get_ticks().value,i);}
    iflag=1;CHECK_EQ(timer_get_ticks().value,100);CHECK_EQ(iflag,1);iflag=0;CHECK_EQ(timer_init(),TIMER_NOT_READY);CHECK_EQ(timer_get_ticks().value,100);
}
static void log_test(bool fail){
    serial_fail=fail;CHECK_EQ(log_init(),LOG_OK); serial_count=vga_count=0;
    char msg[200];memset(msg,'X',sizeof msg);iflag=1;
    log_emergency(NULL,(ByteCount){10});CHECK_EQ(serial_count,0);CHECK_EQ(vga_count,0);
    log_emergency(msg,(ByteCount){sizeof msg});CHECK_EQ(serial_count,160);CHECK_EQ(vga_count,160);CHECK_EQ(iflag,1);
}
static void check_fault_record(const InterruptFrame *frame,unsigned cpl,bool tail,bool pf){
    IeTestFaultSnapshot r={0}; CHECK(ie_test_fault_snapshot);
    CHECK(ie_test_fault_snapshot(&r));
    CHECK(!memcmp(&r.frame,frame,sizeof *frame));
    CHECK_EQ(r.cpl,cpl); CHECK_EQ(r.has_user_tail,tail); CHECK_EQ(r.has_cr2,pf);
    CHECK_EQ(r.user_esp,tail?0x800000:0);CHECK_EQ(r.user_ss,tail?0x23:0);
    CHECK_EQ(r.cr2,pf?0xdead0000:0);
}
static void user_fault_no_scheduler(void){
    struct { InterruptFrame frame; uint32_t esp,ss; } user={
        {.vector=6,.error_code=0,.eip=0x400000,.cs=0x1b},0x800000,0x23};
    CHECK_EQ(log_init(),LOG_OK);expect_halt=true;iflag=0;
    if(!setjmp(halt_env)){fault_dispatch(&user.frame);CHECK(0);}
    CHECK_EQ(halted,1);CHECK_EQ(iflag,0);CHECK_EQ(cr2_reads,0);CHECK_EQ(eoi_count,0);
    check_fault_record(&user.frame,3,true,false);
    user.frame.eip=0; IeTestFaultSnapshot r={0};CHECK(ie_test_fault_snapshot(&r));CHECK_EQ(r.frame.eip,0x400000);
}
static void panic_test(unsigned vector){
    CHECK_EQ(log_init(),LOG_OK); reset_trace(); serial_count=vga_count=0; serial_fail=true; expect_halt=true; iflag=1;
    InterruptFrame f={.vector=vector,.error_code=vector==14?2:0,.eip=0x12345678,.cs=8};
    if(!setjmp(halt_env)){
        if(vector){iflag=0;fault_dispatch(&f);}
        else {static char reason[700];memset(reason,'R',sizeof reason-1);kernel_panic(reason,NULL);}
        CHECK(0);
    }
    CHECK_EQ(halted,1);CHECK(serial_count<=512);CHECK(vga_count<=512);CHECK(serial_count>0);
    if(vector==14){CHECK_EQ(cr2_reads,1);CHECK(trace[0]=='C');} else CHECK_EQ(cr2_reads,0);
    if(vector){CHECK_EQ(eoi_count,0);check_fault_record(&f,0,false,vector==14);}
}
int main(int argc,char **argv){
    CHECK(argc==2);const char *s=argv[1];
    if(!strcmp(s,"desc-invalid"))desc_invalid();
    else if(!strcmp(s,"desc-layout"))desc_layout();
    else if(!strcmp(s,"ctrl-order"))ctrl_order();
    else if(!strcmp(s,"ctrl-gates"))ctrl_gates();
    else if(!strcmp(s,"ctrl-repeat"))ctrl_repeat();
    else if(!strcmp(s,"timer-preinit"))timer_preinit();
    else if(!strcmp(s,"timer"))timer_test(false);
    else if(!strcmp(s,"timer-fail"))timer_test(true);
    else if(!strcmp(s,"timer-rollover"))timer_rollover();
    else if(!strcmp(s,"log"))log_test(false);
    else if(!strcmp(s,"log-fail"))log_test(true);
    else if(!strcmp(s,"panic"))panic_test(false);
    else if(!strcmp(s,"fault"))panic_test(14);
    else if(!strcmp(s,"fault-ud"))panic_test(6);
    else if(!strcmp(s,"fault-user-unready"))user_fault_no_scheduler();
    else irq_test(s);
    printf("PASS %s\n",s);return 0;
}
