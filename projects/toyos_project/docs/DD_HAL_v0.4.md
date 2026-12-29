# ToyOS v0.4 — HAL 상세 설계

2026-12-29 · [공통 DD](DD_v0.4.md) · [AD](AD_v0.4.md) · [공개 인터페이스](INTERFACES_v0.4.md) · [결정 이력](DECISIONS_v0.4.md)

> **상태: 주요 결정과 M01~M08 확정 · TODO-03 구현 전.** 현재 코드와 공개 API 색인은 기존 후보 상태이며 이 문서는 승인된 목표 계약이다. Bootloader의 주요 구현은 완료됐으나 통합 부팅 검증은 보류 상태다.

## 0. 먼저 전체 흐름부터 이해하기

### 0.1 왜 HAL을 만드는가?

ToyOS를 처음 구현할 때 키보드 입력을 읽기 위해 다음과 같은 Assembly 함수를 작성했다.

~~~asm
inb:
    mov dx, word [esp + 4]
    in al, dx
    movzx eax, al
    ret
~~~

C로 작성된 키보드 처리 코드는 직접 IN 명령어를 사용할 필요 없이 `inb(port)`를 호출하면 된다. CPU 명령어의 사용 방법을 별도의 함수로 감추고, 상위 코드는 반환된 입력값을 해석한다. 이 함수가 바로 HAL(Hardware Abstraction Layer, 하드웨어 추상화 계층)의 작은 사례이다.

이제 ToyOS에는 키보드뿐만 아니라 메모리 보호, 프로세스 전환, 주기적인 인터럽트, 긴급 진단이 필요하다. 각 커널 모듈이 CPU 명령어와 장치 레지스터를 직접 조작하게 되면 동일한 하드웨어 제어를 중복 구현하고, 한 모듈의 변경이 다른 모듈까지 영향을 줄 수 있다.

따라서 L1 HAL을 공통 하위 계층으로 확장한다. **L2는 무엇을, 왜, 언제 할지 결정하고 L1은 요청받은 하드웨어 조작을 수행한다.** HAL은 독자적으로 프로세스를 전환하거나 메모리를 할당하지 않는다.

### 0.2 실제 OS에서 일어나는 일: 5ms 타이머 예시

이번 설계를 한 가지 상황으로 먼저 따라가 보자.

1. 부팅 시 L2 Timer Manager가 HAL에 200Hz 타이머를 설정해 달라고 요청한다.
2. HAL은 그 주파수를 하드웨어 설정에 필요한 값으로 바꾸고 PIT(주기적 타이머 장치)에 기록한다.
3. PIT가 약 5ms마다 IRQ0(하드웨어 인터럽트 요청)를 발생시킨다. PIC(인터럽트 전달 장치)가 CPU에 요청을 전달한다.
4. CPU는 L2 Interrupt Manager의 진입 코드를 실행한다. Timer Manager는 tick을 증가시키고 스케줄링이 필요한지 판단할 자료를 제공한다.
5. Interrupt Manager는 PIC HAL에 EOI(처리 완료 통지)를 요청한다.
6. 이후 안전한 시점에 Scheduler가 다음 프로세스를 실행할지 결정한다. 주소 공간 변경이 필요한 경우 HAL에 CPU 레지스터 변경을 요청한다.

~~~mermaid
flowchart TD
  A["L2 Timer Manager: 200Hz 요청"] --> B["L1 PIT HAL: 하드웨어 설정"]
  B --> C["PIT → PIC → CPU: 약 5ms마다 IRQ0"]
  C --> D["L2 Interrupt Manager / Timer: tick 처리"]
  D --> E["L1 PIC HAL: 정상 IRQ EOI"]
  E --> F["L2 Scheduler: 안전 지점에서 전환 판단"]
  F --> G["필요한 경우 L1 CPU HAL: CR3 변경"]
~~~

이 순서는 정상 IRQ0의 한 사례이다. PIT HAL 자체가 Scheduler를 호출하거나 프로세스 상태를 관리하는 것이 아니라는 점이 가장 중요하다. 가짜 IRQ 및 오류 처리 경로는 §6에 별도로 설명한다.

### 0.3 문서 읽는 순서

| 읽을 곳 | 무엇을 이해할 수 있는가 |
|---|---|
| §1~3, [컴포넌트 도식](uml/v0.4/hal_components.svg) | HAL을 왜 만들고, 사용하는 컴포넌트는 누구이며 어떤 책임을 가지는가 |
| §4~5, [IRQ 토큰 도식](uml/v0.4/hal_irq_sequence.svg) | Paging과 CPU의 관계, 실행 문맥 보호, Assembly와 C의 연결 |
| §6, [IRQ 처리 활동도](uml/v0.4/hal_irq_dispatch.svg) | PIC에서 IRQ를 전달하고 처리 완료하는 실제 과정 |
| §7~8, [초기화 관계도](uml/v0.4/hal_init_dependencies.svg) | 타이머와 진단 장치의 동작, 준비되지 않은 장치의 사용을 방지하는 원리 |
| §9~11 | 구현 과제, 승인 결정 및 UML 원본 |

각 본문은 먼저 사용 상황과 설계 이유를 설명하고, 이후 구현할 때 지켜야 할 함수 계약과 설정값을 정리한다. 숫자나 레지스터 명칭을 먼저 외울 필요는 없다.

## 1. 목적과 범위

HAL은 x86 CPU 및 주변 장치에 접근하는 **공통 하드웨어 제어 수단**을 제공한다. L2의 각 Manager는 그 수단을 조합하여 운영체제의 기능을 만든다. 예를 들어 Paging Manager는 페이지 테이블의 내용과 수명을 관리하지만, CPU에 해당 테이블을 적용할 때 HAL을 사용한다.

이 역할을 유지하기 위해 HAL은 PCB, Heap, Blocking Lock 또는 Scheduler에 의존하거나 상위 계층을 역호출하지 않는다. 커널 초기화가 아직 끝나지 않은 시점이나 오류 처리 경로에서도 필요한 저수준 기능을 사용할 수 있도록 한다.

- **현재 범위:** x86 32-bit, 단일 CPU, Ring0, BIOS 부팅; CPU, IRQ/Atomic, Port I/O, PIC, PIT, VGA, Serial.
- **기존 정책 유지:** Timer 200Hz(명목 5ms), PGE 비활성, CR0.WP에 의한 supervisor 쓰기 보호.
- **후속 작업:** ATA PIO의 전송, 타임아웃, flush, device binding은 ATA/Block DD에서 결정한다. 이번 HAL에서는 향후 ATA가 사용할 16bit port I/O만 준비한다.

## 2. 승인된 설계 원칙과 결정 추적

설계에서 가장 크게 고려한 사항은 **하드웨어 구조 은닉, 자원 소유권, 다른 컴포넌트와의 의존 방향**이다. 같은 장치의 API는 한 헤더에서 찾을 수 있도록 통합하고, C는 비교적 복잡한 제어 로직을, NASM은 CPU 명령어 실행을 담당한다. 런타임 Descriptor나 프로세스의 선점 상태처럼 상위 컴포넌트의 정보는 HAL이 소유하지 않는다. 아래 표는 실제로 승인된 정책을 확인하기 위한 결정 색인이다.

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

**그림 읽는 법.** 위의 파란색 L2 상자는 커널 기능을 만드는 모듈이다. 초록색 L1 상자는 그 모듈이 사용하는 하드웨어 제어 수단이다. 아래쪽은 실제 장치이다. 예를 들어 Console은 VGA와 Serial에 출력만 요청하며, HAL에 스크롤 정책이나 로그 레벨을 알려줄 필요는 없다. PIC는 Port I/O를 사용하고, 마스크 레지스터를 바꿀 때만 CPU HAL의 IRQ 보호 기능을 사용한다.

아래의 상세 호출 그래프는 구현자가 어떤 모듈을 호출할 수 있는지 확인하기 위한 자료이다. MVP 흐름을 이해하려면 먼저 SVG를 보고, 정확한 API 의존성이 필요한 경우 상세 그래프를 참고한다. 화살표는 호출자 → 제공자(점선) 또는 하드웨어 사건(보라색 실선)이다. Scheduler가 Descriptor Manager의 공개 ESP0 갱신 API를 사용하는 것은 동일 계층의 단방향 호출이며 Descriptor Manager는 Scheduler를 호출하지 않는다. IRQ 하드웨어 진입은 일반 API 역호출이 아니다.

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

## 4. 소스 구조와 C/NASM 호출 규약

기존 ToyOS의 C 코드에서 Assembly의 `inb()`를 호출할 수 있었던 것처럼, 앞으로 추가하는 CPU 제어 명령도 C 함수처럼 사용할 수 있어야 한다. 여러 명령을 조합하는 PIC 초기화나 PIT 설정은 C로 작성하면 제어 흐름을 읽기 쉽고, IN/OUT이나 CR3 접근처럼 CPU에 직접 명령하는 부분은 NASM에 둔다.

같은 하드웨어를 담당하는 헤더가 기존 기능과 신규 기능으로 분리된 상태이므로 통합한다. 이때 헤더·기존 호출부·빌드 의존성 manifest를 같이 갱신하여 두 종류의 API가 불필요하게 공존하지 않도록 한다.

| 현재 | 구현 목표 |
|---|---|
| cpu.h, cpu_control.h | cpu.h + NASM CPU routines, 필요 시 C wrapper |
| port_io.h, port_io_ext.h | port_io.h / port_io.asm |
| pic.h, pic_control.h | pic.h / pic.c |
| atomic.h | 기존 acquire/release/relaxed 유지; exchange primitive 단일 구현 |
| pit.h, serial.h 및 skeleton | pit.c, serial.c로 실제 구현 후 활성화 |
| vga_hw.h/.c | 기존 구현 보존, 호출 계약 정리 |
| ata.h | 별도 DD까지 skeleton 유지 |

ABI는 서로 다른 언어로 작성된 함수가 인수·반환값·레지스터·스택을 동일한 규칙으로 해석하도록 하는 약속이다. 예를 들어 NASM 함수가 C 호출자가 사용 중인 EBX를 예고 없이 변경하면 하드웨어 명령 자체는 성공해도 C 코드가 오작동할 수 있다.

**구현 계약(i386 cdecl):** EBX/ESI/EDI/EBP 보존, EAX/ECX/EDX scratch, 스택 균형, DF=0, 기존 빌드 ABI 준수. 레지스터/포트 읽기 반환값은 폭에 맞게 zero extend한다. C/NASM 경계에서 struct 반환의 암묵적 ABI 차이를 피하기 위해 IRQ 토큰은 C wrapper와 scalar NASM primitive로 연결할 수 있다. 기존 unsigned irq API 호출자는 타입 변경과 동시에 이행하며, 기존 이미지 회귀를 유지한다.

## 5. CPU 제어와 동시성 지원

### 5.1 CPU의 실행 환경을 변경하는 이유

**Paging과 CPU의 관계.** 프로세스 A에서 B로 전환할 때 CPU는 A의 페이지 디렉터리를 계속 사용하면 안 된다. Scheduler/Context 경로는 준비된 주소 공간의 물리 주소를 받아 `cpu_set_cr3()`를 호출한다. HAL이 CR3를 바꾸면 이후 CPU는 새 페이지 디렉터리를 사용한다. Page Table 생성·삭제, 권한 검증 및 동기화는 Paging/PTM의 책임이다.

Page Fault가 발생하면 L2 예외 처리기가 `cpu_read_cr2()`로 문제가 발생한 선형 주소를 얻을 수 있다. 매핑 변경 시 Paging Manager는 CR3 재적재 또는 `cpu_invlpg()`로 TLB(최근 주소 변환을 저장하는 CPU 캐시)를 갱신한다. 따라서 HAL은 해당 레지스터를 조작할 뿐 어떤 프로세스의 페이지를 회수할지는 판단하지 않는다.

**GDT·IDT·TSS와 CPU의 관계.** Bootloader의 GDT는 32비트 커널로 진입하기 위한 임시 구조이다. 이후 사용자 모드와 권한 전환을 지원하기 위해 Runtime GDT(세그먼트 정보), IDT(IRQ 및 예외 처리 진입점), TSS(권한 전환 시 커널 스택 등의 정보)를 준비한다.

- L2 Descriptor Manager는 Runtime GDT/TSS를 생성하고 검증한 뒤 수명을 관리한다. Interrupt Manager는 IDT와 예외/IRQ 진입점을 관리한다.
- HAL은 L2가 검증한 정보를 전달받아 LGDT/LIDT/LTR 및 세그먼트 레지스터 조작을 수행한다.
- Context Switch 중 다음 프로세스의 커널 스택 주소가 필요하면 L2 Descriptor Manager에 ESP0 갱신을 요청한다. HAL이 PCB를 알아야 할 이유는 없다.

**공개 목표 계약 (구현자 참조)**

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

### 5.2 IRQ 토큰 — 작업 도중 인터럽트를 안전하게 제한하는 방법

공유 자료구조를 수정하던 중 타이머 IRQ나 키보드 IRQ가 발생해 같은 자료를 건드릴 수 있다고 생각해 보자. 짧은 작업의 경우 CPU의 IF(Interrupt Flag)를 0으로 만들어 마스크 가능한 인터럽트가 전달되지 않게 하면 이런 경합을 막을 수 있다. 단순히 종료 시 STI를 실행하면 이전부터 IRQ가 비활성화된 문맥에서 잘못 인터럽트를 허용하므로, 진입 당시 상태를 기억해야 한다.

~~~c
IrqState state = cpu_irq_save_disable();
// 짧은 공유 자료 수정; 명시적 block/switch 없음
cpu_irq_restore(state);
~~~

![IRQ 토큰 중첩 복원](uml/v0.4/hal_irq_sequence.svg)

그림에서 외부 작업은 원래 IF=1인 상태를 저장한다. 내부 작업이 다시 IRQ를 제한할 때는 이미 IF=0이므로 다른 토큰에 0을 저장한다. 내부 작업이 종료되어도 IF=0이 유지되고, 외부 작업이 종료될 때 처음 상태(IF=1)가 복원된다. 이처럼 각각의 호출자가 자신의 진입 상태만 기억하면 HAL의 전역 중첩 카운터 없이도 일반적인 중첩 호출을 처리할 수 있다.

**구현 계약:**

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

IRQ를 막는 것과 선점을 막는 것은 같은 개념이 아니다. IRQ Disable은 PIT 등에서 오는 하드웨어 요청을 막지만 명시적인 Context Switch까지 막지는 않는다. 반대로 선점 제한 중에도 타이머 IRQ를 처리하고 재스케줄 요청을 기록할 수 있다. Blocking Lock에서 프로세스가 실제로 잠들 때에는 IRQ 토큰을 이전 프로세스의 커널 스택에 보존하고, 재개했을 때 약속된 경로에서 복원한다. 이 때문에 HAL에 전역 중첩 값을 저장하면 프로세스 간 상태가 섞일 수 있다.

Scheduler는 문맥별 preempt_count 및 resched pending을 관리한다. IRQ enable이 곧 선점 허용이라는 의미는 아니다. Scheduler/Context DD에서 IF token ownership, 안전 지점 및 중첩 전환 frame을 구체화한다. IRQ restore와 IRET의 이중 복원 금지. L2 디버그 검증을 도입할 경우 실행 문맥별 관리하며 HAL 전역 카운터는 금지.

### 5.3 Atomic — Lock Manager에 필요한 기본 연산

락 상태를 읽고 쓰는 기본적인 연산을 여러 명령으로 나누어 구현하면 중간에 다른 실행 문맥이 개입할 수 있다. Atomic은 그러한 공유 값의 교환·읽기·쓰기와 접근 순서를 지원하는 저수준 수단이다. 락의 소유자가 누구인지, 획득하지 못한 프로세스를 어떻게 대기시키는지는 여전히 L2 Lock Manager의 정책이다.

**구현 계약:** 기존 aligned 32-bit exchange, relaxed/acquire load, release store 유지. 단일 CPU에서도 인터럽트 및 컴파일러 순서 계약이 필요하며, atomic 자체는 데이터 객체의 수명이나 다중 연산 임계구역을 보장하지 않는다. lock/wake 정책은 L2 소유. GCC atomic backend가 별도 runtime library 호출을 유발하지 않는지 빌드 검증.

## 6. PIC — 장치의 인터럽트 요청을 전달하고 완료 처리하는 방법

PIT나 키보드에서 CPU로 인터럽트 요청이 전달되려면 PIC(Programmable Interrupt Controller)가 필요하다. PIC는 IRQ별 요청을 허용하거나 차단할 수 있다. 여기에서 mask는 특정 IRQ가 전달되지 않게 하는 상태이고, unmask는 해당 요청을 전달할 수 있게 하는 상태이다. CPU 전체 IF 제어와 특정 IRQ의 PIC mask 제어는 서로 다른 동작이다.

예를 들어 키보드 IRQ1의 Handler가 준비되기 전에 PIC가 IRQ1을 전달하면 실행 환경이 아직 불완전할 수 있다. 그래서 부팅에서는 모든 IRQ를 우선 마스킹하고, Interrupt Manager가 처리할 준비가 된 IRQ만 허용한다.

**초기화 및 동기화 계약:**

초기 IF=0, Master/Slave vector base 0x20/0x28. 모든 IRQ masked로 초기화. 실제 IRQ handler가 등록되고 관련 L2 컴포넌트 준비 후 Interrupt Manager만 필요한 IRQ를 활성화한다. 기존 pic_init_keyboard_only는 최종 전환 시 일반 init + IRQ1 enable로 대체하며, 현재 기본 이미지를 깨뜨리지 않는 순서로 이행한다.

- mask/unmask는 IRQ token을 own scope에서 획득하고 mask read-modify-write 및 cascade 변경 후 복원한다. blocking/heap 금지.
- IRQ2는 내부 cascade 전용. Slave line 하나라도 unmasked면 Master IRQ2도 unmasked, 전부 masked면 IRQ2 masked. Slave line을 변경하기 위해 L2가 PIC 연결을 이해할 필요 없다.
- IRQ0/1 등 다른 bit는 보존. mask snapshot은 관측값이며 장기 claim 또는 변경 권한이 아니다.
- EOI는 정상 slave IRQ면 Slave 후 Master 순서, master IRQ면 Master만 수행. Spurious IRQ7/15는 아래의 수락 검사에서 걸러낸다. EOI 완료 및 Interrupt Manager의 안전 지점 검증 후 Scheduler 전환 가능. HAL은 dispatch하지 않는다.
- 다중 register 변경 동안 maskable IRQ 차단. CPU fault/NMI는 별도 정책; mask 갱신은 해당 문맥에서 호출하지 않는다.
- **M02-B:** 유효 IRQ는 0..15 중 IRQ2 제외. invalid 입력은 PIC_INVALID_ARG를 반환하고 I/O 및 출력 인자를 변경하지 않는다. IRQ2는 외부 API로 직접 제어하지 않는다.

### 6.1 목표 인터페이스와 오류

상위 코드가 'IRQ 10을 활성화하라'고 요청하면 HAL은 PIC의 두 장치가 어떻게 연결되는지 알아서 처리한다. 잘못된 IRQ 번호를 입력하면 레지스터를 건드리지 않고 명시적인 오류를 반환한다. 수락 검사와 EOI를 분리하여 Interrupt Manager가 실제 Handler를 호출해야 하는 경우와 그냥 종료할 경우를 구분할 수 있도록 한다.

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

PIC에 요청이 전달된 뒤 장치의 요청이 사라지는 경우 실제 처리할 인터럽트가 없는데도 CPU에 IRQ7 또는 IRQ15가 전달될 수 있다. 이를 Spurious IRQ라고 한다. 이런 IRQ에 일반 Handler를 호출하거나 항상 같은 EOI를 보내는 것은 적절하지 않다. 이를 HAL 내부에서 구분하도록 설계했다.

IRQ7 및 IRQ15는 ISR(In-Service Register, 현재 처리 중인 IRQ 비트를 나타내는 레지스터)의 해당 컨트롤러 bit 7을 확인한다. OCW3로 ISR을 선택해 읽고, 필요하면 IRR 선택으로 복구한다. 짧은 IRQ-save 영역에서 수행한다. 다른 정상 IRQ는 별도의 ISR 검사를 하지 않는다.

| 수락 결과 | HAL 동작 | Interrupt Manager 동작 |
|---|---|---|
| IRQ7 ISR bit7=0 | EOI 없음 | handler 호출하지 않음, 일반 EOI 생략 |
| IRQ15 ISR bit7=0 | Master에 EOI만 전송 | handler 호출하지 않음, 일반 EOI 생략 |
| 정상 master IRQ | 수락 시 EOI 없음 | handler 실행 후 pic_eoi → Master EOI |
| 정상 slave IRQ | 수락 시 EOI 없음 | handler 실행 후 pic_eoi → Slave EOI → Master EOI |
| 잘못된 IRQ/NULL out | 오류 반환, port 접근/출력 수정 없음 | 오류 진단, 잘못된 IRQ를 정상 처리하지 않음 |

PIC는 ISR 확인과 기계적인 EOI만 수행한다. Interrupt Manager가 handler 호출 및 frame을 관리하며, 정상 IRQ0에서 Timer Manager가 tick/재스케줄 요청을 기록해도 실제 switch는 EOI 후 안전 지점에서만 허용한다. Spurious에는 해당 handler나 추가 EOI를 실행하지 않는다.

### 6.3 Cascade 변경 예시 — IRQ10을 활성화하면 내부에서 무슨 일이 일어나는가?

PIC는 Master(IRQ0~7)와 Slave(IRQ8~15)로 연결되어 있다. Slave의 요청이 CPU로 전달되려면 Master의 IRQ2 경유로 들어가야 한다. 따라서 IRQ10을 하나 활성화할 때 실제로는 Slave의 해당 비트와 Master IRQ2의 마스크를 함께 갱신한다. 이 사실을 L2 호출자에게 요구하면 특정 하드웨어의 구조가 상위 계층까지 새어나가므로 HAL이 두 레지스터를 일관되게 관리한다.

예를 들어 `pic_unmask_irq(10)` 한 번이 내부에서는 아래 순서로 동작한다. 다른 IRQ가 중간에 끼어들어 마스크 값의 변경이 손실되지 않도록 IRQ 토큰으로 짧은 제어 구간을 보호한다.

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

PIT는 프로세스를 실행할 시간을 제한하고 시간의 흐름을 계수할 수 있도록 일정한 주기로 IRQ0를 발생시키는 장치다. Scheduler가 직접 PIT 레지스터를 설정할 필요는 없다. Timer Manager가 `pit_configure(FrequencyHz)`를 사용해 200Hz를 요청한다. HAL은 하드웨어의 기준 클럭을 이용하여 몇 번의 입력 펄스마다 IRQ를 발생시킬지 계산한다. 그 정수 값을 Divisor라고 한다.

~~~text
Timer Manager: 200Hz 요청
  -> HAL: 1,193,182 / 200 = 5965 (내림)
  -> PIT: Channel 0을 Mode 2로 설정
  -> 하드웨어: 약 5ms마다 IRQ0 생성
~~~

**설정 및 입력 검증 계약:**

**M04-A / M05-B:** Channel 0, Mode 2 (rate generator), binary, low byte 후 high byte. 명목 입력 클럭 1,193,182Hz를 요청 주파수로 나눈 몫을 내림하여 divisor를 얻는다. 0Hz 및 divisor가 Mode 2의 유효 범위 [2,65536] 밖이면 PIT_INVALID_ARG, port write 없음. 65536은 하드웨어의 16bit 0 encoding으로 쓴다. 200Hz 요청 → 5965 → 명목 약 200.03Hz, tick 간격은 시스템 정책상 명목 5ms로 취급한다. 주파수 요청·검증은 PIT HAL 내부이며 반환형은 기존 PitResult다. PIT 설정 이후에도 자동으로 IRQ0를 unmask/enable하지 않는다. Timer Manager가 tick 계수/5ms nominal 정책을 소유하고 IRQ Manager 경유 enable, Scheduler는 tick을 사용한다. 실제 주파수 반환 인터페이스는 도입하지 않는다.

### 7.2 VGA — 기존 구현 및 호출 규약 유지

기존 ToyOS에서 화면에 문자를 출력하고 커서를 갱신하던 동작을 그대로 활용한다. VGA HAL은 지정된 위치의 셀이나 커서만 조작한다. 문자열이 화면 끝에 도달했을 때 줄을 바꾸거나 스크롤하는 등의 동작은 L2 Console이 결정한다. 같은 화면 셀에 접근하는 여러 코드의 출력 정책도 Console이 담당한다.

**구현 계약:**

**M08-A:** 기존 80x25 cell read/write, cursor API 유지. 커서 및 cell index 범위(0..1999)는 L2 Console이 보장하며 HAL은 별도 검증이나 enum 반환을 추가하지 않는다. 스크롤/문자열/텍스트 속성 정책 및 동시 출력 정책은 L2. MMIO는 volatile 접근, Paging에서 VGA의 필요한 페이지를 명시적으로 매핑한다.

### 7.3 Serial — 긴급 진단의 제한된 대기

Paging이나 Scheduler 구현 중 치명적인 오류가 발생하면 정상적인 로그 시스템을 더 이상 사용할 수 없을 수 있다. 이때 UART(Serial 통신 장치)에 직접 한 바이트씩 출력하면 QEMU 등의 환경에서 오류 원인을 확인하는 별도의 경로를 확보할 수 있다.

UART가 앞선 바이트를 전송 중일 수 있으므로 바로 다음 바이트를 기록하는 것은 적절하지 않다. THRE(송신 레지스터가 비어 있음을 나타내는 상태 비트)를 반복 확인하고 준비되면 한 바이트를 기록한다. 반복 확인(Polling)은 단순하지만 장치가 준비되지 않을 경우 무한히 대기할 수 있으므로 횟수 제한을 둔다.

~~~text
serial_try_write(byte)
  장치가 초기화되지 않았음 -> SERIAL_UNAVAILABLE
  최대 100,000회:
    이전 IRQ 상태 보존, 짧게 IRQ 제한
    UART 전송 가능 여부 확인
    준비됨 -> byte 출력, IRQ 복원, SERIAL_OK
    준비 안 됨 -> IRQ 복원 후 다음 검사
  횟수 초과 -> SERIAL_TIMEOUT
~~~

**설정값과 세부 구현 계약:**

**M06-A / M07-B:** COM1(기존 PC UART 기본 포트 0x3F8), 115200 baud, 8N1, 최대 100,000회 상태 검사 per byte. UART 인터럽트 비활성화. 일반 1.8432MHz UART의 divisor 1을 설정하는 것은 구현 기본값이다. serial_init은 Boot에서 장치 설정 및 가용성 점검, 성공 후에만 초기화 상태를 공개한다. scratch register 검사(write/read 후 복원)를 가용성 확인의 구현 기본값으로 사용하되 실제 물리 장치의 모든 상태가 검증됐다는 뜻은 아니다. serial_try_write는 미초기화/사용 불가 시 SERIAL_UNAVAILABLE, 전송 가능 상태가 되면 1바이트 전송 후 SERIAL_OK, 검사 한도에 도달하면 SERIAL_TIMEOUT. 100,000회는 시간 단위가 아니며 CPU/에뮬레이터에 따라 소요 시간이 달라진다. UART IRQ, 출력 queue, DMA, 동적 메모리 없음. Timer/PIT 초기화와 관계없이 사용. 일반 다중 문자 출력 직렬화는 L2 Logger/Console, 긴급 경로는 lock-free best effort; HAL은 전체 문자열의 원자성 또는 문자 순서의 전역 보장을 주장하지 않는다. 각 검사에서 짧게 IRQ 상태를 저장/disable하고 THRE 확인과 해당 포트 write를 묶어 다른 IRQ 출력과 경쟁하지 않도록 한다. 아직 준비되지 않았으면 즉시 IF를 복원 후 다음 검사; 호출자가 원래 IF=0이면 그대로 유지한다. 전체 polling에 걸쳐 임의로 IRQ를 enable하지 않으며 Scheduler 호출이나 block은 없다. 초기화 또는 출력 실패를 상위에 반환; 상위는 VGA 경로를 고려하며 Serial 오류로 panic 진단 자체를 반복 호출하지 않는다.

## 8. 초기화 의존성과 후속 연동

![HAL 초기화 선행 관계](uml/v0.4/hal_init_dependencies.svg)

그림은 단일 선형 실행 순서가 아니라 필수 선행 조건이다. 예를 들어 Serial 진단은 준비된 시점부터 사용할 수 있지만 최종 IRQ 활성화의 필수 조건은 아니다. 반면 CPU 예외 처리 경로 없이 Paging을 먼저 활성화하면 주소 설정이 잘못되었을 때 오류를 처리할 수 없으므로 의존 순서를 무시하면 안 된다.

전체 부팅 과정의 큰 흐름을 설명하면 다음과 같다.

1. **기존 Bootloader와 Kernel Entry 완료.** IF=0을 유지하여 하드웨어 IRQ가 아직 불완전한 커널에 전달되지 않게 한다. BootInfo를 커널 소유 메모리로 복사하고 최소 진단을 준비한다.
2. **런타임 Descriptor 및 예외 환경 준비.** Runtime GDT/TSS와 최소 IDT를 구성하고 CPU에 적용한다. VGA/Serial 진단은 준비된 후부터 사용한다.
3. **Paging 준비.** L2가 커널 Page Directory를 만든다. Double Fault(예외 처리 도중 다시 발생하는 특정 예외)를 처리할 비상 TSS에 유효한 CR3를 연결한 뒤 CPU의 PG/WP를 활성화한다.
4. **IRQ와 타이머 준비.** PIC를 초기화한 직후에는 모든 IRQ를 마스킹한다. 필요한 Handler를 등록하고 Timer/PIT 및 해당 L2 모듈의 준비를 완료한 뒤 Interrupt Manager가 필요한 IRQ만 unmask한다. 2~4의 독립된 작업은 선행 조건을 지키는 한 병행할 수 있다.
5. **IRQ 활성화 최종 관문.** Paging/예외 처리, IRQ Handler, Timer 및 기타 필수 Manager가 안전한 상태임을 확인한 후에만 IF를 활성화한다.
6. **실행 문맥 전환.** Scheduler와 Ring3 실행의 실제 시작 조건 및 전환 규약은 후속 통합 DD에서 확정한다.

순서는 부분 순서이며 Kernel Main 최종 orchestration은 후속 DD에서 구체화한다. BootInfo 원본과 임시 GDT의 예약 RAM은 각각 커널 복사 완료 및 런타임 GDT 교체·참조 종료 등 기존 회수 조건을 채우기 전까지 회수하지 않는다. 기존 smoke kernel은 정상 Runtime HAL 연결을 보장하지 않으므로 통합 전 부팅 검증 필요.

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
