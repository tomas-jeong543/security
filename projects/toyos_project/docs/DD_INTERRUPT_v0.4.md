# ToyOS v0.4 — Interrupt / Exception 상세 설계서

| 문서 속성 | 내용 |
|---|---|
| 문서 식별자 | DD-INT-v0.4 |
| 작성 기준일 | 2026-12-31 |
| 대상 | L2 Core — Interrupt, Descriptor, Timer, Fault, Emergency Log |
| 설계 상태 | IE-01~08 승인 · 구현 및 검증 전 |
| 상위 문서 | [SRS](SRS_v0.4.md), [Architecture Design](AD_v0.4.md), [공통 DD](DD_v0.4.md) |
| 관련 문서 | [HAL DD](DD_HAL_v0.4.md), [API Index](INTERFACE_API_INDEX_v0.4.md), [설계 결정](DECISIONS_v0.4.md), [검증 항목](TEST_INTERRUPT_v0.4.md) |

## 1. 목적 및 적용 범위

본 문서는 CPU의 일반 명령 실행이 장치 요청 또는 CPU 예외로 중단될 때, 커널이 제어를 인수하고 원인을 처리한 후 실행을 재개하거나 안전하게 정지하기 위한 상세 설계를 정의한다.

| 기능 | 책임 및 결과 |
|---|---|
| 실행 환경 설정 | CPU가 커널/사용자 권한, 인터럽트 진입 주소 및 권한 변경 시 사용할 스택을 식별할 수 있도록 GDT/TSS/IDT를 제공한다. |
| 장치 요청 처리 | 기존 키보드 입력을 유지하고 타이머 요청을 수신한다. 실제 처리 완료를 PIC에 통보한 후 중단된 실행을 재개한다. |
| 시간 계수 | 타이머 요청 횟수를 일관된 64비트 값으로 제공하여 이후 스케줄러의 실행 시간 기준으로 사용한다. |
| 오류 대응 | 예외 원인과 실행 상태를 보존하고 복구 불가능한 오류 발생 시 커널을 정지한다. 일반 예외 진입이 실패하는 경우를 위한 비상 실행 환경을 제공한다. |

대상 환경은 x86 32비트 단일 CPU, BIOS/QEMU이다. 현재 적용 범위는 Ring0의 GDT/TSS, IDT, ISR, IRQ0/1, tick, 오류 기록 및 비상 출력이다. 사용자 프로세스 전환·회수, Paging 보호, Ring3 진입, syscall 서비스는 개별 DD와의 연동 범위이다. DF guard에 의한 비상 경로는 Paging 연동 이후 검증한다.

## 2. 컴포넌트 구조 및 공통 계약

### 2.1 책임과 경계

![컴포넌트 구조 및 의존성](uml/v0.4/interrupt_components.svg)

경로는 프로젝트 루트 기준이다. 모든 하드웨어 접근은 기존 L1 HAL을 사용한다. IRQ(장치 인터럽트 요청) 정책, 진입점 관리, 진단 정책은 L2가 소유한다.

| ID | 컴포넌트 / 설계 절 | 제공 책임 | 주요 호출 대상 | 소스 경계 |
|---|---|---|---|---|
| INT-DESC | Descriptor Manager (§3) | GDT 및 일반/비상 TSS 관리 | HAL CPU | `src/l2_core/interrupt/descriptors.{h,c}` |
| INT-CTRL | Interrupt Manager (§4) | IDT, 초기화 상태, IRQ 라우팅 및 EOI | Descriptor, HAL CPU/PIC, Timer, Keyboard, Fault, Log; Scheduler 연동 | `src/l2_core/interrupt/interrupt_control.{h,c}` |
| INT-ENTRY | Interrupt Entry (§5) | CPU 스택 정규화, C 호출, 레지스터 복원 | Interrupt Manager, DF 전용 Fault entry | `src/l2_core/interrupt_stub.asm`, 공유 frame 헤더 |
| INT-TIME | Timer (§6) | tick 계산 및 값 조회 | HAL PIT/CPU, Scheduler 연동 | `src/l2_core/interrupt/timer.{h,c}` |
| INT-FAULT | Fault (§7) | CPU 예외 분류 및 원인 기록, DF 대응 | HAL CPU, Emergency Log; Scheduler 연동 | `src/l2_core/interrupt/fault.{h,c}` |
| INT-LOG | Emergency Log / Panic (§8) | 제한된 진단 출력과 정지 | HAL VGA/UART/CPU | `src/l2_core/console/log.{h,c}` |

Keyboard는 IRQ1 handler 및 기존 단일 producer 입력 큐를 제공하는 외부 협력 컴포넌트이다. 기존 `interrupts.c` 및 `irq_dispatch.c`의 중복 경로는 INT-CTRL로 통합하며 CPU 진입/EOI의 소유자는 하나만 존재한다. Kernel Main(L3)은 공개 초기화 API로 조립하고, L4 syscall 주소를 전달할 뿐 L2가 L4 함수를 직접 의존하지 않는다. 화살표와 점선의 의미는 도식의 범례를 따른다.

### 2.2 승인된 설계 정책

| 결정 ID | 승인된 정책 |
|---|---|
| IE-01 | 공통 레지스터 저장 형식; 사용자 모드에서 들어온 경우에만 ESP/SS 두 필드 추가 |
| IE-02 | CPU 예외 gate를 우선 설치하며 장치 gate 구성 후 IRQ0/1만 활성화. syscall gate는 서비스 준비 후 설치 |
| IE-03 | 16개 함수 포인터 표로 IRQ 처리 함수 선택. 실행 중 변경하지 않는다. |
| IE-04 | handler 미등록 실제 IRQ는 차단·기록·EOI 후 복귀 |
| IE-05 | 키보드 IRQ 처리 구간에 한하여 타이머 IRQ의 중첩을 허용한다. |
| IE-06 | 64비트 tick을 32비트 두 값으로 나누어 읽기 전후 상위 값 비교를 통해 일관된 snapshot을 제공한다. |
| IE-07 | 가장 최근 일반 오류의 유효 레지스터 및 원인을 값으로 저장한다. |
| IE-08 | 일반 Console과 독립된 제한적 긴급 출력 경로를 제공한다. |

KD-03/04/10, SD-08/14/15/36, CV-05, DD-C01~24 및 HAL 정책을 준수한다. 후보 API와 구현 기본값은 승인된 정책과 구별한다.

### 2.3 실행 문맥·오류·수명 규약

- 초기화 API는 Kernel Main의 단일 부팅 문맥에서 IF=0을 전제로 하며 공개 상태는 성공 시에만 전이한다. IF는 CPU의 maskable interrupt 허용 플래그이며 PG는 Paging 활성화 비트이다.
- 일반 IRQ/예외 경로는 heap, 파일 시스템, blocking lock 및 일반 Console 대기를 허용하지 않는다. IRQ의 EOI는 INT-CTRL만 발행하고, CPU 예외에는 적용하지 않는다.
- 정적 관리 데이터의 소유자는 §3~8에 명시한 컴포넌트이다. Frame 및 입력 버퍼는 동기 호출 중에만 참조하며 보관하지 않는다. CPL은 현재 실행 권한(Ring0/Ring3)을 뜻한다.
- enum은 기존 헤더의 0=OK, 음수=실패 규약을 사용한다. INVALID_ARG는 유효 범위 위반, NOT_READY는 선행 상태 미충족, BAD_STATE는 중복·잘못된 상태이다(정의된 enum에 한함). 검증 실패 시 공개 상태/출력 불변. 하드웨어 적용 후 복구 불능 오류 및 void API의 내부 불변식 위반은 panic 후 정지한다. NOT_IMPLEMENTED(-127)는 skeleton용이며 완료 구현의 정상 반환값이 아니다.

## 3. Descriptor Manager (INT-DESC)

### 3.1 책임 및 공개 인터페이스

GDT(Global Descriptor Table)는 CPU가 코드·데이터 세그먼트와 권한, TSS 주소를 식별하는 표이다. Descriptor Manager는 부팅용 GDT를 커널 소유 표로 대체하고, 일반 TSS 및 Double Fault 전용 TSS의 유효성을 유지한다. CPU 적용은 HAL CPU가 수행한다.

| API (descriptors.h) | 호출자 / 입력 전제 | 성공 결과 | 실패 |
|---|---|---|---|
| `DescriptorResult descriptors_init(VirtAddr initial_stack, VirtAddr df_stack)` | Kernel Main, IF=0·PG=0, 최초 1회; §3.2 주소 조건 | GDT/segment/TR 적용, DESCRIPTORS_READY | INVALID_ARG: 주소 위반; BAD_STATE: 중복/부적합 상태 |
| `bool descriptors_is_ready(void)` | INT-CTRL, 부팅 중 | GDT/segment/TR 적용 완료 여부를 조회 | 실패 없음, 준비 전 false |
| `DescriptorResult descriptors_bind_df_directory(PhysAddr directory)` | 부팅 조립, IF=0·PG=0, DESCRIPTORS_READY, 검증된 4KiB 정렬 PD | DF TSS.cr3 기록, binding flag 설정 | NOT_READY/INVALID_ARG/BAD_STATE; 기존 CR3 유지 |
| `DescriptorResult descriptors_set_tss_esp0(VirtAddr stack_top)` (후속 후보) | Scheduler, IF=0, 유효한 다음 프로세스 kernel stack top | normal TSS.esp0 갱신 | 오류 시 이전 ESP0 유지; 실제 공개 계약은 Scheduler DD에서 확정 |

### 3.2 소유 데이터 및 레이아웃

GDT, GDTR, normal/DF TSS, 초기화 및 DF binding 상태는 Descriptor Manager가 정적으로 소유한다. CPU 사용 기간 동안 주소와 수명을 유지한다.

**GDT 레이아웃**

정적 GDT는 총 7개 entry이며 각 entry는 8바이트이다. selector는 index × 8에 요청 권한(RPL)을 더한 값이다.

| Index | Selector | 대상 | access | flag nibble |
|---:|---|---|---|---|
| 0 | 0x00 | Null | 0x00 | 0 |
| 1 | 0x08 | 커널 코드 | 0x9A | 0xC |
| 2 | 0x10 | 커널 데이터 | 0x92 | 0xC |
| 3 | 0x1B | 사용자 코드 | 0xFA | 0xC |
| 4 | 0x23 | 사용자 데이터 | 0xF2 | 0xC |
| 5 | 0x28 | normal TSS | 0x89 | 0 |
| 6 | 0x30 | DF TSS | 0x89 | 0 |

코드/데이터는 base=0, limit=0xFFFFF(4KiB 단위), 32비트 flat segment. TSS는 base=구조체의 선형 주소, limit=103(바이트 단위). index 0은 전체 0. 플래그 0xC는 4KiB 단위·32비트 세그먼트. 실제 메모리 보호는 이후 Paging과 결합한다.

내부 인코더 계약: `encode_descriptor(uint8_t out[8], uint32_t base, uint32_t limit, uint8_t access, uint8_t flags)`.

| out 바이트 | 기록할 값(하위 8비트) |
|---:|---|
| 0, 1 | limit, limit >> 8 |
| 2, 3, 4 | base, base >> 8, base >> 16 |
| 5 | access |
| 6 | ((limit >> 16) & 0x0F) OR (flags << 4) |
| 7 | base >> 24 |

예: kernel code → `FF FF 00 00 00 9A CF 00`. TSS base=0x12345678 → `67 00 78 56 34 89 00 12`. bitfield 대신 shift/mask 사용. 입력 limit은 20비트, flags는 4비트. 내부 호출은 미리 검증한 상수/주소만 전달한다.

**TSS 레이아웃 및 주소 조건**

TSS는 CPU가 스택이나 실행 환경을 선택할 때 읽는 메모리 구조체다. 여기서는 두 용도가 다르다.

- **일반 TSS:** 사용자 프로그램에서 커널로 들어올 때 커널 스택 top을 제공. 일반 스케줄링은 TSS 하드웨어 전환을 사용하지 않는다.
- **DF TSS:** 정상 스택에 예외 정보를 저장하지 못할 때 CPU가 별도 스택과 실행 주소로 전환하도록 준비.

둘 모두 정적 104바이트 packed 구조체를 0으로 초기화하고 아래 필드만 설정한다. 모든 필드와 reserved 영역을 합쳐 104바이트가 되도록 assert한다.

| Offset | 크기 | 필드 | 일반 TSS | DF TSS |
|---:|---:|---|---|---|
| 0 | 4 | backlink + reserved | 0 | CPU가 설정 |
| 4 | 4 | esp0 | initial_stack.value | 0 |
| 8 | 2 | ss0 | 0x10 | 0 |
| 10 | 2 | reserved | 0 | 0 |
| 12~27 | 16 | esp1/ss1/esp2/ss2(예약 포함) | 0 | 0 |
| 28 | 4 | cr3 | 0 | PG=0 초기에는 현재 CR3; Paging 전 검증된 kernel PD |
| 32 | 4 | eip | 0 | DF ASM entry 주소 |
| 36 | 4 | eflags | 0 | 0x2 |
| 40~68 | 32 | eax/ecx/edx/ebx/esp/ebp/esi/edi | 0 | esp(56)만 df_stack.value |
| 72~92 | 6×4 | es/cs/ss/ds/fs/gs(각 16비트 + reserved) | 0 | cs=0x08, 나머지 0x10 |
| 96 | 4 | ldt + reserved | 0 | 0 |
| 100 | 2 | trap | 0 | 0 |
| 102 | 2 | iomap_base | 104 | 104 |

I/O map offset 104는 TSS의 limit 밖이므로 IOPL=0 사용자 프로그램의 직접 I/O를 허용하지 않는다. ESP0은 스택의 끝 주소(첫 push는 top-4), 바닥 주소가 아니다.

**주소 검증 조건:** 초기 스택은 AD의 0x8C000~0x90000. DF는 0x300000~0x400000 예약 구간에서 별도 16KiB 스택과 4KiB guard를 할당한다. 구체 주소는 linker 및 메모리 DD 예약표가 확정한 값을 사용한다(연동 미결 사항). 두 스택 top은 4KiB 정렬, 16KiB 감산 시 underflow 없음, 예약 영역 내부, guard 포함 비중첩이어야 한다. 주소 인자가 잘못되면 DESCRIPTOR_INVALID_ARG. 실제 DF 주소 배치 확정 전 임의 주소를 사용하지 않는다.

### 3.3 처리 알고리즘

`descriptors_init`: 부팅 상태 및 주소 검증 → 두 TSS 초기화 → GDT entry 인코딩 → GDTR 형성 → CPU 적용 → ready 상태 공개.

GDTR은 packed `{uint16_t limit; uint32_t base;}`로 정의하며 크기 6바이트, GDT limit=55를 정적 검증한다. TSS와 GDT의 모든 필드가 유효한 상태에서 다음 순서로 CPU에 적용한다.

```c
cpu_load_gdt(&gdtr);
cpu_load_segments(0x08, 0x10);
cpu_load_tr(0x28);
```

CS/DS/ES/FS/GS/SS가 새 GDT 값을 사용하도록 해야 기존 Bootloader GDT 의존이 끝난다. LTR은 일반 TSS entry의 access를 busy(0x8B)로 바꾸므로 GDT를 read-only로 매핑하지 않는다.

`descriptors_bind_df_directory`: 준비 상태와 PD 주소/정렬 검증 후 DF TSS의 CR3와 binding flag를 갱신한다. 실제 페이지 매핑/소유권 검증 책임은 Paging에 있다. §3.1의 후속 ESP0 갱신은 검증 후 해당 필드만 수정한다.

### 3.4 불변조건 및 오류 처리

Paging 이후 GDT/TSS/IDT/DF 코드/비상 stack 및 진단 VGA는 공통 kernel mapping에 존재해야 하며 GDT/TSS는 RW, guard는 미매핑이다. DF는 일반 복귀를 하지 않는다.

DF stack과 일반 stack은 guard 포함 비중첩이어야 한다. 검증이 끝나기 전에 descriptor table을 CPU에 공개하지 않는다. 적용 이후 복구 불능 오류는 §8의 fail-stop 정책을 따른다.

## 4. Interrupt Manager (INT-CTRL)

### 4.1 책임 및 공개 인터페이스

IDT(Interrupt Descriptor Table)는 CPU가 받은 vector 번호에 대응하는 진입 주소를 제공한다. Interrupt Manager는 해당 표와 IRQ handler 표를 관리하고, CPU 예외와 장치 요청을 구분하여 적절한 처리 함수에 전달한다.

| API (interrupt_control.h) | 호출자 / 입력 전제 | 성공 또는 처리 결과 | 실패 |
|---|---|---|---|
| `InterruptResult interrupts_init_early(void)` | Kernel Main, DESCRIPTORS_READY | 예외 IDT 로드, EARLY_READY | NOT_READY/BAD_STATE |
| `InterruptResult interrupts_init_devices(void)` | Kernel Main, EARLY_READY | PIC 전체 차단, IRQ gate 구성 및 타이머/큐 준비, DEVICES_READY | NOT_READY/BAD_STATE; 장치 마스크 유지, 부팅 실패 진단 |
| `InterruptResult interrupts_start(void)` | Kernel Main, DEVICES_READY, 필수 자원 준비 | IRQ0/1 허용, STARTED 및 IF=1 | NOT_READY/BAD_STATE; IF=0, PIC 전체 차단 |
| `InterruptResult interrupts_register_syscall(VirtAddr entry_address)` | 부팅 조립, EARLY_READY 이상, IF=0, 검증된 L4 진입 주소; 1회 | IDT[0x80] 공개 | INVALID_ARG/NOT_READY/BAD_STATE, 기존 gate 유지 |
| `void interrupt_dispatch(InterruptFrame *frame)` | INT-ENTRY, IF=0, 유효한 공통 frame | §4.4 처리, 정상 IRQ의 경우 동일 frame 복귀 | 내부 계약 위반은 panic |

초기화 API 공통 문맥과 실패 규칙은 §2.3을 따른다. 장치 설정 실패는 현재 enum에 I/O 전용 코드가 없으므로 NOT_READY로 전달하고 원인 진단을 별도로 남기는 구현 기본값을 적용한다.

### 4.2 소유 데이터 및 레이아웃

정적 IDT[256], IDTR, 초기화 상태, syscall 준비 flag, IRQ 처리 깊이(irq_depth)는 INT-CTRL이 소유한다. 고정 handler 표는 초기 구성 이후 변경하지 않는다.

```c
typedef struct __attribute__((packed)) {
    uint16_t offset_low, selector;
    uint8_t zero, attr;
    uint16_t offset_high;
} IdtGate;
```

IDT entry 크기는 8바이트, IDTR 크기는 6바이트이며 IDTR.limit=2047이다. 내부 `set_gate(vector, address, selector, attr)`는 vector<256, 유효한 진입점, 정해진 selector/attr 조합을 검증하고 address 하위/상위 16비트를 나누어 채운다. 예: address=0x12345678, kernel gate → `78 56 08 00 00 8E 34 12`.

| 벡터 | Entry 값 | 설치 시점 |
|---|---|---|
| 0~31 (8 제외) | ASM stub 주소, selector 0x08, attr 0x8E | early |
| 8 (#DF) | offset 0, selector 0x30, attr 0x85 (task gate) | early |
| 0x20~0x2F | IRQ별 stub 주소, 0x08, 0x8E | devices |
| 0x80 | 검증된 L4 진입 주소, 0x08, 0xEE | 실제 syscall 준비 후 |
| 나머지 | 8바이트 전부 0 (non-present) | 항상 |

0x8E는 커널만 소프트웨어 INT로 호출 가능한 32비트 interrupt gate(진입 시 IF=0), 0xEE는 사용자도 호출 가능. 하드웨어가 자연 발생시키는 예외는 DPL0이라도 들어온다. 예약 CPU 예외도 안전 정지용 stub을 둔다. IRQ 16개 gate를 모두 두는 이유는 미등록 IRQ도 dispatcher에서 차단하기 위해서다.

IRQ 매핑은 다음과 같다.

```c
static void (*const handlers[16])(void) = {
    [0] = timer_irq,
    [1] = keyboard_handler
};
static unsigned irq_depth; // 초기 0
```

IRQ2는 PIC cascade 전용이며 직접 처리 대상으로 등록하지 않는다. 다른 미등록 IRQ는 NULL handler이다.

### 4.3 초기화 및 gate 설정

gate 주소를 인코딩할 때 해당 벡터와 selector/attr 조합을 검증한다. Task gate의 offset는 0이다.

- `interrupts_init_early`: descriptor 준비 확인 → IDT 전체 0 → 예외 gate 구성 → `cpu_load_idt` → EARLY_READY.
- `interrupts_init_devices`: EARLY_READY 확인 → `pic_init_masked` → IRQ gate 등록 → `timer_init` → 기존 키보드 큐 준비 확인 → DEVICES_READY. IF=0 유지.
- `interrupts_start`: DEVICES_READY 확인 → IRQ0/1 unmask → STARTED 공개 → `cpu_irq_enable`. 실패 시 전체 차단 및 IF=0 유지.
- `interrupts_register_syscall`: 실제 L4 진입점 검증 및 gate 1회 등록. 현재 적용 범위에서는 미호출이며 gate는 non-present.

### 4.4 IRQ 처리 알고리즘 및 동시성

장치 요청의 IRQ 번호(0~15)와 CPU vector(0x20~0x2F)를 구별한다. 처리 절차는 다음 의사코드와 같다.

```text
frame 유효 확인
vector 0..31 → fault_dispatch(frame); IRQ 처리 경로 종료
vector 0x20..0x2F가 아니면 panic
irq = vector - 0x20
irq == 2이면 panic (cascade 전용)
irq_depth++
pic_accept_irq(irq, &accepted)가 PIC_OK가 아니면 panic
if accepted:
    if handlers[irq] == NULL:
        pic_mask_irq(irq); 실패하면 panic
        제한된 긴급 로그 출력 (IRQ 번호)
    else:
        irq == 1이고 중첩 전제가 맞으면 STI
        handlers[irq]()
        CLI
    pic_eoi(irq); 실패하면 panic
else:
    추가 EOI 없음
irq_depth--
IF=0 확인
irq_depth == 0이고 scheduler ready이면 scheduler_irq_return(frame)
현재 frame으로 복귀 (실제 전환은 Scheduler 연동 범위)
```

실제 IRQ는 PIC의 처리 중 상태를 해제하기 위해 EOI(처리 완료 통지)를 한 번 발행한다. HAL `pic_accept_irq`가 false를 반환한 허위(spurious) IRQ는 이미 필요한 대응을 했으므로 dispatcher가 EOI를 중복 전송하면 안 된다. Spurious IRQ7은 EOI 없음, IRQ15는 master-only EOI이다. IRQ2는 일반 API가 처리하지 않는다. Slave EOI 순서는 HAL 소유. 미등록 실제 IRQ는 차단 → 기록 → EOI, 로그 실패에도 EOI.

**제한적 중첩 정책**

PIC의 고정 우선순위에서 IRQ0이 IRQ1보다 높다. IRQ1을 처리 중이라는 표시(in-service)를 EOI 전까지 유지한 채 잠시 IF를 켜면 IRQ0만 들어올 수 있다. 키보드 처리 시작 전에 STI를, 종료 후 CLI를 실행한다. IRQ0 자체와 다른 IRQ에서는 STI하지 않는다. PIC mode/마스크 전제가 깨진 경우 STI하지 않고 진단한다.

![IRQ1 도중 IRQ0 실행 순서](uml/v0.4/interrupt_irq_sequence.svg)

IRQ0이 중첩된 경우 depth=1→2→1→0이고 EOI(0)가 EOI(1)보다 먼저이다. 중첩 최대 2(maskable IRQ 기준); exception/NMI는 별도. IRQ1 처리 중에는 block/lock/일반 console/스케줄 금지. 기존 큐에는 키보드만 쓰고 타이머는 접근하지 않는다. IRQ0에서는 실행 시간 계산과 재스케줄 요청만 하며 실제 전환은 가장 바깥 EOI 뒤, Scheduler가 safe-point/preempt_count/lock-held를 확인한 경우뿐이다.

### 4.5 불변조건 및 오류 처리

정상 IRQ는 EOI 정확히 1회, spurious IRQ는 추가 EOI 0회, 예외는 PIC 호출 0회이다. IRQ depth는 IRQ 경로에서만 균형 있게 증가·감소한다. 최외곽 return 전 IF=0과 EOI 완료를 보장한다. PIC 오류, IRQ2 수신, 미지원 vector는 panic으로 처리한다. syscall은 준비된 L4 진입점으로 별도 전달되며 공통 dispatcher의 미지원 vector 처리에 포함하지 않는다.

## 5. Interrupt Entry (INT-ENTRY)

### 5.1 책임 및 인터페이스

CPU가 자동 저장하는 복귀 정보와 ASM의 레지스터 보존 정보를 하나의 C/NASM ABI로 정규화한다. vector별 ASM entry는 CPU/IDT 전용이며, 일반 공통 entry는 `interrupt_dispatch(InterruptFrame *)`만 호출한다. DF 전용 task entry는 일반 frame ABI를 사용하지 않고 §7의 `fault_double_fault`를 호출한다.

### 5.2 공유 데이터 및 ABI

Frame은 중단된 실행의 커널 스택에 위치하며 INT-ENTRY가 저장·복원한다. INT-CTRL 및 Fault는 호출 중에만 참조할 수 있다.

![Frame 및 자료 소유권](uml/v0.4/interrupt_frame.svg)

```c
// core_types.h의 전방 선언과 일치하는 공용 ABI
struct InterruptFrame {
    uint32_t gs, fs, es, ds;
    uint32_t edi, esi, ebp, esp_saved, ebx, edx, ecx, eax;
    uint32_t vector, error_code;
    uint32_t eip, cs, eflags;
};
```

| Offset (바이트) | 값 | 저장 주체 |
|---|---|---|
| 0,4,8,12 | gs, fs, es, ds | ASM (16비트 selector를 32비트로 확장) |
| 16,20,24,28,32,36,40,44 | edi, esi, ebp, esp_saved, ebx, edx, ecx, eax | PUSHAD |
| 48,52 | vector, error_code | ASM / CPU |
| 56,60,64 | eip, cs, eflags | CPU |
| 68,72 | user_esp, user_ss | CPU (Ring3→0에만 존재) |

공통 구조체는 68B이며 사용자 모드에서 진입한 경우 76B이다. `esp_saved`는 PUSHAD 직전 ESP이며 사용자 ESP가 아니다. `(frame->cs & 3) == 3`일 때만 +68/+72 접근. offsetof/sizeof와 NASM 상수의 일치 검증.

### 5.3 진입 및 복귀 알고리즘

1. vector별 stub: CPU가 error code를 넣지 않았다면 push dword 0, 그 뒤 push dword vector; 공통 entry로 JMP.
2. 공통 entry: PUSHAD → DS, ES, FS, GS 각각 zero-extended dword로 push (이 순서여야 frame 시작이 GS). 커널 데이터 selector(0x10)를 네 segment register에 설정하고 CLD.
3. 이때 ESP가 frame 시작 주소다. 저장된 일반 레지스터를 사용해 frame 주소를 보존하고 C ABI에 맞춰 호출용 스택 정렬. cdecl 인자 1개로 frame 주소를 push해 `interrupt_dispatch(frame)` 호출. 예: GPR 저장 뒤 EBX에 frame ESP를 보존 → AND ESP, -16 → SUB ESP, 12 → PUSH EBX → CALL interrupt_dispatch → MOV ESP, EBX. cdecl에서 EBX는 callee-saved이며 호출 직전 ESP는 16바이트 정렬이다.
4. 복귀: IF=0 상태에서 GS, FS, ES, DS를 역순으로 pop/복원 → POPAD → add esp, 8 (vector/error 제거) → IRETD. CPL 변경에 따른 추가 SS/ESP는 CPU가 복원한다.

CPU error code가 있는 기본 예외: 8,10,11,12,13,14,17(8은 일반 stub을 사용하지 않음). 나머지 및 IRQ/syscall에는 synthetic zero. 선택 CPU 기능(#CP 21, #VC 29, #SX 30)은 현재 baseline 미사용; 기능 활성화 시 stub 분류를 먼저 수정한다. 실제 error code가 생기는 #GP 같은 테스트는 INT 명령으로 흉내 내지 않는다. C/NASM 연결 계약은 `entry.h`의 `interrupt_entry_table[48]`(vector 0~47, #DF 미사용)과 `interrupt_double_fault_entry`(DF TSS EIP)를 사용한다. C 호출 중 frame 포인터는 빌린 값이며 반환 후 저장 금지. FPU/SIMD는 현재 제외, 커널 빌드에서도 사용 금지.

동작 예시: IRQ1 → CPU EFLAGS/CS/EIP 저장 → stub이 0,0x21 저장 → GPR/segment 저장 → C에서 vector=0x21 확인 → EOI 후 IRETD. 현재 적용 범위에서는 동일 frame으로만 돌아간다. 후속 전환 ABI는 Scheduler DD에서 확정한다.

### 5.4 불변조건 및 오류 처리

C/NASM offset와 크기는 정적 검증을 실시한다. 복귀 시 원래 GPR, segment 및 CPU 복귀 상태를 보존하며 IF=0에서 IRETD한다. 사용자 tail 부재 시 읽기 금지, frame 포인터 장기 보관 금지, 인터럽트 경로 FPU/SIMD 사용 금지. 비복귀 오류 처리 또는 후속 context switch를 제외하고 원래 frame을 복원한다.

## 6. Timer (INT-TIME)

### 6.1 책임 및 공개 인터페이스

타이머는 명목상 5ms마다 수신한 IRQ0 횟수를 누적한다. 이를 통해 스케줄러는 실행 시간과 대기 시간을 측정할 수 있다. tick은 실제 시각이나 정확한 경과시간을 보장하지 않는다.

| API (timer.h) | 호출자 / 문맥·입력 | 결과 / 상태 변경 | 실패 |
|---|---|---|---|
| `TimerResult timer_init(void)` | INT-CTRL, IF=0, IRQ0 masked, 최초 호출 | HAL PIT 설정 성공 시 tick=0, ready | TIMER_IO_ERROR(설정 실패), TIMER_INVALID_ARG(설정값 오류), TIMER_NOT_READY(중복/상태 위반; 기존 enum의 적용 기본값) |
| `void timer_irq(void)` | INT-CTRL의 IRQ0 경로, IF=0, ready | tick+1, Scheduler 준비 시 scheduler_tick 통지 | 내부 상태 위반은 panic |
| `TickCount timer_get_ticks(void)` | 일반 문맥, IRQ1 및 IRQ0 갱신 완료 후; bounded | 일관된 64비트 값 반환, IF 보존 | 초기화 전 0; NMI/동기 예외/Panic 호출 금지 |

### 6.2 소유 데이터

Timer가 정적 카운터 및 ready flag를 소유한다. IRQ0만 카운터를 갱신한다. x86 32비트 CPU에서 64비트 읽기는 단일 원자 접근을 보장하지 않으므로 상·하위 32비트로 분리한다.

```c
static uint32_t tick_low, tick_high; // 각각 자연 정렬
```

### 6.3 처리 알고리즘

`timer_init`은 `pit_configure((FrequencyHz){200})`을 호출한 후 성공 시 두 값을 0으로 초기화하고 ready를 설정한다. 설정 실패 시 ready는 false로 유지한다. 타이머 레지스터 및 divisor는 HAL이 관리한다. `timer_irq`는 아래 writer 동작 이후 Scheduler 준비 여부에 따라 tick을 통지한다. EOI는 INT-CTRL이 담당한다.

```text
writer: low = low + 1 (u32 wrap)
        if low == 0: high = high + 1
reader: 최대 2회
          hi1 = high; lo = low; hi2 = high
          hi1 == hi2이면 TickCount{(u64(hi2) << 32) | lo} 반환
        불일치 2회면 cpu_irq_save_disable()
        high/low snapshot → cpu_irq_restore(saved) → 반환
```

개별 읽기/쓰기는 정렬된 32-bit relaxed atomic accessor(예: GCC __atomic_load_n/store_n, __ATOMIC_RELAXED)를 사용하고 각 접근 사이에 compiler memory barrier(asm volatile("" ::: "memory"))를 둬 순서를 고정한다. 64-bit atomic이나 라이브러리 lock에 의존하지 않는다. 단일 CPU에서 IRQ writer는 중단된 reader가 재개되기 전에 완료되므로 rollover 여부를 high 비교로 판별할 수 있다.

예: high=3, low=0xFFFFFFFF에서 IRQ0 → high=4, low=0. 읽기 전 high=3, 읽기 후 high=4이면 다시 읽는다. 감소하거나 잘못된 64비트 값이 반환되면 실패. fallback 후 IF는 호출 이전과 동일해야 한다.

### 6.4 불변조건 및 오류 처리

IRQ0 단일 writer, IF=0 갱신, 정렬된 32비트 접근, bounded reader, 외부 모듈의 counter 직접 수정 금지. 64비트 wrap은 unsigned 계수의 정의된 범위이며 시간 간격 계산은 이를 고려한다. Scheduler 통지는 계수 및 재스케줄 요청으로 제한되며 직접 전환하거나 대기하지 않는다.

## 7. Fault (INT-FAULT)

### 7.1 책임 및 공개 인터페이스

CPU 예외의 종류와 오류 발생 당시 실행 상태를 보존하고, 현재 커널이 계속 실행 가능한지 판단한다. 복구가 보장되지 않는 경우에는 오류를 기록한 후 정지한다.

| API (fault.h) | 호출자 / 전제 | 결과 | 실패 / 제한 |
|---|---|---|---|
| `void fault_dispatch(InterruptFrame *frame)` | INT-CTRL의 예외 경로, 유효 frame, IF=0 | 최근 오류 record 저장; 현재 범위에서는 panic, 후속 사용자 오류는 해당 프로세스 종료 | 재진입/불변식 오류는 fail-stop |
| `_Noreturn void fault_double_fault(void)` | DF 전용 ASM entry, 전용 TSS/stack | 최소 독립 진단 후 영구 정지 | 일반 frame, 복귀, lock/heap 금지 |

### 7.2 소유 데이터

FaultRecord는 정적 1개(소유자 fault.c). 구현 기본 형태: 공통 InterruptFrame의 값 복사, cpl(u8), has_user_tail(bool), user_esp/user_ss(u32), has_cr2(bool), cr2(u32), valid flag. 외부 frame 포인터를 보관하지 않는다. DF는 별도 marker, 이 구조체로 표현하지 않는다.

기록은 정적 저장소로 값 복사하며 valid가 완료 여부를 나타낸다. 기록 중 재진입 방지 상태와 panic 중 진입 상태는 외부 writable 데이터로 공개하지 않는다.

### 7.3 예외 분류 및 처리 알고리즘

![일반 예외와 비상 처리](uml/v0.4/interrupt_fault.svg)

`fault_dispatch(frame)`:

1. vector=14이면 `cpu_read_cr2()`로 오류 주소를 다른 처리보다 먼저 읽는다. 그 외에는 has_cr2=false/cr2=0.
2. `cpl = frame->cs & 3`; frame을 값 복사하고 CPL3일 때만 사용자 stack tail을 읽는다. error code는 hardware error 있는 vector만 의미가 있다.
3. 정적 record에 기록을 완성한 후 valid=true. 단일 CPU IF=0, 재진입 guard로 불완전·중첩 기록 방지. panic 중 추가 fault이면 이전 record 보존 후 최소 marker 및 halt.
4. 현재 적용 범위에서는 kernel_panic(reason, frame). Scheduler 연동 시 사용자 발생 예외(예: #UD/#GP/#PF) + CPL3 + 종료 경로 준비일 때만 해당 프로세스를 TERMINATED로 표시하고 다른 스택으로 전환. 자원 해제는 L3 Reaper가 정상 문맥에서 수행한다. NMI, Machine Check, 예약 벡터, 커널 불변식 파괴는 CPL3에서 발생했어도 시스템 오류로 정지한다. #BP/#DB 복구는 제외.

Page Fault(#PF)의 error_code 의미(비트가 1일 때): bit0 보호 위반(0이면 페이지 없음), bit1 쓰기, bit2 사용자 권한 접근, bit3 예약 비트 위반, bit4 명령어 fetch(지원 시). `(error_code >> n) & 1`로 각각 검사. raw 값은 보존. 예: CR2=0xDEAD0000, error=0x2 → 없는 페이지에 supervisor write 시도. fault가 발생한 코드의 권한은 CS에서 판단하며 오류 비트 U/S와 혼동하지 않는다. Demand paging/커널 fault 복구는 적용 범위에서 제외한다.

### 7.4 Double Fault 비상 경로

정상 예외를 전달하는 도중 연쇄 오류가 발생하여 일반 ISR 진입에 실패하는 상황에 대비한다. 단순히 예외 핸들러 안에서 다른 예외가 발생한다고 항상 #DF인 것은 아니다.

IDT[8]은 §3.2의 DF TSS를 선택한다. CPU가 별도 TSS를 활성화하면 비상 ESP/EIP/CR3로 실행이 전환된다. 별도 ASM entry에서 IF=0 유지, CLD, CPU가 제공하는 0 error code를 고려해 호출 스택 정렬 후 `fault_double_fault()` 호출. 일반 InterruptFrame을 가정하지 않는다. 이 함수는 비상 marker를 출력하고 cpu_halt_forever() 호출. IRETD/task return 없음. normal TSS에 저장된 이전 상태는 유효성 검증된 값만 선택적으로 읽고 임의 포인터를 따라가지 않는다.

Guard 기반 #DF는 Paging 연동이 전제된다. DF 전달마저 실패하면 triple fault로 이어질 수 있어 소프트웨어 복구를 보장하지 않는다.

### 7.5 불변조건 및 오류 처리

CR2는 #PF에서 다른 진단보다 먼저 보존한다. 예외는 EOI를 발생시키지 않는다. CPL3라는 이유만으로 모든 예외를 사용자 오류로 분류하지 않는다. DF는 일반 stack 및 frame을 사용하지 않는다. 복구 불가능한 예외는 §8에 따라 정지한다.

## 8. Emergency Log / Panic (INT-LOG)

### 8.1 책임 및 공개 인터페이스

일반 Console이 사용 중이거나 오류 상태인 경우에도 최소한의 진단을 제공한다. 일반 로그의 정책과 출력 장치의 물리 제어는 각각 기존 Console 및 HAL에 속하며 본 컴포넌트는 긴급 경로를 소유한다.

| API (log.h) | 호출자 / 입력 전제 | 결과 / 실패 |
|---|---|---|
| `LogResult log_init(void)` | Kernel Main, 부팅 초기 IF=0 | 최소 VGA 진단 준비, UART 실패 시 VGA로 계속 운영 |
| `LogResult log_write(LogLevel level, const char *module, const char *text, ByteCount length)` | 일반 문맥, 유효 kernel buffer | 기존 일반 로그 계약; 긴급 경로에서 호출하지 않음 |
| `void log_emergency(const char *text, ByteCount length)` | IRQ/예외/부팅, 읽기 가능한 kernel buffer | 제한된 범위의 best-effort 출력, IF 보존; NULL/출력 실패는 아래 정책 적용 |
| `_Noreturn void kernel_panic(const char *reason, const InterruptFrame *frame)` | 치명 오류, 정적 reason 또는 유효 frame(선택) | 제한된 진단 시도 후 정지; 반환 없음 |

### 8.2 소유 데이터 및 제한

정적 emergency cursor, panic guard와 제한된 출력 budget을 소유한다. 일반 Console의 cursor/lock과 분리한다. 구현 기본값은 160B/호출, 512B/panic, VGA 마지막 두 행(1840~1999), 속성 0x4F(흰 글자/빨간 배경)이다. 외부 입력은 동기 호출 동안 읽기 전용으로 참조한다.

### 8.3 처리 알고리즘

`log_emergency(const char *text, ByteCount length)`:
- 유효한 kernel buffer만 전달받는다. NULL이면 출력하지 않는다. 입력은 §8.2의 상한을 적용하며 호출 중 직접 읽고 포인터를 보관하지 않는다.
- 독립 VGA cursor와 지정한 화면 영역에서만 쓴다. §8.2의 예약 영역에서 cursor 초기값은 1840이다. ASCII 일반 문자는 한 칸 전진하고 줄바꿈은 다음 행 처음으로 이동하며, 2000 이상이면 1840으로 순환한다. 정상 Console의 cursor는 변경하지 않는다. 정상 출력이 나중에 덮어쓸 수 있으며 긴급 진단의 물리 출력 보호는 적용 범위에서 제외한다.
- 각 문자에 `vga_hw_write(index, (attr << 8) | byte)`, `serial_try_write(byte)` 호출. UART 실패 시 해당 문자 포기, 재시도 루프 없음. 양쪽이 실패해도 계속 정지 경로로 진행.
- IRQ-save/restore로 호출자의 IF 상태를 유지한다. heap/FS/lock/일반 console 금지.

`kernel_panic(const char *reason, const InterruptFrame *frame)`:
1. cpu_irq_disable(); static panic guard 확인. 이미 panic 중이면 최소 고정 marker만 시도하고 바로 halt.
2. 원인, vector/error/EIP/CPL, 유효한 GPR/segment/복귀 정보, PF 주소, 사용자 tail(유효할 때만)을 정적 buffer 또는 문자 단위 16진수 formatter로 출력. frame=NULL이면 원인만. PF 주소는 fault_dispatch에서 보존한 값 이용.
3. §8.2의 상한에 따라 각 출력마다 남은 budget을 줄인다. reason은 정적 kernel 문자열이며 입력 상한까지만 검사한다. printf/heap/일반 log 금지.
4. cpu_halt_forever(). 반환하지 않는다.

정상 일반 로그 DEBUG/INFO/WARN/ERROR 계약은 그대로 두고 긴급 경로와 분리한다. UART 초기화 실패 시 VGA 우선; UART는 100000 polling 상한의 HAL 구현을 재사용한다.

### 8.4 불변조건 및 오류 처리

VGA/Serial 출력은 별도 제한을 가지며 실패 시 재시도 무한 루프를 수행하지 않는다. IF 보존은 log_emergency에 적용되며 kernel_panic은 IF=0으로 정지한다. 재진입 시 기존 fault record를 보존하고 기록을 반복하지 않는다. 두 출력 장치의 실패 여부와 무관하게 영구 정지한다.

## 9. 시스템 연동 및 실행 상태

초기화는 준비되지 않은 진입점 또는 스택으로 CPU가 제어를 넘기지 않도록 단계별 호출 전제와 상태 전이를 보장한다.

![시스템 초기화 상태 및 실패 경로](uml/v0.4/interrupt_init.svg)

| 순서 | 호출 및 작업 | 성공 후 보장 |
|---:|---|---|
| 0 | Kernel Entry: IF=0, PG=0. 최소 VGA 진단 준비; UART 초기화는 실패 허용 | 현재 부팅 스택 사용 가능 |
| 1 | `descriptors_init(initial_stack, df_stack)` | 런타임 GDT와 두 TSS 적용 |
| 2 | `interrupts_init_early()` | CPU 예외 0~31 수신 가능 |
| 3 | 후속 Paging: `descriptors_bind_df_directory(pd)` 후 공통 매핑 확인 및 PG/WP 활성화 | 현 범위에서는 PG=0 유지 |
| 4 | `interrupts_init_devices()` | PIC 모두 마스크, IRQ 진입점 설치, timer 초기화, 기존 키보드 큐 준비 |
| 5 | `interrupts_start()` | IRQ0/1만 허용하고 마지막에 STI; 기존 Shell 실행 |
| 6 | 확장 연동: `interrupts_register_syscall(entry)`, 검증한 ESP0 및 사용자 frame 준비 | Ring3 진입 가능 |

상태 전이: RESET → DESCRIPTORS_READY → EARLY_READY → DEVICES_READY → STARTED.

초기화 상태와 오류 처리 규약은 §2.3과 각 API 계약을 따른다. syscall/DF PD binding flag는 별도 관리한다. NMI와 동기 예외는 IF로 차단되지 않으므로 초기 진단 경로를 먼저 확보한다. DF stack의 구체 물리 배치는 linker 및 메모리 DD 확정 사항이며 본 문서는 해당 예약 범위와 검증 조건만 정의한다.

## 10. 요구사항 추적 및 검증 기준

| 상위 요구사항 / 정책 | 상세 설계 | 검증 식별자 |
|---|---|---|
| FR-07/08, CV-05, DD-C23 | §3 GDT/TSS, §4 IDT, §5 ABI, §7 예외/DF | IE-T01~03, 08~09, 12 |
| FR-02/03 | §4 IRQ 라우팅·EOI, §9 통합 | IE-T04~05, 11 |
| FR-14/15, NFR-03, KD-03/04 | §4 중첩·복귀, §6 tick·Scheduler 연동 | IE-T06~07, 13 |
| FR-17, FR-08 | §3 ESP0, §4 syscall gate, §5 사용자 frame | IE-T02, 12 |
| FR-28, NFR-03/07 | §7 Fault, §8 Log/Panic | IE-T05, 08~10 |
| NFR-05/10 | §2 계층·공통 계약, §9 시스템 연동 | IE-T11 |

세부 검증 입력 및 합격 조건은 [Interrupt / Exception 검증 항목](TEST_INTERRUPT_v0.4.md) 및 [상위 Test Plan](TEST_PLAN_v0.4.md)을 참조한다. 설계 승인은 구현 또는 시험 성공을 의미하지 않는다.

## 11. 설계 도식

| 도식 | SVG | PUML 원본 |
|---|---|---|
| 모듈과 역할 | [SVG](uml/v0.4/interrupt_components.svg) | [PUML](uml/v0.4/interrupt_components.puml) |
| 레지스터 저장 구조 | [SVG](uml/v0.4/interrupt_frame.svg) | [PUML](uml/v0.4/interrupt_frame.puml) |
| 부팅 순서 | [SVG](uml/v0.4/interrupt_init.svg) | [PUML](uml/v0.4/interrupt_init.puml) |
| 중첩 인터럽트 | [SVG](uml/v0.4/interrupt_irq_sequence.svg) | [PUML](uml/v0.4/interrupt_irq_sequence.puml) |
| CPU 오류 대응 | [SVG](uml/v0.4/interrupt_fault.svg) | [PUML](uml/v0.4/interrupt_fault.puml) |

SVG와 PUML은 동일 설계를 표현한다. SVG는 Graphviz 및 [sequence renderer](uml/v0.4/render_interrupt_diagrams.py)로 생성한 별도 시각화이다. C 구조체와 함수 관계는 개념적 소유권/호출 관계이며 실제 ABI는 §5.2가 기준이다.

