# Interrupt / Exception 상세 설계서 v0.4 — TODO-04

2026-12-31 · 설계 확정 / 구현·시험 미실행 · 기준 코드 [40e886f](https://github.com/tomas-jeong543/security/commit/40e886f716a983381a134003857533c69455f33f) (HAL CI #92 성공)

[상위 SRS](SRS_v0.4.md) · [AD](AD_v0.4.md) · [공통 DD](DD_v0.4.md) · [HAL DD](DD_HAL_v0.4.md) · [API Index](INTERFACE_API_INDEX_v0.4.md) · [Test Plan](TEST_PLAN_v0.4.md)

## 1. 목적 및 읽는 순서

이 모듈은 CPU가 프로그램의 일반 실행을 중단하고 커널로 제어를 넘길 때, 올바른 진입점과 스택을 선택하고 원인을 파악하여 처리하거나 안전하게 종료한다.
초심자는 §2(흐름) → §3(결정) → §4(부팅 준비) → §5(스택) → §6(IRQ) → §7(예외) 순으로 읽으면 된다. §8~10은 구현·시험 담당자용 계약이다.

| 개념 | 무엇을 하는가 | 예시 |
|---|---|---|
| GDT (Global Descriptor Table) | 코드·데이터 세그먼트, 권한 및 TSS 위치 설명 | Ring0/3 코드 selector |
| TSS (Task State Segment) | 권한 상승 때 사용할 커널 스택 제공; 별도 DF TSS는 비상 실행 환경 제공 | Ring3 → Ring0에서 SS0:ESP0 |
| IDT (Interrupt Descriptor Table) | 벡터 번호로 CPU가 사용할 진입점/게이트를 찾는 표 | IRQ1→0x21→키보드 stub |
| ISR Stub | CPU가 저장하지 않은 레지스터를 보존하고 C 핸들러 호출 | NASM 진입·복귀 코드 |
| Interrupt Frame | 중단된 실행의 레지스터 및 CPU 복귀 정보 | EIP/CS/EFLAGS와 error code |
| IRQ / EOI | 장치 이벤트 / PIC에 처리 종료 통지 | 키보드 IRQ1 |
| Exception / #PF / #DF | CPU가 감지한 예외 / Page Fault / Double Fault | 잘못된 주소 접근 / 예외 전달 실패 |
| CPL / DPL / IF | 현재 실행 권한 / 진입점 허용 권한 / maskable IRQ 허용 플래그 | CPL3에서 DPL0 gate에 INT 금지 |
| CR2 | 마지막 Page Fault의 선형 주소 | #PF 진입 직후 읽음 |

범위: L2 Descriptor Manager, Interrupt Manager/ISR, Timer, Fault, Panic/Emergency Log. 기존 Keyboard 큐 유지. L1 CPU/PIC/PIT/VGA/UART는 재사용한다. Paging, Scheduler, Ring3/syscall 본체, 전체 자원 회수, 일반 로그의 고급 동기화는 후속 단계이다.

## 2. 전체 구조와 데이터 흐름

```mermaid
flowchart TD
    K["L3 Kernel Main: 부팅 조립"] --> D["L2 Descriptor Manager: GDT/TSS"]
    K --> I["L2 Interrupt Manager: IDT/IRQ"]
    CPU["CPU / PIC: 하드웨어 사건"] -.-> S["ISR Stub (NASM): Frame 저장"]
    S --> I
    I --> T["Timer: tick 증가"]
    I --> B["Keyboard: 스캔코드 큐"]
    I --> F["Fault: 예외 분류"]
    F --> P["Panic / Emergency Log"]
    T --> SC["Scheduler: 후속 연동/재스케줄 요청"]
    F --> SC
    I --> SC
    I --> H["L1 HAL: CPU/PIC"]
    D --> H
    T --> PIT["L1 PIT"]
    P --> OUT["L1 VGA/Serial"]
```

실선은 허용된 호출/설정 의존, 점선은 하드웨어 제어 인계이며 일반 API 역호출이 아니다. Scheduler는 Dispatcher를 역호출하지 않는다. L3 Kernel Main은 실제 부팅 조립을 수행하고, L2는 L4 syscall 주소만 받아 해당 gate를 등록한다. Double Fault는 일반 ISR을 거치지 않는 별도 task gate 경로이다.

예: 키보드를 누르면 PIC가 IRQ1을 CPU에 전달 → IDT[0x21]의 stub → frame 저장 → dispatcher의 PIC 수락 검사 → keyboard_handler가 포트 0x60에서 scan code를 읽어 큐에 넣음 → dispatcher가 EOI → 원래 실행으로 복귀. Shell은 정상 문맥에서 큐를 꺼낸다.

## 3. 정책 및 상세 결정 추적

기존 확정: x86 32-bit 단일 CPU/BIOS/QEMU, 5계층/DAG(KD-10), software context switch(KD-03), safe-point preemption(KD-04), PIT 200Hz(SD-08), int 0x80(SD-14/15), DF 전용 TSS/stack(CV-05), VGA+Serial(SD-36). DD-C01~24의 계약 적용.

| ID | 사용자 선택 | 상세 구현 규칙 |
|---|---|---|
| IE-01 | 1.B | 공통 InterruptFrame + CPL 변경 때만 뒤따르는 user ESP/SS |
| IE-02 | 2.A/B 절충 | 단계적 초기화: early 예외 0~31(예약 포함 안전 fail-stop), DF task gate; device 단계 PIC 16개 안전 stub, 실제 handler IRQ0/1만 연결. syscall gate는 실제 L4 entry 준비 후. 나머지 IDT non-present |
| IE-03 | 3.B | 불변 16-entry 함수 포인터 테이블. 런타임 등록/해제 없음 |
| IE-04 | 4.B | 실제 미등록 IRQ: mask → bounded 진단 → EOI → 복귀; spurious는 기존 HAL 전용 규약 |
| IE-05 | 5.B | 제한적 중첩: IRQ1의 안전한 handler 구간에 IRQ0만 허용; IRQ0 및 기타 IRQ 중첩 없음. 최외곽에서만 스케줄 가능 |
| IE-06 | 6.B | 64-bit tick의 high-low-high 재검증. 32-bit 원자 접근, IRQ0 단일 writer |
| IE-07 | 7.B | 필수 진단 + 유효한 전체 일반/segment/복귀 레지스터 + 최근 일반 fault record 1개 |
| IE-08 | 8.B | 일반 Console과 독립된 Panic 전용 최소 출력. 기존 HAL primitive는 공유 |

IE-02에서 PIC 16개 gate를 두는 이유: handler가 없는 실제 IRQ도 IE-04에 따라 마스킹하려면 CPU가 dispatcher에 도달해야 한다. 이는 16개 드라이버를 구현하겠다는 뜻이 아니다. IRQ2는 cascade 전용(직접 외부 IRQ API 금지). 0x80은 아직 미구현 syscall로 노출하지 않는다.
IE-05의 IRQ1/IRQ0 범위와 IE-06 재시도 상한/예외 fallback, 아래 수치·selector·자료구조는 선택을 구체화한 구현 기본값이며 시험에서 충돌 시 변경 근거를 남긴다.

## 4. 부팅 준비와 Descriptor Manager

### 4.1 Runtime GDT

GDT는 선형 주소와 권한을 규정하고 IDT는 그 GDT의 코드 selector를 사용한다. Bootloader의 임시 GDT를 바로 해제할 수 없다. Runtime GDT를 로드하고 CS/DS/ES/FS/GS/SS cache 및 TR을 교체한 뒤에만 기존 GDT의 참조가 끝난다.

| index | selector (사용 값) | 종류 | descriptor access |
|---:|---|---|---|
| 0 | 0x00 | Null | 0x00 |
| 1 | 0x08 | Ring0 flat code | 0x9A |
| 2 | 0x10 | Ring0 flat data | 0x92 |
| 3 | 0x1B | Ring3 flat code | 0xFA |
| 4 | 0x23 | Ring3 flat data | 0xF2 |
| 5 | 0x28 | 일반 available 32-bit TSS | 0x89 |
| 6 | 0x30 | DF available 32-bit TSS | 0x89 |

일반 세그먼트 base=0, limit=0xFFFFF, G=1(4KiB 단위), D/B=1(32-bit), L=0. 실제 범위 0~0xFFFFFFFF. Paging의 U/S, R/W가 추가 접근을 제한한다. TSS는 byte granularity, G=0, reserved=0, base=TSS 선형 주소, limit=103(104-byte TSS). CPU LTR은 normal TSS descriptor를 busy(0x8B)로 바꾼다. DF descriptor는 available 상태 유지.

8-byte GDT descriptor의 byte offset: 0~1 limit[15:0], 2~3 base[15:0], 4 base[23:16], 5 access, 6 limit[19:16]+flags(상위 nibble), 7 base[31:24]. GDTR/IDTR은 packed limit(u16)+base(u32)=6 bytes; limit는 표 전체 크기-1. bitfield 대신 명시적인 mask/shift를 사용하고 크기/offset을 static assert로 검증한다.

### 4.2 TSS와 DF 비상 환경

일반 TSS는 hardware context switch용이 아니다. Ring3 interrupt가 들어오면 CPU는 normal TSS의 SS0:ESP0으로 커널 스택을 선택한다. 일반 TSS SS0=0x10, ESP0=해당 kernel stack top, I/O bitmap offset=104(한계 밖 → IOPL0 사용자 I/O 차단). 나머지 필드는 zero 초기화한다. Scheduler 후속 연동에서 다음 프로세스 kernel stack으로 ESP0를 갱신한다.

32-bit TSS 주요 offset(바이트): backlink 0, ESP0 4, SS0 8, CR3 28, EIP 32, EFLAGS 36, ESP 56, ES 72/CS 76/SS 80/DS 84/FS 88/GS 92, LDT 96, trap 100, I/O map base 102. 구조체 전체 104 bytes, selector는 16-bit와 reserved 16-bit를 분리한다.

DF TSS는 일반 stack과 분리한다. EIP=DF 전용 ASM entry, ESP=비상 stack top, CS=0x08, 데이터/스택 selector=0x10, EFLAGS=0x2(IF off), I/O map base=104, CR3=검증된 kernel PD의 물리 주소. Paging 전에는 현재 안전한 부팅 환경으로 진입 가능하도록 구성하고, PG 활성화 전 반드시 최종 PD로 bind한다. AD §2의 0x300000–0x400000 예약 범위 내 비상 stack(기본 16KiB+4KiB guard)은 linker/메모리 DD 확인 후 할당. 전체 GDT/TSS/IDT/코드/stack/진단 MMIO는 공통 supervisor mapping에 존재해야 하며 TSS·GDT는 CPU busy bit/상태 갱신을 위해 writable이어야 한다. Guard는 paging 후 미매핑. 별도 TSS로 전환한 DF는 복구하지 않고 정지하며 IRETD하지 않는다.

### 4.3 IDT Gate 및 초기화

IDT[256]의 8-byte entry: offset low(0~1), selector(2~3), zero(4), attr(5), offset high(6~7). 일반 DPL0 32-bit interrupt gate attr=0x8E, DPL3 syscall=0xEE, DF(8) task gate=0x85(selector 0x30, offset/예약 필드 0). interrupt gate는 진입 시 IF를 내린다. 모든 예외는 DPL0; 실제 CPU 발생에는 gate DPL이 소프트웨어 INT의 권한 검사처럼 적용되지 않는다.

| 단계 | 전제 | 수행 / 다음 조건 |
|---|---|---|
| 0 | Stage2/Entry 완료, IF=0, PG=0 | 최소 부팅 진단 가능, 기존 stack 유지 |
| 1 | 검증한 stack 및 정적 저장소 | GDT/TSS 구성 → LGDT → segment reload → LTR |
| 2 | runtime GDT 유효 | IDT zero → 예외 0~31 등록(8은 task gate) → LIDT |
| 3 | 향후 Memory 준비 | DF PD bind 및 필수 mapping 검증 후 PG/WP; TODO-04 단독에서는 paging 이전 환경 시험 |
| 4 | early IDT 준비 | PIC all masked/remap → IRQ stub 설치 → PIT 200Hz 설정, tick zero, keyboard queue 정상 |
| 5 | device/diagnostic 준비 | IRQ0/1만 unmask, 마지막 IF enable; 기존 Shell 회귀 |
| 6 | L4·Scheduler 준비(후속) | IF=0에서 DPL3 gate 등록, 검증된 ESP0, user frame/stack 준비 후 Ring3 진입 |

전제 미충족/중복 초기화/잘못된 주소는 enum 오류로 반환(실패 출력 및 기존 상태 보존); 필수 부팅 실패는 Kernel Main이 interrupt enable 없이 panic. 하드웨어 적용 뒤 복구할 수 없는 오류는 fail-stop. PIC 준비 후 start는 한 번만; 실패 시 마스크 유지 또는 모두 다시 마스크. 일회성 부팅 구성 중에는 IF=0 유지, 도중 하드웨어 예외/NMI가 발생할 가능성은 사라지지 않는다.

## 5. C/NASM Interrupt Frame ABI (IE-01)

CPU는 인터럽트 발생 시 돌아갈 EIP, CS, EFLAGS를 저장하고, CPL3→0이면 기존 ESP/SS도 저장한다. 일부 CPU 예외만 error code를 추가한다. Stub은 error code가 없으면 0을 push한 뒤 공통 vector를 push한다. 정상 entry 순서: pushad → DS/ES/FS/GS를 zero-extended dword로 저장 → 커널 data selector로 교체 → CLD → C 호출. C ABI stack alignment를 별도 보조 동작으로 맞추되 frame 주소는 보존한다. 복귀는 역순/IRETD.

정확한 공유 ABI 기본값(스택 낮은 주소부터, 4B 단위):

| Offset | 필드 | 저장자 |
|---:|---|---|
| 0,4,8,12 | gs, fs, es, ds | stub (selector 저 16bit) |
| 16,20,24,28 | edi, esi, ebp, esp_saved | PUSHAD |
| 32,36,40,44 | ebx, edx, ecx, eax | PUSHAD |
| 48,52 | vector, error_code | stub / CPU |
| 56,60,64 | eip, cs, eflags | CPU |
| 68,72 | user_esp, user_ss (선택) | CPU, CPL3→0만 |

공통 frame 68B, Ring3 확장 8B(총 76B). esp_saved는 PUSHAD 직전 ESP로, user ESP가 아니다. frame의 CS & 3으로 확장 여부를 판단한다. CPL0에서는 +68/+72를 읽거나 쓰지 않는다. NASM equ와 C offsetof/sizeof를 자동 검증하고 public C struct와 일반 관리 객체를 구별한다.

기준 x86 예외에서 hardware error code가 있는 vector는 8,10,11,12,13,14,17이며 8은 task gate 전용. 선택적 CPU 기능(#CP 21, #VC 29, #SX 30 등)은 현재 QEMU baseline 미사용으로 기능 enable 전 별도 ABI 확인 필요; 예약 벡터는 non-error fallback, 실제 지원 feature에 따라 stub 분류를 업데이트한다. CPU error-code exception은 소프트웨어 INT로 흉내 내지 않는다(동일 vector라도 hardware error code 미생성 가능). 모든 IRQ 및 syscall(소프트웨어 INT)은 synthetic zero.

C handler는 frame을 호출 동안만 빌린다. 반환 후 일반 코드에 저장 금지. Scheduler 이후 실제 Context Switch 시에는 현재 스택을 PCB 소유로 보존하고, 별도 합의된 off-stack 전환 ABI로 다른 frame에서 복귀한다. TODO-04에서는 기존 frame으로만 복귀. Segments 복원 중 임의 사용자 selector를 읽어 역참조하지 않고 IF=0, EOI 완료 상태로 IRETD. FPU/SIMD context는 현재 범위 밖이며 커널 컴파일에서 사용하지 않는다.

## 6. IRQ Dispatcher / Timer

### 6.1 IRQ 라우팅

고정 table: IRQ0→timer_irq, IRQ1→keyboard_handler, IRQ2→cascade 전용, 3~15→NULL. IDT stub은 모두 vector를 전달. PIC vector 범위를 검사한 뒤 irq=vector-0x20. IRQ2를 실제 장치로 dispatch하면 안 되므로 하드웨어/설정 불변식 위반으로 panic(일반 mask/eoi API 호출 금지).

```mermaid
flowchart TD
    A["IRQ gate 진입: IF=0, depth++"] --> B["pic_accept_irq"]
    B -->|오류| P["Panic: 복귀 금지"]
    B -->|spurious| Z["추가 EOI 없음"]
    B -->|accepted| C{"handler 존재?"}
    C -->|아니오| M["IRQ mask → bounded log"]
    C -->|예| H["handler (IRQ1만 제한적 중첩)"]
    M --> E["IF=0, pic_eoi"]
    H --> E
    E --> Q["depth--"]
    Z --> Q
    Q --> S{"최외곽 & Scheduler ready?"}
    S -->|예| R["scheduler_irq_return: 안전 조건 검사"]
    S -->|아니오| I["Frame 복원"]
    R --> I
    I --> J["IRETD"]
```

pic_accept_irq(7/15)가 false면 HAL이 필요한 spurious 대응을 완료한다(IRQ7 EOI 없음, IRQ15 Master-only EOI); dispatcher는 추가 EOI 금지. accepted=true인 정상 IRQ는 IRQ0/1/미등록 모두 정상 복귀 전에 정확히 한 번 pic_eoi. Slave EOI 순서도 HAL 소유. PIC 실패는 불변식 파괴로 panic. 미등록 IRQ는 pic_mask_irq 성공 후 오류 기록을 시도(로그 실패에도 EOI)하고 재활성화는 향후 명시적 정책 없이는 하지 않는다.

### 6.2 제한적 중첩(IE-05)

PIC fixed priority/fully nested mode, master IRQ0이 IRQ1보다 높은 우선순위, non-specific EOI 및 in-service 상태를 전제로 한다.
- 모든 gate 진입은 IF=0; IRQ depth를 증가시키고 PIC 수락 검사 및 frame/segment 준비가 끝나야 한다.
- IRQ1 handler의 짧은 구간만 STI 허용. IRQ1 in-service 상태를 계속 유지하고 EOI를 앞당기지 않는다. PIC에 의해 더 낮은 우선순위 장치와 동일 IRQ1은 차단되고, IRQ0만 선점 가능하다. IRQ0 handler는 IF=0을 유지하며 다른 maskable IRQ를 허용하지 않는다.
- IRQ1 구간에서는 blocking/스케줄링/일반 Console/공유 lock 금지; 기존 queue는 단일 producer 유지. CLI로 window를 닫은 뒤에만 EOI 및 depth 감소. PIC mode나 마스크 전제가 맞지 않으면 window를 열지 않고 오류를 진단한다.
- IRQ depth는 정상 IRQ뿐 아니라 spurious 분기까지 짝지어 관리. 중첩 IRQ0의 EOI 후 depth가 1이면 reschedule 요청만 남긴다. 가장 바깥 IRQ1 EOI 완료 후 depth=0일 때만 Scheduler return hook 후보가 된다. safe-point, preempt_count, lock-held 조건은 Scheduler가 검사한다.
- 이 설계에서 maskable IRQ의 최대 depth는 2이며 exception/NMI/DF는 별도 경로. STI 직후 한 명령 지연도 고려해 window 시험. IRQ0 도중 handler 재진입은 불허.

### 6.3 64-bit Tick (IE-06)

timer_init()은 masked 상태에서 PIT HAL에 FrequencyHz{200} 요청; HAL의 divisor 내림 규칙 유지(명목 5ms, 1193182/5965 약 200.03Hz). tick은 wall-clock이 아니라 수신한 IRQ0 개수다. IRQ0 writer 하나가 low를 증가시키고 0으로 wrap하면 high++(둘 다 32bit). writer는 IF=0, 중첩 금지. 각 word는 자연 정렬 32-bit atomic relaxed access로 읽고 쓰며, reader의 high→low→high와 writer의 low→high 순서를 compiler barrier로 고정(x86 단일 CPU의 정렬 32bit 접근 전제), 64-bit atomic/라이브러리 lock 금지. 외부 TickCount는 기존 uint64_t 값으로 조립.

```c
// 알고리즘 예시: 실제 atomic accessor 이름은 구현 단계 확정
hi1 = read_high();
lo  = read_low();
hi2 = read_high();
if (hi1 == hi2)
    return ((uint64_t)hi2 << 32) | lo;
// 다르면 high rollover 중 읽었으므로 재시도
```

단일 CPU에서 IRQ0 writer가 완료된 뒤 reader가 복귀하므로 high-low-high가 일치할 때 유효한 snapshot이다. IRQ0 자체는 갱신 완료 후, IRQ1/일반 문맥은 읽기 가능; writer 중간을 관측할 수 있는 NMI/동기 exception/Panic에서는 이 API 금지. 정상 경로는 IF 변경 없이 재시도하며, 계약의 bounded 요구를 위해 기본 2회 불일치 시 짧은 IRQ-save/restore snapshot으로 fallback(방어용, 일반 알고리즘 B 유지). wrap 테스트에서 low=0xFFFFFFFF→0, high+1 및 이전 IF 보존을 확인. Scheduler 준비 이전에는 tick만 갱신하고, 이후 IRQ-safe scheduler_tick()으로 계수/aging/need_resched만 통지한다. 실제 전환은 Dispatcher의 최외곽 return 경계에서만 수행.

## 7. Exception/Fault/Panic

### 7.1 일반 예외

Exception Dispatcher는 IRQ와 분리하며 PIC accept/EOI를 호출하지 않는다. #PF(14)는 다른 처리/출력 전에 CR2 즉시 snapshot(다른 PF 발생 시 덮어쓰기 가능). Frame의 CS & 3으로 fault CPL 판단, error code가 의미 있는 vector만 해석. Ring0 및 회복 정책 없는 예외는 fail-stop. Ring3의 사용자 발생 보호 위반 등은 후속 Scheduler가 현 process 종료 기록/TERMINATED → off-stack 전환 → L3 Reaper에서 자원 회수. NMI/Machine Check/예약 불가능 벡터 또는 kernel 내부 불변식 파괴는 CPL3 중 발생했더라도 커널 전역 오류로 취급; 무조건 사용자 fault로 분류하지 않는다. TODO-04 단독에서는 Ring3 미진입; 준비되지 않은 종료 경로 호출은 panic. #BP/#DB 특별 복구·디버거 기능은 범위 밖.

#PF error code: P(bit0, 0=not-present/1=protection), W/R(bit1), U/S(bit2, fault access 권한), RSVD(bit3), I/D(bit4, 지원 조건에서 명령 fetch). 지원하지 않는 feature 비트는 raw 값 보존. fault CPL은 CS에서 판단하며 U/S와 혼동 금지. #PF 복구/demand paging 없이 kernel fault는 정지; user-copy 오류는 정상 유효성 검사/errno를 우선 사용.

IE-07 FaultRecord: 정적 1개, raw vector/error, CS/EIP/EFLAGS, GPR+segment, optional user ESP/SS + valid flag, PF CR2+valid, CPL을 값으로 복사. 외부 stack pointer 저장 금지. 최근 정상 기록을 새 완성된 기록으로 교체(단일 CPU IF off, 재진입 guard). panic 중 추가 fault 시 이전 기록 보존, 2차 최소 진단 후 halt. #DF는 normal frame이 없으므로 일반 snapshot과 별도 비상 진단으로 처리. 커널 일반 record에 무효 user fields를 채우거나 메모리 dump하지 않는다.

### 7.2 Double Fault (#DF)

예외 전달 자체가 실패하여 일반 kernel stack에 frame을 저장할 수 없을 때(예: stack guard fault 중 예외 진입 실패), CPU는 IDT[8] task gate를 통해 DF TSS로 hardware task switch한다. 새 비상 stack에서 error code 0을 CPU가 push할 수 있으므로 DF 전용 NASM entry가 이를 고려하여 C 호출 alignment를 맞추고 CLD; 일반 ISR frame 가정 금지. DF TSS의 EIP/CS/SS/ESP/CR3가 유효해야 한다. normal TSS backlink/저장 상태는 유효성 확인된 최소 진단에만 사용하고 임의 포인터를 따라가지 않는다. DF entry는 독립 marker 출력 후 halt; IRETD/Task return 금지. DF 자체 전달 실패(Triple Fault)는 소프트웨어 복구 보장 없음; QEMU 테스트에서 의도한 DF marker와 정지를 확인.

### 7.3 Panic 전용 출력(IE-08)

kernel_panic(reason, frame)은 _Noreturn: IF off → 재진입 여부 확인 → bounded 정적 출력(VGA/Serial) → cpu_halt_forever(). Console의 cursor/lock/heap/FS를 사용하지 않는다. VGA 전용 고정 영역/행, 독립 cursor, 범위 검사 후 HAL write; Serial은 기존 bounded try_write 사용(실패 시 그 문자 포기, 무한 반복 금지). 진단은 원인/벡터/error/EIP/CPL 및 유효한 PF/레지스터 포함. 예시 상한: 입력 메시지 160B, emergency 출력 전체 512B, UART HAL의 문자별 timeout 유지. 입력은 검증된 kernel 정적 문자열/유효 frame(또는 NULL)만; 사용자 포인터·무제한 문자열·동적 allocation 금지. log_emergency는 IF 상태 보존, 정상 반환 가능. 일반 LogLevel(DEBUG..ERROR)은 기존 AD 유지, 정상 Console과 긴급 출력 경로 분리. Panic은 안전한 최소 출력 best-effort이고 VGA/UART 모두 실패해도 halt.

## 8. API, 소유권 및 실행 계약

현재 [인터페이스 후보](INTERFACE_API_INDEX_v0.4.md)와 이름 유지. 다음 표는 상세 계약이며 아직 함수 구현은 없음. enum 성공 0, 실패 기존 모듈별 음수; 미구현 -127은 이행용이며 완료 후 제거. 일반 IRQ-safe라는 말은 blocking 허용을 뜻하지 않는다.

| API | 소유자 / 실행 문맥 | 계약 |
|---|---|---|
| descriptors_init(VirtAddr initial_stack, VirtAddr df_stack) | Descriptor / Boot PG=0 IF=0 | 정렬/범위/비중첩/예약 stack 검증, GDT/TSS 적용; 실패 시 공개 전 무변경 |
| descriptors_bind_df_directory(PhysAddr directory) | Descriptor / Boot IF=0 | 준비된 정렬 PD를 값으로 기록; Paging 전 필수, 실제 mapping 검증은 PD 소유 측 |
| descriptors_set_tss_esp0(VirtAddr stack_top) | Descriptor / 후속 switch IF=0 | 신규 L2 행위 API 후보(DescriptorResult); 검증된 다음 stack top, 실패 시 기존 ESP0 유지; Scheduler DD에서 실제 stack 소유 검증/호출 연결 |
| interrupts_init_early / init_devices / start | Interrupt / Boot | §4.3 전이; 성공 전 IF 비활성, start만 IF enable |
| interrupts_register_syscall(VirtAddr entry_address) | Interrupt / Boot IF=0 | L4 검증 entry 0x80에 DPL3 gate 한 번 등록, 일반 역호출 없음 |
| interrupt_dispatch(InterruptFrame *frame) | Interrupt / IRQ·exception | 유효 borrowed frame, IRQ/exception 분리, EOI/복귀 규약; 다른 코드에 frame 포인터 저장 금지 |
| timer_init / timer_irq / timer_get_ticks | Timer / Boot·IRQ0·허용 문맥 | §6.3, 단일 writer/값 snapshot, blocking 금지 |
| fault_dispatch(InterruptFrame *frame) | Fault / exception | CR2 즉시, 진단 복사, 분류 후 종료 또는 panic; frame 수명은 호출 한정 |
| fault_double_fault() | Fault / 전용 DF stack | _Noreturn, 일반 frame 없음 |
| log_emergency(const char *text, ByteCount length) | Log / IRQ·fault·panic | bounded 읽기 전용 kernel buffer, 포인터 보관 금지 |
| kernel_panic(const char *reason, const InterruptFrame *frame) | Log / fatal | _Noreturn, IF=0, frame=NULL 허용, no heap/lock/FS |

초기화 상태: RESET→DESCRIPTORS_READY→EARLY_READY→DEVICES_READY→STARTED. syscall readiness/DF directory binding은 별도 필수 flag(해당 기능 진입 전에 검사), STARTED와 Ring3 ready를 혼동 금지. Descriptor/IDT는 CPU 참조 수명 동안 정적; 표 변경은 초기화 전용(IF=0), 런타임 IRQ table immutable. FaultRecord/Timer 소유자 외부 필드 쓰기 금지. 코드/데이터 헤더 경계는 DD-C21/22, 레이아웃 DD-C23.

## 9. 구현 이행 및 공동 작업

기존 src/l2_core/interrupts.c(IRQ1 전용 IDT), interrupt_stub.asm, irq_dispatch.c는 기존 동작을 유지하며 새 공통 경로로 치환한다. src/l2_core/interrupt/{descriptors,interrupt_control,fault,timer}.skeleton.c 및 console/log skeleton을 실제 구현으로 교체 후 중복 삭제. 기존 keyboard.c queue/scan code, 구현된 L1 HAL 재사용(ATA skeleton은 후속 범위). 기존 init_interrupts()/interrupts_enable() 호출부(kernel.c)는 단계적 초기화로 이전; 임시 호환 wrapper가 필요한 경우 한 구현만 유지하고 삭제 조건 명시. 새 경로는 Host/링커/Makefile/API Index/Manifest/의존성 검사와 같은 단계로 연결한다. 미구현 skeleton은 baseline link 금지.

| TODO | 직접 구현 핵심(사용자) | 기반/통합(assistant) |
|---|---|---|
| 04-1a | descriptor bit packing | constants/layout/assert, GDT 적용 |
| 04-1b | normal/DF TSS 필드 설정 | linker 예약 확인, validation/DF entry 준비 |
| 04-2a | IDT Gate encode | early/device 단계와 gate map |
| 04-2b | NASM push/pop, vector/error 정규화 | stub macro/ABI 검사/빌드 |
| 04-3a | 범위/handler/accept/EOI/mask 분기 | 상태, depth/중첩 안전 window, Mock |
| 04-3b | tick low/high 갱신 및 읽기 | PIT 연동, scheduler readiness |
| 04-4a | CPL 및 PF error bit 해석 | record/분류 경계, test payload |
| 04-4b | DF TSS/entry 핵심 검토·설정 | 비상 stack/분리 테스트 |
| 04-4c | fail-stop 및 제한 출력 | panic guard, formatter/HAL 연동 |
| 04-5 | 공동 코드 리뷰 | 연동/중복 제거·TDD·CI, 문서 동기화 |

구현 순서는 의존성 우선(최소 emergency path는 descriptor/fault에 앞서 준비), 이후 하위 TODO 진행. 사용자 작성 전 TDD 명세/코드 준비. 코드 구현 및 commit은 별도 단계.

## 10. SRS/AD/DD 추적과 시험 계획

다음은 상세 명세 작성에 필요한 검증 목표이며 실행 결과가 아니다. 기존 TC 번호는 [Test Plan](TEST_PLAN_v0.4.md) 유지; 아래 IE-T는 신규 세부 시험 ID 초안이다.

| IE-T | 근거 | 입력/관찰 합격 조건 | 방식 |
|---|---|---|---|
| 01 | FR-07/08, DD-C23 | GDT 7개 encode byte 비교, GDTR limit 55, TSS104, TR busy/CS/DS 확인, invalid stack 실패 | Host+Ring0 |
| 02 | FR-07/08, AD §2/4 | IDT gate size8, IDTR limit2047, #DF selector, IRQ DPL0, 0x80 absent until registered then DPL3, invalid input unchanged | Host+Ring0 |
| 03 | FR-07, KD-03 | 실제 #UD/#GP, IRQ에서 vector/error 및 register canary, CPL0 frame tail 미접근, IRETD 복귀 가능 시험 handler로 확인 | Ring0; Ring3 후속 |
| 04 | FR-02, NFR-03, HAL-T | IRQ0/1 handler 정확히 1회; accept→handler→EOI, IRQ7/15 spurious EOI 규약, IRQ2 불변식 오류 | Host mock+Ring0 |
| 05 | FR-07/28, IE-04 | accepted IRQ3/15 미등록 시 mask→log→EOI, 재호출 차단 및 PIC 오류 panic | Host mock+QEMU |
| 06 | FR-14/15, NFR-03 | IRQ1 실행 중 IRQ0 강제 유도: depth=2, timer nesting 없음, EOI0→EOI1, depth0 전 switch 금지; IF 보존 | Host event trace+QEMU |
| 07 | FR-14, IE-06 | low wrap, high change 사이 reader retry, fallback IF 보존, 초기 tick0, 실제 IRQ0 N회 → tick N | Host+QEMU |
| 08 | FR-07/28, TC-09 | #PF CR2/error/EIP/CPL 기록, CPL0 tail 미읽기; PF log 후 halt, 다른 vector에 CR2 invalid | Host+QEMU (실제 PG 후속 연동) |
| 09 | FR-07, CV-05 | guard fault 전달 실패 → DF 전용 stack/CR3/marker, reboot 없이 halt; 일반 frame/lock 호출 없음 | QEMU, Paging 연동 필수 |
| 10 | FR-28, NFR-03/07 | VGA 경계·Serial timeout/양쪽 장애·재진입 → bounded 시도 후 halt | Host mock+QEMU |
| 11 | FR-02/03, NFR-05/10, TC-02/12/30 | 기존 Shell·keyboard 입력/queue, boot/QEMU smoke, HAL/Bootloader 회귀 및 API/Manifest/DAG 검사 | CI |
| 12 | FR-07/08/17, TC-10/15/20 | Ring3 fault만 terminate, 다음 task 실행, off-stack cleanup, syscall gate 및 stack tail 검증 | 후속 Ring3/Scheduler/Paging 통합 |
| 13 | FR-14/15, TC-18/19 | 200Hz tick, safe-point/lock-held/preempt_count 조건과 중첩 후 EOI 완료→실제 전환 | 후속 Scheduler 통합 |

TDD 목표: 각 세부 케이스는 정상/경계/실패 입력, expected enum/output/order와 Mock port trace, QEMU isolated image 성공/실패 marker 및 timeout을 정의한다. TODO-04 단계에서는 Host와 실제 Ring0 실행을 요구하고 이전 HAL 필수 게이트를 유지한다. 후속 의존 케이스는 DEFERRED로 구분하며 PASS로 오인하지 않는다. 실제 CI 수정/실행은 테스트 구현 때 수행.

## 11. UML 원본

[컴포넌트/계층](uml/v0.4/interrupt_components.puml) · [Frame/자료 소유권](uml/v0.4/interrupt_frame.puml) · [초기화 Activity](uml/v0.4/interrupt_init.puml) · [중첩 IRQ Sequence](uml/v0.4/interrupt_irq_sequence.puml) · [예외/DF Activity](uml/v0.4/interrupt_fault.puml).

PlantUML의 관계는 C 모듈/struct의 개념 모델이며 C++ 상속을 의미하지 않는다. 실제 ABI는 §5의 byte offset이 규범이다. GitHub에서 .puml은 원본으로 읽을 수 있다. §2/6 Mermaid는 GitHub에서 바로 표시되는 핵심 흐름이다.
