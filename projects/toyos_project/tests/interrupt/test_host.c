#define _GNU_SOURCE
/* DD-INT contract tests: real L2 candidates; only L1/hardware is mocked.
 * Each case runs in a fresh process (one-shot boot state). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include <stdbool.h>
#include <sys/mman.h>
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
static unsigned inject_wraps, fallback_calls, mask_attempts;
static uint16_t mask=0xffff;
static bool accept=true, nested, serial_fail, accept_error, mask_error, eoi_error;
static unsigned cr0;
static bool observe_log_order, reenter_panic;
static unsigned vga_indices[1024];
static unsigned short vga_cells[1024];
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
uint32_t cpu_read_cr0(void){return cr0;}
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
PicResult pic_mask_irq(uint8_t n){CHECK(n<16 && n!=2); mask_attempts++; event('m'); if(mask_error)return PIC_INVALID_ARG; mask|=1u<<n; return PIC_OK;}
PicResult pic_unmask_irq(uint8_t n){CHECK(n<16 && n!=2); mask&=~(1u<<n); event('u');return PIC_OK;}
PicResult pic_accept_irq(uint8_t n,bool *a){CHECK(n<16 && n!=2 && a);event('a'); if(accept_error)return PIC_INVALID_ARG;*a=accept;return PIC_OK;}
PicResult pic_eoi(uint8_t n){CHECK(!iflag);eoi_count++;event(n==0?'0':n==1?'1':'e');return eoi_error?PIC_INVALID_ARG:PIC_OK;}
void pic_init_keyboard_only(void){CHECK(0);}
PitResult pit_configure(FrequencyHz h){CHECK(!iflag);pit_hz=h.value;return pit_result;}
SerialResult serial_init(void){return serial_fail?SERIAL_UNAVAILABLE:SERIAL_OK;}
SerialResult serial_try_write(uint8_t c){CHECK(serial_count+1<sizeof serial_text);serial_text[serial_count++]=(char)c;serial_text[serial_count]=0;
    if(reenter_panic){reenter_panic=false;kernel_panic("reentry",NULL);}
    return serial_fail?SERIAL_TIMEOUT:SERIAL_OK;}
void vga_hw_write(unsigned i,unsigned short c){CHECK(i>=1840 && i<2000);CHECK((c>>8)==0x4f);if(observe_log_order){event('L');observe_log_order=false;}CHECK(vga_count<1024);vga_indices[vga_count]=i;vga_cells[vga_count++]=c;}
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
static void interrupt_test_entry2(void){}
void interrupt_double_fault_entry(void){ CHECK(0); }
/* Different addresses are essential: exchanging two IDT vectors must fail. */
#define ENTRY(n) static void entry_##n(void) { CHECK(0); }
ENTRY(0) ENTRY(1) ENTRY(2) ENTRY(3) ENTRY(4) ENTRY(5) ENTRY(6) ENTRY(7) ENTRY(9) ENTRY(10) ENTRY(11) ENTRY(12) ENTRY(13) ENTRY(14) ENTRY(15) ENTRY(16) ENTRY(17) ENTRY(18) ENTRY(19) ENTRY(20) ENTRY(21) ENTRY(22) ENTRY(23) ENTRY(24) ENTRY(25) ENTRY(26) ENTRY(27) ENTRY(28) ENTRY(29) ENTRY(30) ENTRY(31) ENTRY(32) ENTRY(33) ENTRY(34) ENTRY(35) ENTRY(36) ENTRY(37) ENTRY(38) ENTRY(39) ENTRY(40) ENTRY(41) ENTRY(42) ENTRY(43) ENTRY(44) ENTRY(45) ENTRY(46) ENTRY(47)
#undef ENTRY
InterruptEntry const interrupt_entry_table[48] = {
    entry_0, entry_1, entry_2, entry_3, entry_4, entry_5, entry_6, entry_7,
    0, entry_9, entry_10, entry_11, entry_12, entry_13, entry_14, entry_15,
    entry_16, entry_17, entry_18, entry_19, entry_20, entry_21, entry_22, entry_23,
    entry_24, entry_25, entry_26, entry_27, entry_28, entry_29, entry_30, entry_31,
    entry_32, entry_33, entry_34, entry_35, entry_36, entry_37, entry_38, entry_39,
    entry_40, entry_41, entry_42, entry_43, entry_44, entry_45, entry_46, entry_47
};
static void setup_desc(void){
    /* TEST ONLY: 0x3f0000 is within DD's reserved area, not a production linker decision. */
    CHECK(!descriptors_is_ready());
    CHECK_EQ(descriptors_init((VirtAddr){0x90000},(VirtAddr){0x3f0000}),DESCRIPTOR_OK);
    CHECK(descriptors_is_ready());
}
static void setup_ctrl(void){setup_desc();CHECK_EQ(interrupts_init_early(),INTERRUPT_OK);CHECK_EQ(interrupts_init_devices(),INTERRUPT_OK);CHECK_EQ(interrupts_start(),INTERRUPT_OK);iflag=0;}
static void gdt_encode(void){
    const struct {uint32_t base,limit;uint8_t access,flags,bytes[8];} cases[]={
        {0,0,0,0,{0,0,0,0,0,0,0,0}},
        {0,0xfffff,0x9a,0xc,{0xff,0xff,0,0,0,0x9a,0xcf,0}},
        {0x12345678,103,0x89,0,{0x67,0,0x78,0x56,0x34,0x89,0,0x12}},
        {0x89abcdef,0x54321,0xf2,0x3,{0x21,0x43,0xef,0xcd,0xab,0xf2,0x35,0x89}}
    };
    for(unsigned i=0;i<sizeof cases/sizeof cases[0];i++){
        uint8_t out[10];memset(out,0xa5,sizeof out);
        ie_test_encode_descriptor(out+1,cases[i].base,cases[i].limit,cases[i].access,cases[i].flags);
        CHECK(!memcmp(out+1,cases[i].bytes,8));CHECK(out[0]==0xa5 && out[9]==0xa5);
    }
}
static void desc_invalid(void){
    CHECK_EQ(descriptors_bind_df_directory((PhysAddr){0x100000}),DESCRIPTOR_NOT_READY);
    CHECK_EQ(descriptors_init((VirtAddr){0x90001},(VirtAddr){0x3f0000}),DESCRIPTOR_INVALID_ARG);
    CHECK_EQ(descriptors_init((VirtAddr){0x90000},(VirtAddr){0x90000}),DESCRIPTOR_INVALID_ARG);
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
static void check_tss_bytes(const uint8_t *n, const uint8_t *d, uint32_t df_top)
{
    uint8_t normal[104]={0},df[104]={0};uint32_t esp0=0x90000,cr3=0x100000,eip=addr32(interrupt_double_fault_entry),flags=2,esp=df_top;
    memcpy(normal+4,&esp0,4);normal[8]=16;normal[102]=104;
    memcpy(df+28,&cr3,4);memcpy(df+32,&eip,4);memcpy(df+36,&flags,4);memcpy(df+56,&esp,4);
    for(unsigned offset=72;offset<=92;offset+=4)df[offset]=offset==76?8:16;
    df[102]=104;CHECK(!memcmp(n,normal,104));CHECK(!memcmp(d,df,104));
}
static void tss_init(void)
{
    uint8_t n[104], d[104];
    const uint32_t tops[] = {0x3f0000, 0x3f1000};
    for (unsigned i = 0; i < sizeof tops / sizeof tops[0]; ++i) {
        memset(n, 0xa5, sizeof n); memset(d, 0xa5, sizeof d);
        CHECK_EQ(ie_test_initialize_tss((VirtAddr){0x90000},
                  (VirtAddr){tops[i]},n,d),DESCRIPTOR_OK);
        check_tss_bytes(n,d,tops[i]);
    }
    CHECK_EQ(loads,0); CHECK_EQ(segs,0); CHECK_EQ(tr,0);
    CHECK(!descriptors_is_ready());
}
static void desc_boundaries(void){
    const unsigned bad[][2]={{0,0x3f0000},{0x91000,0x3f0000},{0x90000,0x200000},{0x90000,0x300000},{0x90000,0x401000}};
    for(unsigned i=0;i<sizeof bad/sizeof bad[0];i++)
        CHECK_EQ(descriptors_init((VirtAddr){bad[i][0]},(VirtAddr){bad[i][1]}),DESCRIPTOR_INVALID_ARG);
    iflag=1;CHECK_EQ(descriptors_init((VirtAddr){0x90000},(VirtAddr){0x3f0000}),DESCRIPTOR_BAD_STATE);CHECK_EQ(iflag,1);
    iflag=0;cr0=0x80000000;CHECK_EQ(descriptors_init((VirtAddr){0x90000},(VirtAddr){0x3f0000}),DESCRIPTOR_BAD_STATE);
    CHECK(!descriptors_is_ready());CHECK_EQ(loads,0);cr0=0;
    setup_desc();
    uint8_t *g=table(gdtr),*n=(void *)(uintptr_t)descbase(g+40),*d=(void *)(uintptr_t)descbase(g+48);
    check_tss_bytes(n,d,0x3f0000);
}
static void ctrl_repeat(void){
    setup_desc();CHECK_EQ(interrupts_init_early(),INTERRUPT_OK);
    uint8_t *g=table(idtr),old[2048];memcpy(old,g,sizeof old);
    CHECK_EQ(interrupts_init_early(),INTERRUPT_BAD_STATE);CHECK(!memcmp(old,g,sizeof old));
    CHECK_EQ(interrupts_register_syscall((VirtAddr){addr32(interrupt_test_entry)}),INTERRUPT_OK);
    memcpy(old,g,sizeof old);
    CHECK_EQ(interrupts_register_syscall((VirtAddr){addr32(interrupt_test_entry2)}),INTERRUPT_BAD_STATE);
    CHECK(!memcmp(old,g,sizeof old));
    pit_result=PIT_IO_ERROR;CHECK_EQ(interrupts_init_devices(),INTERRUPT_NOT_READY);
    CHECK_EQ(mask,0xffff);CHECK_EQ(iflag,0);CHECK_EQ(interrupts_start(),INTERRUPT_NOT_READY);
}
static void ctrl_order(void){
    CHECK_EQ(interrupts_start(),INTERRUPT_NOT_READY);CHECK_EQ(interrupts_init_devices(),INTERRUPT_NOT_READY);
    CHECK_EQ(interrupts_init_early(),INTERRUPT_NOT_READY);CHECK_EQ(iflag,0);CHECK_EQ(mask,0xffff);
}
static void ctrl_gates(void){
    setup_desc();CHECK_EQ(interrupts_init_early(),INTERRUPT_OK);CHECK_EQ(idtr.limit,2047);
    uint8_t *g=table(idtr);
    for(unsigned i=0;i<32;i++){uint8_t *p=g+i*8;CHECK_EQ(u16(p+2),i==8?0x30:8);CHECK_EQ(p[4],0);CHECK_EQ(p[5],i==8?0x85:0x8e);if(i==8){CHECK_EQ(u16(p),0);CHECK_EQ(u16(p+6),0);}else CHECK_EQ(u16(p)|((uint32_t)u16(p+6)<<16),addr32(interrupt_entry_table[i]));}
    for(unsigned i=32;i<256;i++)CHECK_EQ(u32(g+i*8)|u32(g+i*8+4),0);
    CHECK_EQ(interrupts_register_syscall((VirtAddr){0}),INTERRUPT_INVALID_ARG);CHECK_EQ(u32(g+0x80*8+4),0);
    CHECK_EQ(interrupts_register_syscall((VirtAddr){addr32(interrupt_test_entry)}),INTERRUPT_OK);
    CHECK_EQ(g[0x80*8+5],0xee);
    CHECK_EQ(interrupts_init_devices(),INTERRUPT_OK);CHECK_EQ(mask,0xffff);CHECK_EQ(iflag,0);
    for(unsigned i=32;i<48;i++){CHECK_EQ(g[i*8+5],0x8e);CHECK_EQ(u16(g+i*8+2),8);CHECK_EQ(u16(g+i*8)|((uint32_t)u16(g+i*8+6)<<16),addr32(interrupt_entry_table[i]));}
    CHECK_EQ(interrupts_start(),INTERRUPT_OK);CHECK_EQ(mask,0xfffc);CHECK_EQ(iflag,1);
}
static void irq_test(const char *mode){
    if(!strcmp(mode,"unregistered")||!strcmp(mode,"irq2")||!strcmp(mode,"accept-error"))CHECK_EQ(log_init(),LOG_OK);
    setup_ctrl(); reset_trace(); unsigned vector=0x21;
    if(!strcmp(mode,"irq0"))vector=0x20;
    if(!strcmp(mode,"unregistered")){vector=0x23;mask&=~(1u<<3);observe_log_order=true;}
    if(!strcmp(mode,"spurious7")){vector=0x27;accept=false;}
    if(!strcmp(mode,"spurious15")){vector=0x2f;accept=false;}
    if(!strcmp(mode,"nested"))nested=true;
    if(!strcmp(mode,"irq2") || !strcmp(mode,"accept-error")){
        vector=!strcmp(mode,"irq2")?0x22:0x21;
        accept_error=vector==0x21; expect_halt=true;
        if(!setjmp(halt_env)){
            InterruptFrame bad={.cs=8,.vector=vector};
            interrupt_dispatch(&bad); CHECK(0);
        }
        CHECK_EQ(halted,1); CHECK_EQ(eoi_count,0); CHECK_EQ(key_count,0); return;
    }
    InterruptFrame f={.cs=8,.vector=vector};
    interrupt_dispatch(&f); CHECK_EQ(iflag,0);
    if(vector==0x20){CHECK_EQ(timer_get_ticks().value,1);CHECK(!strcmp(trace,"a0"));}
    else if(vector==0x23){CHECK_EQ(eoi_count,1);CHECK(strstr(trace,"amLe"));CHECK(mask&(1u<<3));}
    else if(!accept){CHECK_EQ(eoi_count,0);CHECK_EQ(key_count,0);CHECK(!strcmp(trace,"a"));}
    else {CHECK_EQ(key_count,1);CHECK_EQ(eoi_count,nested?2:1);CHECK(strstr(trace,nested?"a+Ka0-1":"a+K-1"));if(nested)CHECK_EQ(timer_get_ticks().value,1);}
}
void ie_test_snapshot_hook(unsigned attempt){
    (void)attempt;
    if(inject_wraps){unsigned saved=iflag; iflag=0; timer_irq(); inject_wraps--; if(inject_wraps) ie_test_seed_ticks(7,UINT32_MAX); iflag=saved;}
}
static void error_test(const char *s){
    CHECK_EQ(log_init(),LOG_OK);
    if(strcmp(s,"timer-before-init")&&strcmp(s,"timer-preinit"))setup_ctrl();
    expect_halt=true;reset_trace();mask_attempts=0;
    if(!setjmp(halt_env)){
        if(!strcmp(s,"timer-before-init")||!strcmp(s,"timer-preinit"))timer_irq();
        else {
            unsigned v=0x30;
            if(!strcmp(s,"mask-error")){v=0x23;mask&=~(1u<<3);mask_error=true;}
            if(!strcmp(s,"eoi-error")){v=0x20;eoi_error=true;}
            InterruptFrame f={.cs=8,.vector=v};interrupt_dispatch(&f);
        }
        CHECK(0);
    }
    CHECK_EQ(halted,1);CHECK_EQ(iflag,0);CHECK_EQ(eoi_count,eoi_error?1:0);
    CHECK_EQ(mask_attempts,mask_error?1:0);
    if(mask_error)CHECK(!(mask&(1u<<3)));
}
static void log_positions(void){
    CHECK_EQ(log_init(),LOG_OK);serial_count=vga_count=0;iflag=1;
    char msg[161];memset(msg,'L',sizeof msg);
    log_emergency(msg,(ByteCount){159});CHECK_EQ(vga_count,159);
    log_emergency("XY",(ByteCount){2});CHECK_EQ(vga_indices[159],1999);CHECK_EQ(vga_indices[160],1840);
    CHECK_EQ(vga_cells[159],0x4f58);CHECK_EQ(vga_cells[160],0x4f59);
    vga_count=serial_count=0;
    log_emergency(msg,(ByteCount){160});CHECK_EQ(vga_count,160);
    log_emergency(msg,(ByteCount){161});CHECK_EQ(vga_count,320);
    CHECK_EQ(iflag,1);
}
static void fault_record_test(bool pf){
    CHECK_EQ(log_init(),LOG_OK);
    char *page=mmap(NULL,8192,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    CHECK(page!=MAP_FAILED);CHECK(!mprotect(page+4096,4096,PROT_NONE));
    InterruptFrame *f=(void *)(page+4096-sizeof *f);
    *f=(InterruptFrame){.vector=pf?14:6,.error_code=pf?2:0,.cs=8,
        .eip=0x12345678,.eax=0x11223344,.eflags=2,.ds=16,.es=16};
    InterruptFrame original=*f;expect_halt=true;
    if(!setjmp(halt_env)){fault_dispatch(f);CHECK(0);}
    CHECK_EQ(halted,1);CHECK_EQ(eoi_count,0);CHECK_EQ(cr2_reads,pf?1:0);
    if(pf)CHECK(trace[0]=='C');
    /* The source is now inaccessible: snapshot must be value-owned. */
    CHECK(!mprotect(page,4096,PROT_NONE));CHECK(ie_test_fault_snapshot);
    IeTestFaultSnapshot r={0};CHECK(ie_test_fault_snapshot(&r));
    CHECK(!memcmp(&r.frame,&original,sizeof original));CHECK_EQ(r.cpl,0);
    CHECK(!r.has_user_tail);CHECK_EQ(r.user_esp,0);CHECK_EQ(r.user_ss,0);CHECK_EQ(r.has_cr2,pf);CHECK_EQ(r.cr2,pf?0xdead0000:0);
    CHECK(!munmap(page,8192));
}
static void user_fault_no_scheduler(void){
    struct { InterruptFrame frame; uint32_t esp,ss; } user={
        {.vector=6,.error_code=0,.eip=0x400000,.cs=0x1b},0x800000,0x23};
    CHECK_EQ(log_init(),LOG_OK);expect_halt=true;iflag=0;
    if(!setjmp(halt_env)){fault_dispatch(&user.frame);CHECK(0);}
    CHECK_EQ(halted,1);CHECK_EQ(cr2_reads,0);CHECK_EQ(eoi_count,0);
    CHECK(ie_test_fault_snapshot);IeTestFaultSnapshot r={0};CHECK(ie_test_fault_snapshot(&r));
    CHECK(!memcmp(&r.frame,&user.frame,sizeof user.frame));CHECK_EQ(r.cpl,3);
    CHECK(r.has_user_tail && !r.has_cr2);CHECK_EQ(r.user_esp,0x800000);CHECK_EQ(r.user_ss,0x23);CHECK_EQ(r.cr2,0);
    user.frame.eip=0;CHECK(ie_test_fault_snapshot(&r));CHECK_EQ(r.frame.eip,0x400000);
}
static void panic_reentry_test(void){
    CHECK_EQ(log_init(),LOG_OK);serial_count=vga_count=0;expect_halt=true;reenter_panic=true;
    if(!setjmp(halt_env)){kernel_panic("first",NULL);CHECK(0);}
    CHECK_EQ(halted,1);CHECK_EQ(iflag,0);CHECK(!reenter_panic);
    CHECK(serial_count>0 && serial_count<=512);CHECK(vga_count<=512);
}
static void df_test(void){
    CHECK_EQ(log_init(),LOG_OK);expect_halt=true;serial_count=vga_count=0;
    if(!setjmp(halt_env)){fault_double_fault();CHECK(0);}
    CHECK_EQ(halted,1);CHECK_EQ(eoi_count,0);CHECK_EQ(cr2_reads,0);
    CHECK(serial_count>0 && serial_count<=512);CHECK(vga_count<=512);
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
    iflag=0;ie_test_seed_ticks(6,UINT32_MAX);inject_wraps=2;fallback_calls=0;
    CHECK_EQ(timer_get_ticks().value,UINT64_C(8)<<32);CHECK_EQ(inject_wraps,0);CHECK_EQ(fallback_calls,1);CHECK_EQ(iflag,0);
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
static void panic_test(unsigned vector){
    CHECK_EQ(log_init(),LOG_OK); reset_trace(); serial_count=vga_count=0; serial_fail=true; expect_halt=true; iflag=1;
    if(!setjmp(halt_env)){
        if(vector){iflag=0;InterruptFrame f={.vector=vector,.error_code=vector==14?2:0,.eip=0x12345678,.cs=8};fault_dispatch(&f);}
        else {static char reason[700];memset(reason,'R',sizeof reason-1);kernel_panic(reason,NULL);}
        CHECK(0);
    }
    CHECK_EQ(halted,1);CHECK(serial_count<=512);CHECK(vga_count<=512);CHECK(serial_count>0);
    if(vector==14){CHECK_EQ(cr2_reads,1);CHECK(trace[0]=='C');} else CHECK_EQ(cr2_reads,0);
}
int main(int argc,char **argv){
    CHECK(argc==2);const char *s=argv[1];
    if(!strcmp(s,"gdt-encode"))gdt_encode();
    else if(!strcmp(s,"desc-invalid"))desc_invalid();
    else if(!strcmp(s,"tss-init"))tss_init();
    else if(!strcmp(s,"desc-layout"))desc_layout();
    else if(!strcmp(s,"desc-boundaries"))desc_boundaries();
    else if(!strcmp(s,"ctrl-repeat"))ctrl_repeat();
    else if(!strcmp(s,"ctrl-order"))ctrl_order();
    else if(!strcmp(s,"ctrl-gates"))ctrl_gates();
    else if(!strcmp(s,"timer"))timer_test(false);
    else if(!strcmp(s,"timer-fail"))timer_test(true);
    else if(!strcmp(s,"timer-rollover"))timer_rollover();
    else if(!strcmp(s,"log"))log_test(false);
    else if(!strcmp(s,"log-fail"))log_test(true);
    else if(!strcmp(s,"log-positions"))log_positions();
    else if(!strcmp(s,"df-direct"))df_test();
    else if(!strcmp(s,"fault-record-pf"))fault_record_test(true);
    else if(!strcmp(s,"fault-record-ud"))fault_record_test(false);
    else if(!strcmp(s,"panic-reentry"))panic_reentry_test();
    else if(!strcmp(s,"fault-user-unready"))user_fault_no_scheduler();
    else if((!strcmp(s,"timer-before-init")||!strcmp(s,"timer-preinit"))||!strcmp(s,"mask-error")||!strcmp(s,"eoi-error")||!strcmp(s,"unsupported-vector")||!strcmp(s,"bad-vector"))error_test(s);
    else if(!strcmp(s,"panic"))panic_test(false);
    else if(!strcmp(s,"fault"))panic_test(14);
    else if(!strcmp(s,"fault-ud"))panic_test(6);
    else irq_test(s);
    printf("PASS %s\n",s);return 0;
}
