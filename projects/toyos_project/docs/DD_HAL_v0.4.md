# ToyOS v0.4 — HAL 상세 설계

2026-12-29 · [공통 DD](DD_v0.4.md) · [AD](AD_v0.4.md) · [공개 인터페이스](INTERFACES_v0.4.md) · [결정 이력](DECISIONS_v0.4.md)

> **상태: 주요 결정과 M01~M08 확정 · TODO-03 구현 전.** 현재 코드와 공개 API 색인은 기존 후보 상태이며 이 문서는 승인된 목표 계약이다. Bootloader의 주요 구현은 완료됐으나 통합 부팅 검증은 보류 상태다.

## 0. 처음 읽는 개발자를 위한 안내

HAL(Hardware Abstraction Layer)은 상위 컴포넌트가 x86 장치의 포트 번호와 레지스터 배치를 직접 다루지 않도록 하는 계층이다. 예를 들어 Timer Manager가 200Hz를 요청하면 PIT HAL에서 필요한 레지스터 값으로 변환한다. 타이머가 발생했다고 해서 HAL이 프로세스를 바꾸지는 않는다. Interrupt Manager가 IRQ를 처리하고 Scheduler가 전환 여부를 결정한다.

| 먼저 읽을 곳 | 무엇을 이해할 수 있는가 |
|---|---|
| §1~3, [컴포넌트 도식](uml/v0.4/hal_components.svg) | 하드웨어 제어와 상위 정책의 분리, 화살표의 방향 |
| §4~5, [IRQ 토큰 도식](uml/v0.4/hal_irq_sequence.svg) | C/NASM 경계, 인터럽트 상태의 저장과 복원, TSS 소유권 |
| §6, [IRQ 처리 활동도](uml/v0.4/hal_irq_dispatch.svg) | 정상 IRQ와 Spurious IRQ, EOI 및 선점 안전 지점 |
| §7~8, [초기화 관계도](uml/v0.4/hal_init_dependencies.svg) | PIT/Serial 설정값, 언제 IRQ와 Paging을 활성화하는지 |
| §9~10 | TODO-03 구현 계획 및 확정 결정 추적 |

| 용어 | 의미 |
|---|---|
| IRQ / IF | 하드웨어 인터럽트 요청 / EFLAGS에서 maskable IRQ를 허용하는 비트 |
| IRQ token | 진입 전 IF 상태를 담는 값. 같은 실행 문맥에서 정확히 한 번 복원하기 위한 계약 |
| Preemption / Context Switch | 강제 실행 전환 정책 / 실제 문맥 저장·복원. 둘 다 HAL의 IRQ 상태 제어와 다른 개념 |
| PIC / Cascade / EOI | IRQ를 CPU로 전달하는 컨트롤러 / Master IRQ2에 연결된 Slave / 인터럽트 처리 완료 통지 |
| Spurious IRQ | PIC의 요청이 사라진 뒤 IRQ7/15로 전달되는 가짜 인터럽트 |
| PIT / Divisor | 주기적 IRQ0를 발생시키는 타이머 / 입력 클럭을 나누는 정수 설정값 |
| UART / Polling | Serial 하드웨어 / 상태 레지스터를 반복 검사하는 방식 |
| GDT / IDT / TSS | 세그먼트 정보 / 인터럽트 진입점 / 권한 전환에 필요한 스택 정보 등의 구조체 |
| PG / WP / TLB | Paging 활성화 / supervisor 쓰기 보호 / 주소 변환 캐시 |

## 1. 목적과 범위

HAL(L1)은 x86 CPU, I/O 포트, PIC/PIT, VGA, UART에 대한 직접 조작을 제공한다. L2 Core의 Interrupt/Exception, Descriptor Manager, Paging, Scheduler, Lock Manager, Timer, Console이 정책과 자원 소유권을 가진다. 상위 계층을 역호출하거나 PCB/Heap/Blocking Lock에 의존하지 않는다. x86 32-bit, 단일 CPU, Ring0, 기존 BIOS 부팅과 200Hz nominal timer, PGE 비활성 및 CR0.WP 정책 유지. ATA PIO의 구체 전송/timeout/flush/device binding은 ATA/Block DD에서 별도 검토한다. Port I/O의 word 지원만 이번에 연결한다.

## 2. 승인된 결정 추적

| ID | 선택 | 결과 및 이유 |
|---|---|---|
| HAL-DD-01 | B | cpu.h+cpu_control.h, port_io.h+port_io_ext.h, pic.h+pic_control.h 기능별 통합. 중복 선언/호환 헤더를 장기 유지하지 않는다. 모든 사용처와 manifest를 함께 갱신한다. |
| HAL-DD-02 | B | CPU 직접 명령은 NASM, 조합 로직/검증은 C. 기존 GCC atomic load/store 내장 함수는 유지. |
| HAL-DD-03 | B | L2 Descriptor Manager가 Runtime GDT/TSS(DF 포함)를 소유하고 검증. HAL은 GDTR/TR/segment를 적용한다. |
| HAL-DD-04 | E | HAL은 IRQ 토큰과 IF 제어만 제공. 전역 중첩 카운터 없음. Scheduler는 실행 문맥별 선점 상태, Interrupt Manager는 IRQ 진입/중첩, Lock Manager는 대기/락 상태를 관리. |
| HAL-DD-05-1 | C | PIC HAL 내부에서 IRQ-save 기반 RMW 보호 및 Master/Slave Cascade 관리. IRQ2는 Cascade 전용. |
| HAL-DD-05-2 | B | L2 Timer가 목표 FrequencyHz 전달, HAL에서 divisor 계산. 기존 200Hz 요청 유지. |
| HAL-DD-06 | B | Serial 출력은 제한 횟수 polling, 실패 enum 반환. Heap/Lock/Scheduler/Timer 독립. |

## 3. 컴포넌트 및 의존 관계

[전체 컴포넌트 도식 (SVG)](uml/v0.4/hal_components.svg) · [편집 원본](uml/v0.4/hal_components.puml)

![HAL 주요 컴포넌트와 연결 관계](uml/v0.4/hal_components.svg)

아래 세부 호출 그래프에서 화살표는 호출자 → 제공자(점선) 또는 하드웨어 사건(보라색 실선)이다. Scheduler가 Descriptor Manager의 공개 ESP0 갱신 API를 사용하는 것은 동일 계층의 단방향 호출이며 Descriptor Manager는 Scheduler를 호출하지 않는다. IRQ 하드웨어 진입은 일반 API 역호출이 아니다.

~~~mermaid
flowchart TD
  subgraph CORE["L2 Core — 정책과 소유권"]
    D["Descriptor Manager<br/>Runtime GDT/TSS 소유"]
    P["Paging / PTM<br/>주소 공간, 매핑, TLB 정책"]
    S["Scheduler / Context<br/>선점 및 전환"]
    L["Lock Manager<br/>소유권 및 대기"]
    I["Interrupt / Exception<br/>IDT, dispatch, IRQ depth"]
    T["Timer Manager<br/>tick 계수"]
    C["Console / Panic<br/>형식 및 오류 정책"]
    S -.->|"ESP0 갱신"| D
    L -.->|"block/wake"| S
    I -.->|"IRQ0 통지"| T
    T -.->|"tick / resched 요청"| S
    I -.->|"EOI 후 안전 지점"| S
  end
  subgraph HAL["L1 HAL — 기계적 제어"]
    CPU["CPU / IRQ / Atomic"]
    PIC["PIC<br/>mask, cascade, EOI"]
    PIT["PIT<br/>주파수 설정"]
    VGA["VGA / Serial<br/>문자 전송"]
    IO["Port I/O<br/>8/16 bit"]
    PIC -.->|"짧은 IRQ 보호"| CPU
    PIC -.-> IO
    PIT -.-> IO
    VGA -.-> IO
  end
  D -.->|"LGDT/LTR/segment"| CPU
  P -.->|"CR3/PG/WP/INVLPG"| CPU
  S -.->|"CPU state"| CPU
  I -.->|"LIDT/IF"| CPU
  I -.->|"mask/EOI"| PIC
  L -.->|"IRQ token/atomic"| CPU
  T -.->|"configure"| PIT
  C -.->|"VGA/UART"| VGA
  CPU -.-> HW["x86 CPU / devices"]
  IO -.-> HW
  HW -->|"IRQ/exception entry"| I
  linkStyle 19 stroke:#7c3aed,stroke-width:2px
~~~

| 제공 모듈 | 책임 | 상위 호출자 / 제약 |
|---|---|---|
| CPU / IRQ | 명령 실행, 제어 레지스터, IRQ IF 토큰 | Descriptor/Paging/Interrupt/Scheduler/Lock; Ring0; 정책 금지 |
| Atomic | 기존 exchange/load/store primitive | L2 Lock/Manager; 정렬된 32bit 값, 수명은 호출자 |
| Port I/O | 8/16bit in/out | PIC/PIT/VGA/Serial/향후 ATA, 직접 I/O 권한은 Ring0 |
| PIC | IRQ mask/cascade/EOI | Interrupt Manager; handler 활성화 정책 없음 |
| PIT | channel 0 설정 | Timer Manager; tick accounting 및 reschedule 없음 |
| VGA | 기존 cell 접근/커서 | Console; 스크롤 및 포맷은 L2 |
| Serial | 초기화·bounded 단일 바이트 전송 | Console/Panic; 진단 실패가 핵심 오류를 숨기지 않음 |

## 4. 목표 파일 및 ABI

| 현재 | 구현 목표 |
|---|---|
| cpu.h, cpu_control.h | cpu.h + NASM CPU routines, 필요 시 C wrapper |
| port_io.h, port_io_ext.h | port_io.h / port_io.asm |
| pic.h, pic_control.h | pic.h / pic.c |
| atomic.h | 기존 acquire/release/relaxed 유지; exchange primitive 단일 구현 |
| pit.h, serial.h 및 skeleton | pit.c, serial.c로 실제 구현 후 활성화 |
| vga_hw.h/.c | 기존 구현 보존, 호출 계약 정리 |
| ata.h | 별도 DD까지 skeleton 유지 |

i386 cdecl: EBX/ESI/EDI/EBP 보존, EAX/ECX/EDX scratch, 스택 균형, DF=0, 기존 빌드 ABI 준수. 레지스터/포트 읽기 반환값은 폭에 맞게 zero extend한다. C/NASM 경계에서 struct 반환의 암묵적 ABI 차이를 피하기 위해 IRQ 토큰은 C wrapper와 scalar NASM primitive로 연결할 수 있다. 기존 unsigned irq API 호출자는 타입 변경과 동시에 이행하며, 기존 이미지 회귀를 유지한다.

## 5. CPU / Descriptor / IRQ / Atomic

### 5.1 공개 목표 계약

| API | 전제 / 동작 / 후조건 |
|---|---|
| cpu_load_gdt, cpu_load_idt | 검증된 packed descriptor pointer를 호출 동안 차용. table 본체는 L2가 교체 전까지 보존. |
| cpu_load_tr, cpu_load_segments | Boot, IF=0, 검증된 selector. 실제 far transfer로 CS 재설정 후 DS/ES/FS/GS/SS 재설정 시 현재 스택 유효성 유지; ESP 재초기화 금지. |
| cpu_read_cr0/cr2/cr3 | 읽기만 수행; fault/active-directory 데이터의 의미는 L2 해석. |
| cpu_set_cr3, cpu_reload_cr3 | L2가 유효한 정렬 PD와 전환 조건 보장. IF=0 전환; 현재 non-global TLB flush. |
| cpu_enable_paging_wp | 최소 IDT와 DF TSS 및 유효한 CR3 준비 후; CR0의 PG/WP를 set하고 다른 bit 보존. |
| cpu_invlpg | 해당 선형 주소의 현재 TLB만 invalidate, L2가 매핑/락 관리. |
| cpu_irq_enable/disable | 명시적 gate에서만; 임시 보호는 save/restore 이용. |
| cpu_idle_wait | IF=0이고 Scheduler가 대기 조건을 검증한 상태에서 sti; hlt를 연속 실행. HAL은 idle 정책을 판단하지 않는다. |
| cpu_halt_forever | CLI + HLT 반복, no return, boot/panic 안전. |
| descriptors_set_tss_esp0 | L2 Descriptor Manager의 목표 행위 API(이름/시그니처 후속 DD 확인), validated stack, IF=0에서 TSS 소유자가 기록. |

기존 cpu_set_tss_esp0 후보는 L2 소유권 결정으로 변경 대상이다. HAL에 TSS 포인터를 장기 보관하거나 PCB를 노출하지 않는다. 정확한 Runtime GDT/TSS layout, selector 및 DF 초기화는 Interrupt/Exception DD에서 구체화한다.

### 5.2 IRQ 토큰 및 동시성

![IRQ 토큰 중첩 복원](uml/v0.4/hal_irq_sequence.svg)

그림의 외부 토큰은 IF=1, 내부 토큰은 IF=0을 보존한다. 내부 복원으로 IRQ가 활성화되지 않는다는 점과 HAL이 전역 깊이를 소유하지 않는다는 점에 주목한다.

IrqState는 호출 전 IRQ 상태를 나타내는 값 타입(명시적 토큰)이다. HAL은 IF 저장/disable 및 토큰 기반 복원만 제공하고, 전역 depth/PCB/선점 정책을 관리하지 않는다. 토큰은 같은 실행 문맥의 정상적인 LIFO/one-shot 범위로 사용한다. **M01-B:** IF만 0 또는 1로 정규화해 저장한다. 다른 EFLAGS 비트는 복원하지 않는다. C wrapper는 scalar NASM primitive를 호출하여 구조체 반환 ABI 불일치를 방지한다.

~~~c
typedef struct { uint32_t was_enabled; } IrqState;
IrqState cpu_irq_save_disable(void);
void cpu_irq_restore(IrqState state);
~~~

Save는 진입 EFLAGS의 IF(bit 9)를 캡처하고 CLI한 뒤 0/1 토큰을 반환한다. Restore는 1이면 STI, 0이면 CLI(이미 IF=0이어도 허용), 다른 EFLAGS를 덮어쓰지 않는다. 토큰은 이 API가 만든 값만 사용한다. 일반 C 함수 경계에서 컴파일러의 메모리 접근 재배치를 방지하며 NASM은 cdecl에 따른 레지스터/스택 계약을 준수한다. CLI는 maskable IRQ만 제한하며 NMI/예외 차단이나 preempt_disable을 뜻하지 않는다.

~~~mermaid
sequenceDiagram
  participant O as L2 outer scope
  participant H as CPU HAL
  participant I as L2 inner scope
  O->>H: save_disable()
  H-->>O: outer token (IF=1)
  O->>I: nested operation
  I->>H: save_disable()
  H-->>I: inner token (IF=0)
  I->>H: restore(inner)
  Note over I,H: IF remains 0
  I-->>O: return
  O->>H: restore(outer)
  Note over O,H: IF returns to 1
~~~

| 실행 문맥 | 규칙 |
|---|---|
| Boot | IF=0; 필수 초기화 완료 전 STI 금지 |
| Process의 짧은 임계구역 | 토큰 지역 보존; 일반 임계구역 안에서 명시적 switch/block 금지 |
| Scheduler blocking 경로 | 조건 검사/대기 등록/BLOCKED 전이를 원자적으로 연결. 이전 실행 문맥의 토큰은 해당 Kernel Stack에 보존; 전환/재개 계약에서 정확히 한 번 복원. |
| IRQ/exception | 진입 frame/EFLAGS의 IRET 복원은 일반 토큰과 구분; IRQ depth는 Interrupt Manager; blocking 금지 |
| Panic | IF=0, lock/heap/FS 금지, 안전한 최소 출력 후 halt |

Scheduler는 문맥별 preempt_count 및 resched pending을 관리한다. IRQ enable이 곧 선점 허용이라는 의미는 아니다. Scheduler/Context DD에서 IF token ownership, 안전 지점 및 중첩 전환 frame을 구체화한다. IRQ restore와 IRET의 이중 복원 금지. L2 디버그 검증을 도입할 경우 실행 문맥별 관리하며 HAL 전역 카운터는 금지.

Atomic: 기존 aligned 32-bit exchange, relaxed/acquire load, release store 유지. 단일 CPU에서도 인터럽트 및 컴파일러 순서 계약이 필요하며, atomic 자체는 데이터 객체의 수명이나 다중 연산 임계구역을 보장하지 않는다. lock/wake 정책은 L2 소유. GCC atomic backend가 별도 runtime library 호출을 유발하지 않는지 빌드 검증.

## 6. PIC 상세 설계

초기 IF=0, Master/Slave vector base 0x20/0x28. 모든 IRQ masked로 초기화. 실제 IRQ handler가 등록되고 관련 L2 컴포넌트 준비 후 Interrupt Manager만 필요한 IRQ를 활성화한다. 기존 pic_init_keyboard_only는 최종 전환 시 일반 init + IRQ1 enable로 대체하며, 현재 기본 이미지를 깨뜨리지 않는 순서로 이행한다.

- mask/unmask는 IRQ token을 own scope에서 획득하고 mask read-modify-write 및 cascade 변경 후 복원한다. blocking/heap 금지.
- IRQ2는 내부 cascade 전용. Slave line 하나라도 unmasked면 Master IRQ2도 unmasked, 전부 masked면 IRQ2 masked. Slave line을 변경하기 위해 L2가 PIC 연결을 이해할 필요 없다.
- IRQ0/1 등 다른 bit는 보존. mask snapshot은 관측값이며 장기 claim 또는 변경 권한이 아니다.
- EOI는 정상 slave IRQ면 Slave 후 Master 순서, master IRQ면 Master만 수행. Spurious IRQ7/15는 아래의 수락 검사에서 걸러낸다. EOI 완료 및 Interrupt Manager의 안전 지점 검증 후 Scheduler 전환 가능. HAL은 dispatch하지 않는다.
- 다중 register 변경 동안 maskable IRQ 차단. CPU fault/NMI는 별도 정책; mask 갱신은 해당 문맥에서 호출하지 않는다.
- **M02-B:** 유효 IRQ는 0..15 중 IRQ2 제외. invalid 입력은 PIC_INVALID_ARG를 반환하고 I/O 및 출력 인자를 변경하지 않는다. IRQ2는 외부 API로 직접 제어하지 않는다.

### 6.1 목표 인터페이스와 오류

~~~c
typedef enum { PIC_OK = 0, PIC_INVALID_ARG = -1, PIC_NOT_IMPLEMENTED = -127 } PicResult;
void pic_init_masked(void);
PicResult pic_mask_irq(uint8_t irq);
PicResult pic_unmask_irq(uint8_t irq);
PicResult pic_accept_irq(uint8_t irq, bool *accepted);
PicResult pic_eoi(uint8_t irq);
uint16_t pic_read_mask(void);
~~~

함수 이름 및 enum 수치(공통 규약의 0/-1/-127)는 구현 기본값이다. pic_accept_irq의 accepted는 필수 출력 포인터이며 잘못된 입력 시 변경하지 않는다. true는 정상 IRQ, false는 HAL에서 처리한 spurious이며 둘 다 PIC_OK로 반환한다. 확정된 오류 정책에 맞춰 기존 void 반환 API 및 호출부를 함께 수정한다. PIC_NOT_IMPLEMENTED는 skeleton 전용이다. pic_init_masked는 확인되지 않은 장치 오류를 임의로 성공/실패 진단하지 않는 기존 direct 초기화 계약을 유지한다. pic_read_mask는 진단용 하드웨어 snapshot이며 L2가 IRQ2를 제어하는 수단이 아니다.

### 6.2 Spurious IRQ 처리 (M03-A)

![정상 IRQ와 Spurious IRQ 처리 활동도](uml/v0.4/hal_irq_dispatch.svg)

IRQ7 및 IRQ15는 ISR(In-Service Register)의 해당 컨트롤러 bit 7을 확인한다. OCW3로 ISR을 선택해 읽고, 필요하면 IRR 선택으로 복구한다. 짧은 IRQ-save 영역에서 수행한다. 다른 정상 IRQ는 별도의 ISR 검사를 하지 않는다.

| 수락 결과 | HAL 동작 | Interrupt Manager 동작 |
|---|---|---|
| IRQ7 ISR bit7=0 | EOI 없음 | handler 호출하지 않음, 일반 EOI 생략 |
| IRQ15 ISR bit7=0 | Master에 EOI만 전송 | handler 호출하지 않음, 일반 EOI 생략 |
| 정상 master IRQ | 수락 시 EOI 없음 | handler 실행 후 pic_eoi → Master EOI |
| 정상 slave IRQ | 수락 시 EOI 없음 | handler 실행 후 pic_eoi → Slave EOI → Master EOI |
| 잘못된 IRQ/NULL out | 오류 반환, port 접근/출력 수정 없음 | 오류 진단, 잘못된 IRQ를 정상 처리하지 않음 |

PIC는 ISR 확인과 기계적인 EOI만 수행한다. Interrupt Manager가 handler 호출 및 frame을 관리하며, 정상 IRQ0에서 Timer Manager가 tick/재스케줄 요청을 기록해도 실제 switch는 EOI 후 안전 지점에서만 허용한다. Spurious에는 해당 handler나 추가 EOI를 실행하지 않는다.

### 6.3 Cascade 변경 예시

~~~mermaid
sequenceDiagram
  participant I as Interrupt Manager
  participant P as PIC HAL
  participant C as CPU HAL
  participant H as PIC hardware
  I->>P: unmask_irq(10)
  P->>C: save_disable()
  C-->>P: token
  P->>H: read slave/master masks
  P->>H: clear slave bit 2 (IRQ10)
  P->>H: clear master cascade bit 2
  P->>C: restore(token)
  P-->>I: return (prior IF unchanged)
~~~

## 7. PIT / VGA / Serial

### 7.1 PIT — 주기 발생, 시간 정책은 L2

**M04-A / M05-B:** Channel 0, Mode 2 (rate generator), binary, low byte 후 high byte. 명목 입력 클럭 1,193,182Hz를 요청 주파수로 나눈 몫을 내림하여 divisor를 얻는다. 0Hz 및 divisor가 Mode 2의 유효 범위 [2,65536] 밖이면 PIT_INVALID_ARG, port write 없음. 65536은 하드웨어의 16bit 0 encoding으로 쓴다. 200Hz 요청 → 5965 → 명목 약 200.03Hz, tick 간격은 시스템 정책상 명목 5ms로 취급한다. 주파수 요청·검증은 PIT HAL 내부이며 반환형은 기존 PitResult다. PIT 설정 이후에도 자동으로 IRQ0를 unmask/enable하지 않는다. Timer Manager가 tick 계수/5ms nominal 정책을 소유하고 IRQ Manager 경유 enable, Scheduler는 tick을 사용한다. 실제 주파수 반환 인터페이스는 도입하지 않는다.

### 7.2 VGA — 기존 구현 및 호출 규약 유지

**M08-A:** 기존 80x25 cell read/write, cursor API 유지. 커서 및 cell index 범위(0..1999)는 L2 Console이 보장하며 HAL은 별도 검증이나 enum 반환을 추가하지 않는다. 스크롤/문자열/텍스트 속성 정책 및 동시 출력 정책은 L2. MMIO는 volatile 접근, Paging에서 VGA의 필요한 페이지를 명시적으로 매핑한다.

### 7.3 Serial — 긴급 진단의 제한된 대기

**M06-A / M07-B:** COM1(기존 PC UART 기본 포트 0x3F8), 115200 baud, 8N1, 최대 100,000회 상태 검사 per byte. UART 인터럽트 비활성화. 일반 1.8432MHz UART의 divisor 1을 설정하는 것은 구현 기본값이다. serial_init은 Boot에서 장치 설정 및 가용성 점검, 성공 후에만 초기화 상태를 공개한다. scratch register 검사(write/read 후 복원)를 가용성 확인의 구현 기본값으로 사용하되 실제 물리 장치의 모든 상태가 검증됐다는 뜻은 아니다. serial_try_write는 미초기화/사용 불가 시 SERIAL_UNAVAILABLE, 전송 가능 상태가 되면 1바이트 전송 후 SERIAL_OK, 검사 한도에 도달하면 SERIAL_TIMEOUT. 100,000회는 시간 단위가 아니며 CPU/에뮬레이터에 따라 소요 시간이 달라진다. UART IRQ, 출력 queue, DMA, 동적 메모리 없음. Timer/PIT 초기화와 관계없이 사용. 일반 다중 문자 출력 직렬화는 L2 Logger/Console, 긴급 경로는 lock-free best effort; HAL은 전체 문자열의 원자성 또는 문자 순서의 전역 보장을 주장하지 않는다. 각 검사에서 짧게 IRQ 상태를 저장/disable하고 THRE 확인과 해당 포트 write를 묶어 다른 IRQ 출력과 경쟁하지 않도록 한다. 아직 준비되지 않았으면 즉시 IF를 복원 후 다음 검사; 호출자가 원래 IF=0이면 그대로 유지한다. 전체 polling에 걸쳐 임의로 IRQ를 enable하지 않으며 Scheduler 호출이나 block은 없다. 초기화 또는 출력 실패를 상위에 반환; 상위는 VGA 경로를 고려하며 Serial 오류로 panic 진단 자체를 반복 호출하지 않는다.

## 8. 초기화 의존성과 후속 연동

![HAL 초기화 선행 관계](uml/v0.4/hal_init_dependencies.svg)

그림은 단일 선형 실행 순서가 아니라 필수 선행 조건이다. 분리된 진단 출력은 준비된 후부터 사용하며, Runtime GDT/TSS, 최소 IDT, kernel PD 등은 서로의 준비 조건을 만족한 뒤 최종 활성화한다.

(1) Bootloader / Entry의 IF=0, BootInfo 복사 및 진단 준비
(2) 최소 CPU/Serial/VGA, Runtime GDT/TSS 및 IDT 준비
(3) PIC all masked, IRQ handler 등록 준비, Timer/Paging/DF 의존성 충족
(4) L2 Paging 준비 → DF TSS의 CR3 바인딩 → PG/WP 적용
(5) 기타 Manager/Timer 초기화 완료 후 필요한 IRQ를 Interrupt Manager가 enable → 최종 IF gate
(6) Scheduler 및 Ring3 전환: 별도 통합 DD와 안전 지점 계약

순서는 부분 순서이며 Kernel Main 최종 orchestration은 후속 DD에서 구체화한다. A20/GDT 교체 이전에 boot 예약 메모리 회수 금지. 기존 smoke kernel은 정상 Runtime HAL 연결을 보장하지 않으므로 통합 전 부팅 검증 필요.

## 9. TODO-03 예상 분담 (설계 확정, 구현 전)

| ID | 영역 | 직접 구현 핵심 |
|---|---|---|
| 03-1 | CPU/Port I/O, 통합 헤더 | CR0.PG/WP와 IRQ token primitive, 필요한 I/O/제어 명령 |
| 03-2 | PIC | Mask RMW 및 cascade 불변조건, 동작 검증 |
| 03-3 | PIT | 목표 주파수 → divisor 범위 및 변환 핵심 |
| 03-4 | Serial/VGA | Serial bounded poll 핵심, 기존 VGA 재사용 |
| 03-5 | 연동/검증 | GPT 보조 구현과 테스트 작성, 사용자 주요 경로 이해/리뷰, 기존 부팅 및 회귀 포함 |

배분은 예정이며 코드는 아직 변경하지 않는다. 별도 테스트 계획 및 결과 문서에서 PASS/FAIL/NOT RUN을 기록한다.

## 10. 확정된 세부 결정 / 추적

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
 
잔여 구현 기본값: enum 수치 및 API 명칭, UART scratch 가용성 검사, 세부 레지스터 설정·래퍼 구현은 위 승인 정책에 어긋나지 않는 범위에서 적용한다. 실제 하드웨어/ABI 검증 시 충돌하면 기록하고 수정한다. TSS 배치 및 Context Switch frame, ATA는 각 후속 DD 범위이며 여기서 새 정책을 결정하지 않는다.

## 11. UML 원본

- [HAL component diagram (PlantUML)](uml/v0.4/hal_components.puml)
- [IRQ token / PIC sequence diagram (PlantUML)](uml/v0.4/hal_irq_sequence.puml)
- [IRQ dispatch / spurious activity diagram (PlantUML)](uml/v0.4/hal_irq_dispatch.puml)
- [HAL initialization dependency diagram (PlantUML)](uml/v0.4/hal_init_dependencies.puml)

SVG 읽기용 도식: [Component](uml/v0.4/hal_components.svg) · [IRQ token](uml/v0.4/hal_irq_sequence.svg) · [IRQ dispatch](uml/v0.4/hal_irq_dispatch.svg) · [Initialization](uml/v0.4/hal_init_dependencies.svg)

SVG는 읽기용으로 편집한 시각화이며 PlantUML 원본은 별도 편집 가능하다. Mermaid는 세부 호출 흐름을 확인하기 위한 보조 도식이다. 실제 HAL 소스 변경 및 빌드/QEMU 검증은 TODO-03에서 수행한다.
