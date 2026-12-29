# ToyOS v0.4 — HAL 상세 설계 (주요 결정 확정 / 세부 기본값 검토 중)

2026-12-29 · [공통 DD](DD_v0.4.md) · [AD](AD_v0.4.md) · [공개 인터페이스](INTERFACES_v0.4.md) · [결정 이력](DECISIONS_v0.4.md)

> 상태: 사용자 승인 주요 정책의 설계 체크포인트. 세부 선택 M01~M08은 미확정이며 TODO-03 구현 전에 확정한다. 현재 코드와 공개 API 색인은 기존 후보 상태이고 이 문서는 목표 계약이다. 부팅/실행 테스트는 미실행 상태다.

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

아래 화살표는 호출자 → 제공자(점선) 또는 하드웨어 사건(보라색 실선)이다. Scheduler가 Descriptor Manager의 공개 ESP0 갱신 API를 사용하는 것은 동일 계층의 단방향 호출이며 Descriptor Manager는 Scheduler를 호출하지 않는다. IRQ 하드웨어 진입은 일반 API 역호출이 아니다.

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
    T -.->|"tick / resched"| S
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

IrqState는 호출 전 IRQ 상태를 나타내는 값 타입(명시적 토큰)이다. HAL은 IF 저장/disable 및 토큰 기반 복원만 제공하고, 전역 depth/PCB/선점 정책을 관리하지 않는다. 토큰은 같은 실행 문맥의 정상적인 LIFO/one-shot 범위로 사용한다. C wrapper는 scalar flags primitive를 호출하여 구조체 반환 ABI 불일치를 방지한다. 토큰의 정확한 flags 보존/복원 표현은 M01에서 결정한다. CLI는 maskable IRQ만 제한하며 NMI/예외 차단이나 preempt_disable을 뜻하지 않는다.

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
- EOI는 정상 slave IRQ면 Slave 후 Master 순서, master IRQ면 Master만 수행. spurious IRQ7/15 처리 방식은 M03에서 확정한다. EOI 완료 및 Interrupt Manager의 안전 지점 검증 후 Scheduler 전환 가능. HAL은 dispatch하지 않는다.
- 다중 register 변경 동안 maskable IRQ 차단. CPU fault/NMI는 별도 정책; mask 갱신은 해당 문맥에서 호출하지 않는다.
- 유효하지 않은 line 또는 직접 IRQ2 요청의 처리 정책은 M02에서 확정한다.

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

PIT: Timer Manager가 200Hz를 요청. HAL은 요청 범위, 양의 주파수 및 유효 divisor를 실제 I/O 전에 검증한다. Channel 0만 사용. mode 및 rounding은 M04~M05. 16비트 divisor의 0 encoding은 실제 65536으로 취급할 경우 명확하게 처리한다. PIT 설정 이후에도 자동으로 IRQ0를 unmask/enable하지 않는다. Timer Manager가 tick 계수/5ms nominal 정책을 소유하고 IRQ Manager 경유 enable, Scheduler는 tick을 사용한다. 실제 주파수 반환 인터페이스는 도입하지 않는다.

VGA: 기존 80x25 cell read/write, cursor API 유지. 커서 및 cell 범위(0..1999)는 호출자가 보장하는 계약이며 새 검증 정책은 M08. 스크롤/문자열/텍스트 속성 정책 및 동시 출력 정책은 L2. MMIO는 volatile 접근, Paging에서 VGA의 필요한 페이지를 명시적으로 매핑한다.

Serial: serial_init은 Boot에서 장치 설정 및 가용성 점검, serial_try_write는 준비 상태를 제한 횟수 polling하고 1바이트만 쓰며 SERIAL_TIMEOUT/SERIAL_UNAVAILABLE을 반환한다. 장치 기본 설정(M06), polling budget/가용성 검사(M07)는 미확정. UART IRQ, 출력 queue, DMA, 동적 메모리 없음. Timer/PIT 초기화와 관계없이 사용. 일반 다중 문자 출력 직렬화는 L2 Logger/Console, 긴급 경로는 lock-free best effort; HAL은 전체 문자열의 원자성 또는 문자 순서의 전역 보장을 주장하지 않는다. 전송 시 준비 확인과 port write 경계에서 IRQ 보호를 검토하고 polling 전체를 IRQ-off로 길게 유지하지 않는다. 초기화 또는 출력 실패를 상위에 반환; 상위는 VGA 경로를 고려하며 Serial 오류로 panic 진단 자체를 반복 호출하지 않는다.

## 8. 초기화 의존성과 후속 연동

(1) Bootloader / Entry의 IF=0, BootInfo 복사 및 진단 준비
(2) 최소 CPU/Serial/VGA, Runtime GDT/TSS 및 IDT 준비
(3) PIC all masked, IRQ handler 등록 준비, Timer/Paging/DF 의존성 충족
(4) L2 Paging 준비 → DF TSS의 CR3 바인딩 → PG/WP 적용
(5) 기타 Manager/Timer 초기화 완료 후 필요한 IRQ를 Interrupt Manager가 enable → 최종 IF gate
(6) Scheduler 및 Ring3 전환: 별도 통합 DD와 안전 지점 계약

순서는 부분 순서이며 Kernel Main 최종 orchestration은 후속 DD에서 구체화한다. A20/GDT 교체 이전에 boot 예약 메모리 회수 금지. 기존 smoke kernel은 정상 Runtime HAL 연결을 보장하지 않으므로 통합 전 부팅 검증 필요.

## 9. TODO-03 예상 분담 (세부 선택 확정 후)

| ID | 영역 | 직접 구현 핵심 |
|---|---|---|
| 03-1 | CPU/Port I/O, 통합 헤더 | CR0.PG/WP와 IRQ token primitive, 필요한 I/O/제어 명령 |
| 03-2 | PIC | Mask RMW 및 cascade 불변조건, 동작 검증 |
| 03-3 | PIT | 목표 주파수 → divisor 범위 및 변환 핵심 |
| 03-4 | Serial/VGA | Serial bounded poll 핵심, 기존 VGA 재사용 |
| 03-5 | 연동/검증 | GPT 보조 구현과 테스트 작성, 사용자 주요 경로 이해/리뷰, 기존 부팅 및 회귀 포함 |

배분은 예정이며 코드는 아직 변경하지 않는다. 별도 테스트 계획 및 결과 문서에서 PASS/FAIL/NOT RUN을 기록한다.

## 10. 일괄 선택할 남은 세부 사항 (미결정)

| ID | A | B | C |
|---|---|---|---|
| M01 IRQ token | flags 전체 저장, IF만 복원 | IF만 정규화한 토큰 | — |
| M02 PIC invalid line/IRQ2 | 호출 전제 + 개발용 trap | 공개 enum 오류 반환 | — |
| M03 spurious IRQ7/15 | HAL의 IRQ 수락 검사 및 EOI 규칙 | 이번 범위 제외, 문서상 한계 | — |
| M04 PIT channel 0 mode | Mode 2 rate generator | Mode 3 square wave | — |
| M05 PIT divisor rounding | 가장 가까운 정수 | 내림 | — |
| M06 UART 기본 설정 | COM1 115200 8N1 | COM1 38400 8N1 | — |
| M07 bounded poll budget | 10,000회 | 100,000회 | 1,000,000회 |
| M08 VGA index | 기존 caller precondition 유지 | invalid index 검사 후 오류 반환(인터페이스 변경) | — |

Serial 가용성 검사는 scratch-register read/write/restore 방식의 구현 기본값 후보이며 장치 확정 및 full hardware validation을 의미하지 않는다. 실제 UART의 지원 여부는 실행 테스트에서 확인한다. 모든 선택은 사용자 확인 후 확정한다.

## 11. UML 원본

- [HAL component diagram (PlantUML)](uml/v0.4/hal_components.puml)
- [IRQ token / PIC sequence diagram (PlantUML)](uml/v0.4/hal_irq_sequence.puml)

위 본문 Mermaid 도식은 GitHub에서 읽기 위한 표현이며, PlantUML 원본은 편집 가능한 UML 자료다. UML 렌더링/빌드/실행 검증은 별도로 수행한다.
