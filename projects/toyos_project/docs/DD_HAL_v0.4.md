# ToyOS v0.4 — HAL 상세 설계서

**문서 상태:** 설계 확정 / TODO-03 구현 및 통합 검증 예정  
**대상:** 32-bit x86, 단일 프로세서, BIOS 기반 PC/QEMU  
**개정일:** 2026-12-29  
**관련 문서:** [공통 상세 설계](DD_v0.4.md) · [아키텍처 설계](AD_v0.4.md) · [공개 인터페이스](INTERFACES_v0.4.md) · [설계 결정 이력](DECISIONS_v0.4.md)

본 문서는 L1 HAL의 책임, 목표 인터페이스, 하드웨어 제어 절차, 실행 문맥 제약 및 검증 조건을 정의한다. 기존 코드와 API 색인은 이행 전 후보 상태이며 본 문서의 목표 계약이 구현 기준이다. Bootloader의 주요 구현은 완료되었으나 HAL과의 통합 부팅 검증은 수행되지 않았다. 본 문서의 알고리즘과 설정값은 구현 명세이며 실행 결과를 의미하지 않는다.

## 1. 설계 목적 및 시스템 내 역할

Hardware Abstraction Layer(HAL)는 CPU 명령과 장치별 레지스터 접근을 공통 인터페이스로 캡슐화하는 하위 계층이다. 상위 L2 Core는 하드웨어를 직접 제어하는 대신 HAL의 인터페이스를 사용하여 자원 관리와 실행 정책을 구현한다. 예를 들어 Paging Manager는 페이지 테이블의 내용과 수명을 소유하지만, CPU가 해당 테이블을 사용하도록 CR3를 변경하는 동작은 CPU HAL이 담당한다.

이러한 분리는 장치별 제어 코드의 중복을 제거하고, 상위 컴포넌트가 특정 레지스터 배치나 제어 명령에 결합되는 것을 방지한다. HAL은 스케줄러, PCB, 동적 메모리 할당기, blocking lock, 파일 시스템에 의존하지 않는다. 따라서 초기 부팅 및 긴급 진단 경로에서도 필요한 기본 기능을 호출할 수 있다.

### 1.1 대표 동작: 주기적 인터럽트와 선점

~~~mermaid
flowchart TD
  A["L2 Timer Manager: 200Hz 설정 요청"] --> B["L1 PIT HAL: divisor 및 장치 설정"]
  B --> C["PIT → PIC → CPU: 약 5ms마다 IRQ0"]
  C --> D["L2 Interrupt Manager: 분배 / Timer: tick 갱신"]
  D --> E["L1 PIC HAL: EOI"]
  E --> F["L2 Scheduler: 안전 지점에서 전환 여부 판단"]
  F --> G["L1 CPU HAL: 필요한 경우 CR3 변경"]
~~~

PIT는 주기 신호만 생성한다. PIC가 해당 신호를 CPU에 전달하면 Interrupt Manager가 IRQ0 처리기를 호출하고 Timer Manager가 시간 정보를 갱신한다. Scheduler는 이 정보를 사용하여 실행 시간과 선점 필요성을 결정한다. 실제 문맥 전환은 정상 IRQ의 EOI(End of Interrupt) 처리와 실행 문맥 검증이 끝난 뒤 수행한다. HAL은 이 과정에서 프로세스 선택이나 tick 계수에 관여하지 않는다.

### 1.2 적용 범위

| 범위 | 내용 |
|---|---|
| CPU | GDT/IDT/TR/segment 적용, CR0/CR2/CR3, TLB, IF, idle/halt |
| 동시성 | IRQ 상태 토큰, 32-bit atomic primitive |
| I/O | x86 isolated port I/O 8/16bit |
| 주변장치 | 8259A 호환 PIC, 8253/8254 호환 PIT, VGA text mode, 16550 호환 COM1 |
| 제외 | APIC/SMP, DMA, 장치 자동 탐색, Scheduler 정책, ATA 읽기/쓰기 및 flush (별도 DD) |

대상 CPU는 32-bit x86의 non-PAE 4KiB paging, WP 및 INVLPG를 지원하는 QEMU CPU를 전제로 한다. 컴파일러의 -march=i386 설정은 C 코드 생성 기준이며 실제 80386 하드웨어 지원을 뜻하지 않는다. 기존 Timer 정책인 200Hz(명목 5ms), PGE 비활성 및 supervisor write protection(CR0.WP)은 유지한다. 별도 기술 검증이 필요한 하위 장치별 선택은 본문에서 구현 기본값으로 명시한다.

## 2. 승인된 설계 결정

| ID | 선택 | 결과 및 이유 |
|---|---|---|
| HAL-DD-01 | B | cpu.h+cpu_control.h, port_io.h+port_io_ext.h, pic.h+pic_control.h 기능별 통합. 중복 선언/호환 헤더를 장기 유지하지 않는다. 모든 사용처와 manifest를 함께 갱신한다. |
| HAL-DD-02 | B | CPU 직접 명령은 NASM, 조합 로직/검증은 C. 기존 GCC atomic load/store 내장 함수는 유지. |
| HAL-DD-03 | B | L2 Descriptor Manager가 Runtime GDT/TSS(DF 포함)를 소유하고 검증. HAL은 GDTR/TR/segment를 적용한다. |
| HAL-DD-04 | E | HAL은 IRQ 토큰과 IF 제어만 제공. 전역 중첩 카운터 없음. Scheduler는 실행 문맥별 선점 상태, Interrupt Manager는 IRQ 진입/중첩, Lock Manager는 대기/락 상태를 관리. |
| HAL-DD-05-1 | C | PIC HAL 내부에서 IRQ-save 기반 RMW 보호 및 Master/Slave Cascade 관리. IRQ2는 Cascade 전용. |
| HAL-DD-05-2 | B | L2 Timer가 목표 FrequencyHz 전달, HAL에서 divisor 계산. 기존 200Hz 요청 유지. |
| HAL-DD-06 | B | Serial 출력은 제한 횟수 polling, 실패 enum 반환. Heap/Lock/Scheduler/Timer 독립. |

## 3. 컴포넌트 구조 및 의존성

![HAL 컴포넌트 구조](uml/v0.4/hal_components.svg)

[Component diagram (SVG)](uml/v0.4/hal_components.svg) · [PlantUML](uml/v0.4/hal_components.puml)

컴포넌트 관계는 일반 함수 호출과 하드웨어에 의한 비동기 제어 전달로 구분한다. L2에서 L1로의 호출은 단방향이며, IRQ/exception에 의한 CPU의 L2 진입은 HAL의 상위 계층 역호출을 의미하지 않는다. L1 내부의 PIC/PIT/UART/VGA는 Port I/O를 사용하고, PIC와 UART의 짧은 공유 하드웨어 접근은 CPU의 IRQ 상태 제어를 사용한다.

| HAL 컴포넌트 | 제공 기능 | 주요 호출자 | 상위 소유권 및 제약 |
|---|---|---|---|
| CPU / IRQ | descriptor 적용, control register, IF, TLB | Descriptor, Paging, Interrupt, Scheduler, Lock Manager | 테이블·스택·프로세스의 수명은 L2 |
| Atomic | load/store/exchange | Lock 및 L2 Manager | 정렬된 값의 수명과 동기화 정책은 호출자 |
| Port I/O | byte/word 입출력 | PIC, PIT, UART, VGA, 추후 ATA | 장치 프로토콜은 장치 소유 모듈 |
| PIC | mask/cascade, IRQ 수락 검사, EOI | Interrupt Manager | IRQ handler 연결 및 활성화 정책은 L2 |
| PIT | 목표 주파수에 따른 channel 0 설정 | Timer Manager | tick 계수와 재스케줄 요청은 L2 |
| VGA | 화면 셀·커서 접근 | Console | 문자열·스크롤·출력 직렬화는 L2 |
| Serial | 초기화, 제한된 byte 전송 | Console/Panic | 로그 순서·형식·fallback은 L2 |

### 3.1 실행 및 자원 소유권

- L2 Descriptor Manager는 Runtime GDT/TSS 및 Double Fault용 TSS를 보유하며, Interrupt Manager는 IDT와 interrupt frame/IRQ depth를 관리한다.
- Paging/PTM은 주소 공간과 매핑 및 TLB 동기화 시점을, Scheduler/Context는 다음 실행 문맥과 선점 상태를 결정한다. Scheduler의 ESP0 변경은 Descriptor Manager의 공개 API를 경유한다.
- Lock Manager가 blocking 및 ownership을 관리한다. HAL에 lock wait queue 또는 전역 IRQ nesting count를 두지 않는다.
- PIC/PIT/UART 레지스터의 직접 접근은 해당 HAL 내부에 한정한다. 예외 및 NMI 경로는 일반 PIC 마스크 갱신을 호출하지 않는다.

## 4. 소스 구조·ABI·Port I/O

### 4.1 소스 및 인터페이스 이행

| 기존 파일 | 목표 파일 및 조치 |
|---|---|
| cpu.h + cpu_control.h | cpu.h 통합; NASM CPU routine 및 typed C wrapper |
| port_io.h + port_io_ext.h | port_io.h / port_io.asm 통합 |
| pic.h + pic_control.h | pic.h / pic.c 통합; 신규 오류 반환 |
| atomic.h | 기존 GCC builtin 및 CPU exchange 유지 |
| pit.h, serial.h | pit.c, serial.c 실제 구현 |
| vga_hw.h/.c | 기존 구현 보존, 매핑/호출 계약 확정 |
| ata.h | 별도 ATA/Block 설계까지 후보 유지 |

헤더 통합 시 모든 include, 호출부, stub, 빌드 manifest 및 공개 API 색인을 동일한 변경 단위에서 갱신한다. 제거된 헤더의 중복 정의 또는 장기 호환 계층은 유지하지 않는다. 기존 이미지를 구동하는 이행 경로는 새 API 연결 후에 제거한다.

### 4.2 C–NASM ABI

| 항목 | 명세 |
|---|---|
| 호출 규약 | i386 cdecl; 기존 Makefile의 32-bit, freestanding, 4-byte stack boundary 규약 유지 |
| 인자 | 함수 진입 시 반환 주소 [ESP], 첫 scalar 인자 [ESP+4], 다음 [ESP+8]; push 이후 오프셋 보정 |
| 반환 | scalar EAX; 8/16-bit 읽기는 MOVZX로 상위 비트 제거 |
| 보존 | EBX, ESI, EDI, EBP 및 호출자 스택 균형; EAX, ECX, EDX는 caller-saved |
| 실행 환경 | Ring0; DF=0을 C 진입·반환 시 유지; 새 libc/동적 runtime 의존 금지 |
| 타입 | PhysAddr, VirtAddr, FrequencyHz는 common/values.h의 32-bit .value 멤버를 가진 C 값 타입; IrqState도 C 값 타입 |

구조체의 C ABI와 NASM scalar 반환을 혼용하지 않는다. CPU 제어용 내부 NASM 함수는 uint32_t 또는 포인터 등의 scalar 인자를 사용하며, 구조체 변환은 C wrapper가 담당한다. 특히 PhysAddr 반환 함수와 IrqState 반환 함수는 NASM에서 직접 C 구조체 반환 ABI를 가정하지 않는다. 일반 외부 함수 호출 및 필요 시 compiler memory barrier로 IRQ 임계구역의 메모리 접근 재배치를 제한한다.

### 4.3 Port I/O 목표 공개 API

~~~c
uint8_t  inb(uint16_t port);
void     outb(uint16_t port, uint8_t value);
uint16_t inw(uint16_t port);
void     outw(uint16_t port, uint16_t value);
~~~

| API | NASM 핵심 동작 |
|---|---|
| inb | DX=[ESP+4] 하위 16bit; IN AL,DX; MOVZX EAX,AL; RET |
| outb | DX=[ESP+4] 하위 16bit; AL=[ESP+8] 하위 8bit; OUT DX,AL; RET |
| inw | DX=[ESP+4] 하위 16bit; IN AX,DX; MOVZX EAX,AX; RET |
| outw | DX=[ESP+4] 하위 16bit; AX=[ESP+8] 하위 16bit; OUT DX,AX; RET |

호출은 장치 상태의 해석이나 timeout 검사를 포함하지 않는다. 장치별 의미는 해당 HAL이 해석한다. 16-bit I/O는 후속 ATA PIO를 위한 기반이며 ATA 전송 기능을 포함하지 않는다.

## 5. CPU 제어 및 동시성

### 5.1 공개 목표 인터페이스

~~~c
void cpu_load_gdt(const void *descriptor);
void cpu_load_idt(const void *descriptor);
void cpu_load_tr(uint16_t selector);
void cpu_load_segments(uint16_t code, uint16_t data);

uint32_t cpu_read_cr0(void);
unsigned cpu_read_cr2(void);
PhysAddr cpu_read_cr3(void);
void cpu_set_cr3(PhysAddr directory);
void cpu_reload_cr3(void);
void cpu_enable_paging_wp(void);
void cpu_invlpg(VirtAddr address);

typedef struct { uint32_t was_enabled; } IrqState;
IrqState cpu_irq_save_disable(void);
void cpu_irq_restore(IrqState state);
void cpu_irq_enable(void);
void cpu_irq_disable(void);
void cpu_idle_wait(void);
_Noreturn void cpu_halt_forever(void);

unsigned cpu_atomic_exchange(volatile unsigned *address, unsigned value);
~~~

모든 함수는 Ring0에서 실행한다. void CPU 명령의 전제 조건은 호출자가 검증한다. 잘못된 selector, 주소 또는 descriptor에 의해 발생하는 CPU exception을 일반 오류 반환으로 변환하지 않는다.

### 5.2 Descriptor 적용

GDT는 segment 및 TSS descriptor를 저장하고, IDT는 예외와 IRQ의 진입점을 정의한다. TSS는 Ring3에서 Ring0으로 전환할 때 필요한 커널 스택(SS0:ESP0) 및 비상 Double Fault 처리 정보를 제공한다. HAL은 테이블의 내용을 직접 생성하거나 수정하지 않는다.

32-bit GDTR/IDTR operand는 packed 6-byte 구조체이다.

~~~c
typedef struct __attribute__((packed)) {
    uint16_t limit;   /* table length in bytes - 1 */
    uint32_t base;    /* linear address */
} DescriptorPointer32;
_Static_assert(sizeof(DescriptorPointer32) == 6, "GDTR/IDTR operand");
~~~

| 함수 | 명령 및 순서 | 전제/후조건 |
|---|---|---|
| cpu_load_gdt | 포인터를 레지스터에 로드; LGDT [reg] | Boot, IF=0, valid GDT; 기존 segment cache는 별도 reload 필요 |
| cpu_load_idt | 포인터 로드; LIDT [reg] | IF=0; 유효한 entry/limit, 테이블 메모리 지속 보유 |
| cpu_load_tr | selector의 하위 16bit로 LTR | IF=0, present/available 32-bit TSS descriptor; CPU가 busy bit를 설정 |
| cpu_load_segments | 전달받은 code selector로 32-bit far transfer 수행; DS/ES/FS/GS/SS에 data selector 적용 | Boot, IF=0; 동일한 현재 커널 코드·스택 주소가 새 세그먼트에서도 유효; 기존 ESP 유지 |

Far transfer는 새 CS selector와 함수 내부 continuation EIP를 사용한다. 동적 selector를 적용할 경우 32-bit far return frame을 조립하여 RETF한 뒤 기존 호출 프레임으로 정상 RET하는 방식이 가능하다. SS 변경 시 기존 ESP가 새 SS에서도 유효하며, 세그먼트 reload 루틴은 별도 스택으로 재초기화하지 않는다. 정확한 runtime selector, GDT/TSS layout과 DF task-gate 설정은 후속 Descriptor/Interrupt DD의 책임이다.

DescriptorPointer32는 LGDT/LIDT 명령이 반환할 때까지 유효해야 하고, base가 가리키는 GDT/IDT와 TSS는 CPU 참조가 종료될 때까지 보존한다. Paging 활성화 후에도 해당 선형 주소가 매핑되어 있어야 한다.

기존 cpu_set_tss_esp0 후보는 HAL에서 제거한다. 목표 행위인 descriptors_set_tss_esp0는 L2 소유 API이며, 구체 시그니처 및 오류 정책은 해당 DD에서 확정한다. Context Switch 시 IF=0에서 다음 kernel stack의 유효성과 매핑을 검증하고 실제 TSS의 ESP0를 업데이트한다.

### 5.3 Paging 제어

| 기능 | 구현 절차 | 계약 |
|---|---|---|
| cpu_read_cr0 / cpu_read_cr2 | MOV EAX,CR0 / MOV EAX,CR2 | 변경 없음; CR2는 Page Fault 선형 주소로 L2가 즉시 캡처 |
| cpu_read_cr3 | scalar MOV EAX,CR3; C wrapper에서 directory 주소를 0xFFFFF000으로 추출 | 비-PAE 4KiB 정렬 directory의 물리 주소 반환 |
| cpu_set_cr3 | directory.value를 scalar로 전달; MOV CR3,reg | IF=0; 유효한 4KiB 정렬 물리 주소, PWT/PCD=0 구현 기본값; non-global TLB 갱신 |
| cpu_reload_cr3 | MOV reg,CR3; MOV CR3,reg | 현재 주소 공간 재적재, non-global invalidation; 초기화/매핑 동기화 책임 L2 |
| cpu_enable_paging_wp | MOV EAX,CR0; OR EAX,0x80010000; MOV CR0,EAX | PE=1; PG(bit31)과 WP(bit16) 설정, 나머지 비트 보존 |
| cpu_invlpg | 전달된 선형 주소를 레지스터에 로드; INVLPG [reg] | 현재 주소 공간 내 해당 주소 변환 무효화; L2가 매핑 변경과 수명 동기화 |

CR3에 설정하는 주소는 페이지 디렉터리의 **물리 주소**, INVLPG의 피연산자는 무효화하려는 **선형 주소**이다. Paging 활성화 전에 현재 EIP/ESP, 런타임 GDT/IDT/TSS, 필수 예외 처리 코드 및 진단 MMIO가 목표 주소 공간에서 유효해야 한다. 이후 Context Switch에서도 공통 커널 매핑과 실행 중인 스택을 보존하는 전환 계약을 적용한다. CR0.WP 설정은 supervisor mode에서도 read-only page에 대한 쓰기를 제한하기 위한 것이다. PGE 비활성 정책을 유지하므로 CR3 변경의 non-global flush에 의존할 수 있다.

### 5.4 IRQ 상태 토큰

![IRQ 자원 보호 시퀀스](uml/v0.4/hal_irq_sequence.svg)

IF(Interrupt Flag)는 CPU가 maskable hardware IRQ를 수락할 수 있는지를 나타낸다. IRQ 제한 전의 상태를 보존하면 이미 IRQ가 제한된 부팅·IRQ·중첩 임계구역을 안전하게 호출할 수 있다.

~~~text
irq_save_disable_raw():
    PUSHFD; POP EAX
    CLI
    EAX = (EAX & 0x200) >> 9
    return EAX                  // 0 또는 1

irq_restore_raw(was_enabled):
    if was_enabled == 1: STI
    else: CLI
    return
~~~

위 raw 함수는 내부 scalar NASM 인터페이스이며, C wrapper는 raw 결과를 IrqState.was_enabled에 저장하여 반환한다. Restore는 해당 값만 사용하며 나머지 EFLAGS를 POPFD로 복원하지 않는다. 토큰은 API가 생성한 0/1 값만 허용하고 같은 실행 문맥의 LIFO 범위에서 1회 소비한다. 정상 경로 및 오류 경로에서 반드시 복원해야 한다.

| 토큰 중첩 예 | 저장 결과 | 작업 종료 후 IF |
|---|---:|---:|
| 외부 scope 진입 (IF=1) | 1 | 처음에는 0 |
| 내부 scope 진입 (IF=0) | 0 | 내부 restore 후 0 |
| 외부 scope restore | 1 소비 | 1 |

CLI는 NMI나 CPU exception을 차단하지 않으며, 장치 자체의 PIC mask를 바꾸지도 않는다. save/disable 경계는 동일 CPU의 maskable IRQ에 대한 짧은 임계구역에 사용한다.

### 5.5 Scheduler 및 IRQ 실행 문맥 계약

| 문맥 | 제약 |
|---|---|
| Boot | 필수 초기화 완료 전 IF=0 |
| 일반 Process 임계구역 | IRQ token 지역 보존; 명시적 blocking/switch 금지 |
| Scheduler blocking 전환 | 대기 조건 확인·등록·BLOCKED 전이의 원자성 확보; 기존 실행 문맥의 token은 해당 kernel stack에 보존, 재개 계약에서 정확히 한 번 복원 |
| IRQ/Exception | IRQ depth와 interrupt frame은 L2가 관리; blocking 금지; IRET의 EFLAGS 복원과 일반 IRQ token 복원을 중복 적용하지 않음 |
| Panic | IF=0 유지; lock/heap/FS 사용 금지; 최소 진단 후 halt |

Scheduler는 실행 문맥별 preempt_count와 resched_pending을 관리한다. 기존 scheduler_block_current의 uint32_t irq_flags 후보는 전환 구현 시 IrqState의 명시적 소유권 및 소비 계약과 정합화해야 하며, 임의로 구조체를 scalar flags로 해석하지 않는다. IRQ 제한은 전역 선점 제한 또는 lock 소유권을 대체하지 않는다. Preemption을 제한한 상태에서도 IRQ 처리와 재스케줄 요청 기록이 가능하다. IRQ 경로의 실제 전환은 정상 EOI 처리 및 L2의 안전 지점 검증 이후에 허용한다.

Idle 진입은 Scheduler가 실행 가능한 작업 및 대기 조건을 IF=0에서 검증한 뒤 호출한다. cpu_idle_wait는 NASM에서 STI와 HLT를 인접한 명령으로 실행한 후 RET하여 maskable IRQ에 대한 lost-wakeup 창을 줄인다. 반환 시 IF를 다시 원래 값으로 복원하는 함수가 아니며 Scheduler가 이후 상태를 관리한다. cpu_halt_forever는 CLI 후 HLT의 반복 루프로 구성하며 return하지 않는다.

### 5.6 Atomic primitive

~~~c
unsigned atomic_load_relaxed(const unsigned *p);
unsigned atomic_load_acquire(const unsigned *p);
void atomic_store_release(unsigned *p, unsigned value);
unsigned cpu_atomic_exchange(volatile unsigned *address, unsigned value);
~~~

기존 atomic.h의 static inline GCC __atomic_load_n / __atomic_store_n을 그대로 사용한다. Relaxed는 데이터의 원자적 읽기만, acquire/release는 게시된 공유 데이터의 관측 순서를 지원한다. exchange는 x86의 메모리 operand XCHG로 구현한다. 예: EDX=address, EAX=value, XCHG [EDX],EAX, RET. 반환값은 교환 직전 값이다. 메모리 operand XCHG는 별도 LOCK prefix 없이 atomic read-modify-write가 된다.

호출자는 유효한 4-byte 정렬 32-bit 객체와 수명을 보장한다. HAL은 lock 소유자 식별, 대기 큐, 우선순위 상속을 구현하지 않는다. 빌드 후 외부 libatomic 심볼을 새로 요구하지 않는지 확인한다.

## 6. PIC (Programmable Interrupt Controller)

PIC HAL은 8259A 호환 Master/Slave의 interrupt 전달 제어를 캡슐화한다. PIC mask는 개별 IRQ 라인의 허용 여부를 지정하며 CPU IF와 별개이다. 각 장치 handler 설치 및 IRQ 허용 시점은 Interrupt Manager 소유이다.

### 6.1 공개 인터페이스 및 반환 규약

~~~c
typedef enum {
    PIC_OK = 0,
    PIC_INVALID_ARG = -1,
    PIC_NOT_IMPLEMENTED = -127
} PicResult;
void pic_init_masked(void);
PicResult pic_mask_irq(uint8_t irq);
PicResult pic_unmask_irq(uint8_t irq);
PicResult pic_accept_irq(uint8_t irq, bool *accepted);
PicResult pic_eoi(uint8_t irq);
uint16_t pic_read_mask(void);
~~~

유효 IRQ는 0..15 중 2를 제외한다. IRQ2는 Slave cascade 전용이며 개별 외부 호출 입력으로 허용하지 않는다. pic_accept_irq의 null output pointer 및 범위 오류는 PIC_INVALID_ARG를 반환하고 포트 또는 출력 인자를 변경하지 않는다. PIC_NOT_IMPLEMENTED는 이행 중 stub 전용이다.

### 6.2 레지스터 및 초기화

| 역할 | Master | Slave |
|---|---:|---:|
| Command / ISR·IRR | 0x20 | 0xA0 |
| Data / IMR(Interrupt Mask Register) | 0x21 | 0xA1 |
| IRQ 범위 | 0–7 | 8–15 |
| Vector base | 0x20 | 0x28 |

기존 BIOS의 vector 범위는 x86 CPU exception 범위와 충돌할 수 있으므로 0x20..0x2F로 remap한다. 초기 상태는 IF=0이며 PIT 등 개별 IRQ는 이후 L2가 허용한다.

| 순서 | 동작 | Master 값 | Slave 값 |
|---:|---|---:|---:|
| 1 | Data: 기존 IRQ 차단 | 0xFF | 0xFF |
| 2 | Command: ICW1 (초기화, edge, cascade, ICW4 사용) | 0x11 | 0x11 |
| 3 | Data: ICW2 (vector base) | 0x20 | 0x28 |
| 4 | Data: ICW3 (cascade 연결) | 0x04 | 0x02 |
| 5 | Data: ICW4 (8086 mode, normal EOI) | 0x01 | 0x01 |
| 6 | Data: 최종 IMR (all masked) | 0xFF | 0xFF |

각 단계는 Master 이후 Slave 순서로 기록한다. 대상 PC/QEMU의 legacy I/O 타이밍에 맞게 필요 시 내부 I/O delay를 삽입한다(구현 기본값). 최종 IMR은 0xFFFF이며 IF는 변경하지 않는다. 초기화는 장치 존재의 일반적인 오류 검출을 제공하지 않는 void 계약을 유지한다.

### 6.3 마스크 갱신과 Cascade 불변조건

Master IRQ2는 Slave에서 들어온 interrupt를 전달하는 연결선이다. Slave의 IRQ 하나라도 허용되면 Master IRQ2도 허용되어야 한다. 이러한 하드웨어 구조를 상위 호출자에게 노출하지 않도록 두 IMR을 HAL에서 함께 갱신한다.

**불변조건:** (Master IMR & 0x04) != 0 인 경우와 Slave IMR == 0xFF 인 경우가 항상 일치한다. 다른 IRQ mask bit는 변경하지 않는다.

~~~text
update_mask(irq, masked):
    if irq > 15 or irq == 2: return PIC_INVALID_ARG
    state = cpu_irq_save_disable()
    master = inb(0x21)
    slave  = inb(0xA1)

    if irq < 8:
        bit = 1 << irq
        master = masked ? (master | bit) : (master & ~bit)
        outb(0x21, master)
    else:
        bit = 1 << (irq - 8)
        slave = masked ? (slave | bit) : (slave & ~bit)
        outb(0xA1, slave)
        if slave == 0xFF:
            master = master | 0x04
        else:
            master = master & ~0x04
        outb(0x21, master)

    cpu_irq_restore(state)
    return PIC_OK
~~~

8-bit IMR 연산은 정수 승격 후 최종 byte 폭으로 축소한다. read-modify-write와 두 레지스터 갱신 전 구간을 동일 IRQ scope로 보호한다. Slave 설정을 먼저 반영한 뒤 master cascade를 갱신한다. 초기 상태에서 IRQ10을 허용하면 slave 0xFB, master 0xFB가 되고, IRQ10을 다시 차단하면 모두 0xFF가 된다(다른 허용 IRQ가 없다는 전제).

pic_read_mask는 같은 IRQ 보호 구간에서 Master 및 Slave IMR을 읽어 (slave << 8) | master를 반환한다. 관측 snapshot이며 외부 갱신 권한을 의미하지 않는다.

### 6.4 정상 IRQ, Spurious IRQ와 EOI

![PIC IRQ 분배 활동도](uml/v0.4/hal_irq_dispatch.svg)

Spurious IRQ는 PIC 수락 과정에서 실제 처리 대상 요청이 사라진 경우 등으로 발생하는 가짜 IRQ이다. IRQ7 또는 IRQ15에서는 해당 PIC의 ISR(In-Service Register) bit7을 확인한다. IRQ 번호와 CPU interrupt vector를 구분하며 L2는 vector 0x20..0x2F를 IRQ 번호로 변환한 후 호출한다.

~~~text
pic_accept_irq(irq, accepted):
    validate irq and accepted; invalid -> return PIC_INVALID_ARG
    if irq != 7 and irq != 15:
        *accepted = true
        return PIC_OK

    state = cpu_irq_save_disable()
    command = (irq == 7) ? 0x20 : 0xA0
    outb(command, 0x0B)                // OCW3: select ISR
    in_service = (inb(command) & 0x80) != 0
    outb(command, 0x0A)                // restore IRR selection
    if not in_service and irq == 15:
        outb(0x20, 0x20)               // master cascade EOI only
    *accepted = in_service
    cpu_irq_restore(state)
    return PIC_OK
~~~

| IRQ 수락 결과 | L2 Handler | EOI |
|---|---|---|
| 정상 Master | 호출 | pic_eoi => Master command 0x20 |
| 정상 Slave | 호출 | pic_eoi => Slave command 0x20 후 Master command 0x20 |
| Spurious IRQ7 | 호출하지 않음 | 없음 |
| Spurious IRQ15 | 호출하지 않음 | 수락 검사 내부에서 Master에만 EOI |
| 잘못된 인자 | 오류 진단 | 포트 접근 없음 |

pic_eoi는 유효 번호에 대해 non-specific EOI를 위 순서대로 전송한다. IRQ2 및 잘못된 번호는 거부한다. 일반 IRQ 진입/EOI 경로는 IF=0에서 실행하고 중첩 처리 정책은 Interrupt Manager가 보장한다. pic_accept_irq가 false인 경우에는 추가 pic_eoi를 호출하지 않는다. 정상 handler가 실패하더라도 IRQ로부터 복귀하는 경로에서는 해당 IRQ의 EOI를 누락하지 않으며, fatal halt 경로는 별도 panic 정책을 따른다. IRQ EOI와 handler 수명 관리는 L2의 책임이다.

## 7. PIT / VGA / Serial

### 7.1 PIT 주기 설정

PIT channel 0은 주기적으로 IRQ0를 발생시키는 하드웨어 타이머이다. Timer Manager가 목표 주파수를 전달하고 tick의 의미와 Scheduler 정책을 소유한다.

~~~c
typedef enum {
    PIT_OK = 0,
    PIT_INVALID_ARG = -1,
    PIT_IO_ERROR = -2,
    PIT_NOT_IMPLEMENTED = -127
} PitResult;
PitResult pit_configure(FrequencyHz hz);
~~~

| 항목 | 설정 |
|---|---|
| 입력 클럭 | 1,193,182 Hz (PC의 명목값) |
| Control port | 0x43 |
| Channel 0 data port | 0x40 |
| Control word | 0x34 = channel0(00), low/high(11), Mode2(010), binary(0) |
| Divisor | floor(1193182 / hz.value), 유효 범위 2..65536 |
| 16-bit encoding | 65536만 0; low byte 이후 high byte 기록 |

~~~text
pit_configure(hz):
    if hz.value == 0: return PIT_INVALID_ARG
    divisor = 1193182 / hz.value       // uint32_t, floor
    if divisor < 2 or divisor > 65536: return PIT_INVALID_ARG
    encoded = (uint16_t)divisor
    outb(0x43, 0x34)
    outb(0x40, encoded & 0xFF)
    outb(0x40, encoded >> 8)
    return PIT_OK
~~~

호출은 Boot, IF=0 및 IRQ0 masked 상태를 전제로 한다. 검증 실패 시 포트 write가 없어야 한다. 유효 설정의 결과는 장치에 제어값을 기록했다는 의미이며, 단순 OUT instruction만으로 장치 존재나 작동 여부를 검증하지 않는다. 기존 PIT_IO_ERROR는 확인 가능한 I/O 오류 검출 경로가 생길 때 사용하며 현재 구현에서 임의로 반환하지 않는다.

| 요청 | divisor | 결과 |
|---:|---:|---|
| 200 Hz | 5965 (0x174D) | write 0x34, 0x4D, 0x17; 실제 명목 약 200.03 Hz |
| 0 Hz | 계산하지 않음 | INVALID_ARG |
| 18 Hz | 66287 | INVALID_ARG |
| 596591 Hz | 2 | 유효 |
| 1193182 Hz | 1 | INVALID_ARG |

65536의 encoding은 하드웨어 범위 계약으로 적용하며 정수 Hz API에서 해당 divisor가 실제로 산출되지 않더라도 변환 로직의 정확성을 보존한다. 200Hz 요청은 명목 tick 약 5ms이며 하드웨어 오차까지 보정하는 wall-clock 정확도를 보장하지 않는다. PIT 설정이 완료되어도 IRQ0 unmask/STI는 실행하지 않는다.

### 7.2 VGA text mode

기존 80×25 text mode 셀 및 cursor API를 유지한다. 화면 formatting, scrolling, cursor 범위 및 동시 출력 정책은 L2 Console이 소유한다.

~~~c
void vga_hw_write(unsigned index, unsigned short cell);
unsigned short vga_hw_read(unsigned index);
void vga_hw_cursor(unsigned index);
~~~

| 요소 | 구현 계약 |
|---|---|
| 화면 buffer | 물리 0xB8000, 2000 cells × 2 bytes = 4000 bytes |
| Cell 접근 | volatile uint16_t 배열; byte offset = index × 2 |
| Cell format | 하위 8bit 문자 코드, 상위 8bit 표시 속성 |
| Cursor | 0x3D4 index port, 0x3D5 data port; index 0x0F에 위치 하위 byte, 0x0E에 상위 byte 기록 |
| 범위 | 0..1999를 호출자가 검증; HAL에서 추가 오류 enum을 도입하지 않음 |

Paging 이후 VGA MMIO가 동일 선형 주소에서 접근 가능하도록 명시적으로 매핑한다. VGA의 hardware cursor 설정과 셀 접근의 조합은 L2 Console의 동기화 영역에서 수행한다. TODO-03-4b는 기존 vga_hw.c를 재사용하고 공개 헤더의 호출자 전제 및 API manifest를 명시한다. HAL-T09의 cursor 및 Paging 활성화 이후 MMIO 시험은 CI 필수 검증으로 유지한다. 실제 L2 Paging 매핑 및 Console 동기화 보장은 해당 컴포넌트 구현에서 검증한다.

### 7.3 Serial UART

UART는 핵심 Core Manager가 준비되지 않았거나 일반 출력 경로를 이용할 수 없는 부팅 및 panic 경로에서 제한된 진단 기능을 제공한다. 출력 대기는 UART 상태 비트의 polling으로 처리하고, Scheduler/Timer/Heap/Lock Manager에 의존하지 않는다.

~~~c
typedef enum {
    SERIAL_OK = 0,
    SERIAL_INVALID_ARG = -1,
    SERIAL_UNAVAILABLE = -2,
    SERIAL_TIMEOUT = -3,
    SERIAL_NOT_IMPLEMENTED = -127
} SerialResult;
SerialResult serial_init(void);
SerialResult serial_try_write(uint8_t byte);
~~~

| COM1 offset | Port | 레지스터 | 설정 및 사용 |
|---:|---|---|---|
| +0 | 0x3F8 | THR/RBR 또는 DLL | DLAB=0: byte 전송; DLAB=1: divisor low=1 |
| +1 | 0x3F9 | IER 또는 DLM | DLAB=0: IRQ disable=0; DLAB=1: divisor high=0 |
| +2 | 0x3FA | FCR(write) / IIR(read) | FCR=0 (FIFO 비활성, 구현 기본값) |
| +3 | 0x3FB | LCR | 0x80으로 DLAB set; 0x03으로 8N1, DLAB clear |
| +4 | 0x3FC | MCR | 0x03 DTR/RTS, UART interrupt gating 비활성 (구현 기본값) |
| +5 | 0x3FD | LSR | bit5 THRE=1일 때 THR 쓰기 가능 |
| +7 | 0x3FF | Scratch | 가용성 점검용 write/read/restore |

COM1의 표준 1.8432MHz 입력 클럭 및 16배 baud clock 분주를 가정한다. 115200 baud의 divisor는 1843200/(16×115200)=1이다.

**초기화 절차 (Boot, IF=0):**

~~~text
serial_init():
    ready = false
    save old scratch
    write scratch = 0x5A; verify read == 0x5A
    write scratch = 0xA5; verify read == 0xA5
    restore old scratch on all probe paths
    if probe failed: return SERIAL_UNAVAILABLE

    outb(0x3FB, 0x03)     // ensure DLAB=0
    outb(0x3F9, 0x00)     // IER: disable UART IRQ
    outb(0x3FB, 0x80)     // DLAB=1
    outb(0x3F8, 0x01)     // DLL
    outb(0x3F9, 0x00)     // DLM
    outb(0x3FB, 0x03)     // DLAB=0, 8N1
    outb(0x3FA, 0x00)     // FIFO off
    outb(0x3FC, 0x03)     // DTR/RTS
    ready = true
    return SERIAL_OK
~~~

Scratch register 검사는 표준 호환 UART의 기본 접근 가능성을 점검하는 구현 기본값이며 송신선, 수신 장치 또는 물리 전송의 정상 여부를 보장하지 않는다. 정적 ready 상태는 성공한 Boot 초기화 후에만 true이고, 이후 런타임 재설정은 지원하지 않는다. UART IRQ, DMA, 출력 queue 또는 동적 메모리를 사용하지 않는다.

**단일 byte 출력 및 시간 제한:**

~~~text
serial_try_write(byte):
    if not ready: return SERIAL_UNAVAILABLE
    for attempt in [0, 100000):
        state = cpu_irq_save_disable()
        if inb(0x3FD) & 0x20:
            outb(0x3F8, byte)
            cpu_irq_restore(state)
            return SERIAL_OK
        cpu_irq_restore(state)
    return SERIAL_TIMEOUT
~~~

THRE(Transmitter Holding Register Empty) 읽기와 THR write를 짧은 동일 IRQ scope로 묶어 동일 CPU의 일반 IRQ 출력 경쟁을 방지한다. 각 실패 검사 후 이전 IF를 복원한다. 호출자가 IF=0인 경우 polling 중 IRQ를 새로 허용하지 않는다. 100,000회는 검사 횟수이며 시간 단위가 아니므로 CPU 및 에뮬레이터별 실행 시간은 다를 수 있다. SERIAL_OK는 THR에 한 byte를 기록했다는 의미이며 전송 완료(TEMT) 또는 수신 확인을 의미하지 않는다.

다중 문자 출력의 직렬화는 L2 Logger/Console의 책임이다. Panic 출력은 lock-free best effort이며 NMI 재진입이나 문자열 전체의 원자성은 보장하지 않는다. SERIAL_UNAVAILABLE/TIMEOUT 발생 시 호출자는 VGA 등 준비된 진단 경로를 사용하고, Serial 오류 자체로 panic 출력 경로를 재귀 호출하지 않는다.

## 8. 초기화 및 시스템 연동

![HAL 초기화 의존성](uml/v0.4/hal_init_dependencies.svg)

다음 조건은 필수 선행 관계를 나타낸다. 초기화의 독립적인 단계는 IF=0 및 자원 준비 조건을 유지하는 한 재배치할 수 있다.

| 초기화 단계 | 선행 조건 | 완료 상태 / 실패 처리 |
|---|---|---|
| Kernel Entry | Bootloader protected mode 진입, 유효 stack, IF=0 | BSS 초기화 및 BootInfo 복사; 기본 HAL CPU/I/O 사용 가능 |
| 최소 진단 | I/O 및 MMIO 접근 가능 | UART 초기화 실패는 선택 기능으로 처리; VGA fallback |
| Runtime GDT/TSS | 유효 메모리, Boot GDT 유지 | Descriptor Manager가 runtime table 및 DF TSS 구성, LGDT/segment/LTR 적용 |
| IDT / Exception | 유효한 runtime selector 및 exception target | 최소 IDT와 DF 처리 환경 설치; 불가 시 PG 활성화 금지 |
| Paging | kernel PD, 필수 매핑, DF TSS의 CR3 준비 | CR3 적용 후 PG/WP 설정; 필수 메모리 오류는 안전 정지 |
| PIC | IF=0 | vector remap 및 all masked |
| Timer / 기타 IRQ | PIC masked, handler와 L2 상태 준비 | PIT 구성 성공 시에만 IRQ0 활성화; 필수 설정 실패 시 정상 운영 진입 금지 |
| IRQ 최종 허용 | 예외·Paging·IRQ handler·필수 Core 상태 유효 | Interrupt Manager가 필요한 IRQ만 unmask; 최종 STI |
| Scheduler / Context | 예외, 주소 공간, timer 및 실행 문맥 준비 | L2 정책에 따라 첫 실행 및 이후 선점 |

커널 전환 후 BootInfo 원본은 복사 완료 조건을, 임시 GDT 예약 영역은 런타임 GDT 교체 및 참조 종료 조건을 충족할 때까지 회수하지 않는다. 기존 smoke target의 부팅 성공은 신규 HAL 경로의 통합 동작을 증명하지 않는다.

## 9. 구현 단위와 검증 명세

테스트 우선 구현을 위한 독립 실행 코드와 case별 판정 기준은 [HAL 테스트 설계 및 RED 기준](TEST_HAL_v0.4.md)에 정의한다. 해당 문서에는 실행 환경별 시험 범위 및 최초 실행 결과를 기록한다.

### 9.1 작업 분해

| 작업 ID | 대상 | 완료 조건 |
|---|---|---|
| TODO-03-1 | CPU, Port I/O, typed wrapper, 헤더 통합 | 실제 NASM 구현과 wrapper 연결, ABI·include·빌드 갱신 |
| TODO-03-2 | PIC | reset/remap, mask, cascade, spurious, EOI 및 오류 반환 |
| TODO-03-3 | PIT | 입력 검증 및 divisor, mode/port 설정 |
| TODO-03-4 | Serial/VGA | bounded polling, 초기화, 기존 VGA 및 매핑 계약 |
| TODO-03-5 | 연동 및 검증 | API index/manifest 정합성, 기존 기능 회귀 및 신규 통합 테스트 |

### 9.1.1 기존 코드 재사용 및 이행 전략 (선택 B)

기존 구현의 동작과 검증 이력을 우선 활용한다. 승인된 HAL DD 계약을 충족하는 코드는 그대로 사용하며, 기존 코드의 의미가 유효하되 구현 기술 또는 타입이 변경되는 경우에만 이행한다. 기존 구현과 신규 API의 동시 정의를 장기 유지하지 않는다. 변경 단위마다 관련 호출부·선언·빌드 manifest·API 색인 및 회귀 검증을 함께 갱신한다.

| 기존 대상 | 재사용 / 이행 범위 | 검증 조건 |
|---|---|---|
| port_io.asm | inb/outb의 cdecl 인자 접근, IN/OUT, MOVZX 유지; inw/outw 추가 | HAL-T01 및 기존 IRQ1/VGA |
| cpu.c | 기존 LIDT, STI/CLI, CR2/CR3 접근, exchange의 의미 유지; 기계적 동작은 NASM으로 이행, C에는 typed wrapper만 유지; 전체 flags 대신 IF token | HAL-T01~03 |
| atomic.h | GCC relaxed/acquire/release builtin 유지; Exchange의 반환값 및 원자적 갱신 의미 보존 | HAL-T01 및 T11 후속 |
| pic.c | ICW1~4 설정 및 Slave→Master EOI 순서 재사용; all-masked 초기화, enum, cascade RMW 및 spurious 검사 추가 | HAL-T04~06 |
| vga_hw.c | 기존 volatile 80×25 셀 접근 및 커서 port 순서 유지 | HAL-T09 및 Console 회귀 |
| pit/serial skeleton | 공개 enum/API 후보 활용, 실제 C 로직 신규 구현 | HAL-T07~08 |
| 기존 Interrupt/Keyboard/Console/Shell | 정상 입력과 출력 동작 보존; PIC API 호출부·관련 헤더만 필요한 범위에서 이행 | HAL-T09~10, 기존 baseline |

다음 세부 작업 ID는 기존 TODO-03-1~5의 분해이며 새 요구사항이나 하드웨어 정책을 추가하는 것이 아니다.

| 세부 작업 | 구현 범위 | 검증 추적 |
|---|---|---|
| TODO-03-1a | CPU IRQ raw save/disable 및 IF-only token restore | HAL-T02, T11 |
| TODO-03-1b | CR3 물리 주소 적용/추출, CR0 PG/WP 설정, TLB reload/invalidate | HAL-T03 |
| TODO-03-1c | 32-bit memory exchange 및 cdecl 보존 | HAL-T01 |
| TODO-03-1d | descriptor 명령 적용, segment reload, idle/halt, scalar C wrapper, 8/16-bit Port I/O 및 헤더 이행 | HAL-T01~03, T11 |
| TODO-03-2a | PIC all-masked 초기화 및 mask RMW/cascade 불변조건 | HAL-T04~05 |
| TODO-03-2b | PIC IRQ7/15 수락 검사, EOI 순서, invalid 입력 및 기존 IRQ1 호출부 이행 | HAL-T05~06 |
| TODO-03-3a | PIT 0/범위 체크, divisor floor, low/high encoding | HAL-T07 |
| TODO-03-4a | UART 가용성 probe 및 초기화, bounded polling과 IF 복원 | HAL-T08 |
| TODO-03-4b | 기존 VGA 셀/커서 유지 및 Console/MMIO 접근 계약 | HAL-T09 |
| TODO-03-5 | 인터페이스 정합성, baseline/bootloader 회귀 및 HAL TDD GREEN 기록 | HAL-T01~10의 구현 가능 범위; T10~11 전체는 후속 L2 통합 |

각 구현 단위에서 기존 코드의 보존 여부, 변경 이유, 하드웨어 명령의 효과, 호출 규약 및 오류 경로를 검토 기준으로 포함한다. 기존 동작과 신규 목표 모두를 검증하며 초기 RED를 완료 상태로 표시하지 않는다. 전체 시스템 통합 테스트는 L2 컴포넌트 준비 이후 수행한다.

### 9.2 검증 항목

| ID | 시험 조건 | 기대 결과 |
|---|---|---|
| HAL-T01 | NASM scalar read/write, 구조체 wrapper 및 callee-saved sentinel | 정확한 값/폭, EBX/ESI/EDI/EBP 및 스택 보존 |
| HAL-T02 | IF=0/1 각각 save/restore, 중첩 token | 진입 상태 정확히 복원, inner restore로 외부 IRQ 조기 허용 없음 |
| HAL-T03 | CR0 PG/WP, CR3 및 페이지 무효화 | 기존 CR0 비트 보존, 정상 매핑 접근, RO 보호 및 TLB 갱신(통합 시험) |
| HAL-T04 | PIC init 후 mask snapshot, IRQ10 unmask/mask 및 복수 slave line | 초기 0xFFFF, cascade 불변조건 및 다른 bit 보존 |
| HAL-T05 | IRQ2/16/NULL out | INVALID_ARG, port write 및 output 수정 없음 |
| HAL-T06 | 정상 IRQ7/15, spurious IRQ7/15 (제어된 장치 모델/trace) | 정상 handler/EOI, spurious7 no EOI, spurious15 master only |
| HAL-T07 | PIT 0Hz, 18Hz, 200Hz, divisor=2, divisor=1 | 유효 값에만 포트 write; 200Hz에서 0x34/0x4D/0x17 |
| HAL-T08 | UART 미초기화, scratch 실패, THRE 즉시/지연/미준비 | UNAVAILABLE, OK 또는 TIMEOUT; 최대 100000회 검사 및 IF 보존 |
| HAL-T09 | VGA 0/1999 셀 및 cursor, 기존 Console 기능 | 올바른 셀/위치, 기존 shell 출력 회귀 없음 |
| HAL-T10 | 기존 이미지 부팅 및 신규 통합 kernel | 기존 기능 유지; 신규 예외/tick/IRQ0/IRQ1 처리 조건 충족 |
| HAL-T11 | Timer IRQ와 Scheduler, Lock 연동 | 정상 EOI 후 switch, blocking 시 token 소유권 유지, IRET 이중 복원 없음 |

제어 register/port trace는 테스트용 stub 또는 에뮬레이터 관측을 사용하고, 실제 CPU 특권 명령을 일반 사용자 모드에서 실행하지 않는다. HAL-T03, T10, T11의 전체 검증은 관련 L2 구현 및 통합 이미지 준비 후 수행한다. 신규 HAL Host 테스트의 최초 실행 결과는 PASS 2, RED 7, RED_BUILD 4이며 Ring0 실행은 목표 API 미구현으로 RED_BUILD/NOT RUN 상태이다. 최신 기록 및 상세 수용 기준은 TEST_HAL 문서에서 관리한다.

## 10. 세부 결정 추적

| ID | 선택 | 확정 내용 | 연관 코드/계약 |
|---|---|---|---|
| M01 | B | IF만 정규화한 토큰 | §5.2 / cpu.h·NASM |
| M02 | B | 잘못된 PIC 입력은 enum 오류 | §6.1 / pic.h·pic.c |
| M03 | A | IRQ7/15 spurious 검사 및 EOI 규칙 | §6.2 / PIC 및 Interrupt boundary |
| M04 | A | PIT Mode 2 | §7.1 / pit.c |
| M05 | B | Divisor 내림 | §7.1 / pit.c |
| M06 | A | COM1 115200 8N1 | §7.3 / serial.c |
| M07 | B | 최대 100,000회 polling | §7.3 / serial.c |
| M08 | A | VGA 범위 검증은 기존 호출자 책임 | §7.2 / vga_hw |

enum 수치, 내부 raw 함수 명칭, CR3의 PWT/PCD=0, UART scratch 검사 및 FIFO/MCR 설정, legacy I/O delay와 같은 항목은 승인된 외부 설계 원칙에 부합하는 구현 기본값이다. 실제 hardware/ABI 검증에서 충돌이 발견되면 변경 근거와 영향 범위를 기록한다. TSS layout, Context Switch frame, 세부 Scheduler/Lock 계약 및 ATA는 해당 컴포넌트 DD에서 확정한다.

## 11. 설계 도식과 기술 참고자료

| 도식 | 읽기용 SVG | 편집 원본 |
|---|---|---|
| 구조 및 의존 관계 | [Component](uml/v0.4/hal_components.svg) | [PlantUML](uml/v0.4/hal_components.puml) |
| IRQ 토큰과 PIC 호출 | [Sequence](uml/v0.4/hal_irq_sequence.svg) | [PlantUML](uml/v0.4/hal_irq_sequence.puml) |
| IRQ 수락·EOI 분기 | [Activity](uml/v0.4/hal_irq_dispatch.svg) | [PlantUML](uml/v0.4/hal_irq_dispatch.puml) |
| 초기화 선행 관계 | [Dependency](uml/v0.4/hal_init_dependencies.svg) | [PlantUML](uml/v0.4/hal_init_dependencies.puml) |

기술 참고 규격: [Intel 64 and IA-32 Architectures Software Developer’s Manual](https://www.intel.com/content/www/us/en/developer/articles/technical/intel-sdm.html) (system programming 및 instruction set), [Intel 8259A datasheet](https://www.cs.cmu.edu/~410/doc/8259A.pdf), [8254 timer register 및 mode 설명](https://cdrdv2-public.intel.com/334658/7th-gen-core-family-mobile-u-y-processor-lines-i-o-datasheet-vol-1.pdf), [TI PC16550D datasheet (Rev. C)](https://www.mouser.com/datasheet/2/405/pc16550d-443503.pdf). 제품의 하드웨어 설정에 대한 설계 기준이며 ToyOS 자체의 구현 완료 또는 검증을 의미하지 않는다.


### TODO-03-5 인터페이스 통합 반영

HAL-DD-01에 따라 공개 헤더는 `cpu.h`, `port_io.h`, `pic.h`로 통합한다. 중복 후보 헤더/소스는 제거하고 CPU ASM/C wrapper 구현 단위 및 기존 PIC 오류 계약은 유지한다. Manifest는 실제 object별 공개 심볼과 private ASM 경계를 구분하며, 의존성 그래프는 canonical 헤더만 참조한다. Host/Ring0 aggregate를 모든 브랜치의 필수 CI gate로 사용한다. 실제 검증 결과는 해당 커밋의 CI 및 로컬 실행에서 확인한다.
