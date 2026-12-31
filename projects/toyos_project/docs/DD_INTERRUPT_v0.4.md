# TODO-04 상세 설계 — 인터럽트와 CPU 예외 처리

2026-12-31 · 설계 확정(IE-01~08) · 구현 및 시험 전  
기준: [HAL 완료 코드](https://github.com/tomas-jeong543/security/commit/40e886f716a983381a134003857533c69455f33f) · [SRS](SRS_v0.4.md) · [AD](AD_v0.4.md) · [공통 DD](DD_v0.4.md) · [HAL DD](DD_HAL_v0.4.md) · [API 목록](INTERFACE_API_INDEX_v0.4.md) · [Test Plan](TEST_PLAN_v0.4.md)

## 1. 이번에 무엇을 만드는가?

현재 ToyOS는 키보드 인터럽트 하나만 처리한다. 키를 누르면 CPU가 기존 실행을 잠시 멈추고 키보드 처리 함수를 실행한 다음 원래 코드로 돌아온다. TODO-04는 이 구조를 **타이머와 CPU 오류까지 처리하는 공통 진입·복귀 체계**로 바꾼다.

- 타이머: 5ms마다 발생하는 인터럽트를 세어 커널의 시간 기준을 만든다. 이후 스케줄러가 이 값을 이용해 실행 시간을 관리한다.
- 키보드: 기존 입력 큐를 유지한다. 키보드 처리 도중 타이머가 들어와도 원래 실행 상태와 입력이 보존된다.
- CPU 오류: 잘못된 명령이나 주소 접근의 원인과 발생 위치를 기록한다. 지금은 커널 오류이면 정지한다. 나중에는 사용자 프로그램만 종료할 수 있도록 진입 구조를 준비한다.
- 비상 대응: 정상 커널 스택이 망가져 일반 오류 처리조차 할 수 없을 때 별도 스택으로 이동해 진단하고 정지한다.

**완료 범위:** Ring0에서 공통 ISR, GDT/TSS, IDT, IRQ0/1, tick, 예외와 비상 출력을 검증한다. Paging, 실제 프로세스 전환·회수, Ring3 실행 및 syscall 본체는 구현하지 않는다. DF guard 검증은 Paging 연동 후 수행한다.

![전체 모듈과 실제 호출 방향](uml/v0.4/interrupt_components.svg)

### 1.1 기존 코드를 어디까지 사용하는가?

경로는 프로젝트 루트 기준이다.

| 기존 파일 | 변경 방법 |
|---|---|
| `src/l2_core/interrupts.c` | 기존 IDT entry 작성 로직을 참고. 새 `interrupt/interrupt_control.c`로 이행 |
| `src/l2_core/interrupt_stub.asm` | PUSHAD/IRETD 원리 재사용. 모든 IRQ·예외를 받는 공통 stub으로 변경 |
| `src/l2_core/irq_dispatch.c` | IRQ1 전용 switch를 고정 handler table과 공통 처리로 교체 |
| `src/l2_core/keyboard.c` | scan code와 원형 큐 유지. EOI는 dispatcher만 담당 |
| `src/l1_hal/{cpu,pic,pit,serial,vga_hw}.h` | 구현된 HAL API 그대로 호출. 포트 번호를 L2에서 다시 정의하지 않음 |
| `src/l2_core/interrupt/{descriptors,interrupt_control,fault,timer}.skeleton.c` | 각 헤더와 아래 명세를 기준으로 실제 구현으로 교체 |
| `src/l2_core/console/log.h` 및 skeleton | 긴급 출력과 panic 구현. 일반 로그의 고급 동기화는 후속 |
| 기존 kernel 초기화/Makefile | 새 초기화 순서 및 빌드 대상으로 이행; 두 구현을 동시에 링크하지 않음 |

### 1.2 확정한 설계 결정

| 결정 | 의미 |
|---|---|
| IE-01 (1.B) | 공통 레지스터 저장 형식; 사용자 모드에서 들어온 경우에만 ESP/SS 두 필드 추가 |
| IE-02 (2.A/B) | CPU 오류 진입점 먼저 설치. 장치용 진입점은 나중에 설치하고 IRQ0/1만 활성화. syscall은 후속 |
| IE-03 (3.B) | 16개 함수 포인터 표로 IRQ 처리 함수 선택. 실행 중 바꾸지 않음 |
| IE-04 (4.B) | 처리를 모르는 실제 IRQ는 차단하고 기록한 뒤 복귀 |
| IE-05 (5.B) | 키보드 처리 중 타이머만 끼어들 수 있음 |
| IE-06 (6.B) | 64비트 tick을 32비트 두 값으로 나누어 읽기 전후 상위 값 비교 |
| IE-07 (7.B) | 가장 최근 일반 오류의 유효 레지스터와 원인을 값으로 저장 |
| IE-08 (8.B) | 일반 콘솔과 독립된 긴급 출력; 문제 발생 시에도 대기하지 않음 |

기존 KD-03/04/10, SD-08/14/15/36, CV-05, DD-C01~24 및 HAL 결정 유지. 아래 자료형 내부 이름·수치가 기존 문서에 없거나 후보였던 경우 구현 기본값으로 명시한다. 설계 선택을 새로 확정하는 것은 아니다.

## 2. 부팅 순서 (TODO-04 전체 통합 기준)

CPU가 인터럽트를 받기 전에 **어떤 코드로 들어가고 어느 스택을 쓰는지** 먼저 알려줘야 한다. 따라서 중간에 실패하면 인터럽트를 켜면 안 된다.

![초기화 순서](uml/v0.4/interrupt_init.svg)

| 순서 | 호출 및 작업 | 성공 후 보장 |
|---:|---|---|
| 0 | Kernel Entry: IF=0, PG=0. 최소 VGA 진단 준비; UART 초기화는 실패 허용 | 현재 부팅 스택 사용 가능 |
| 1 | `descriptors_init(initial_stack, df_stack)` | 런타임 GDT와 두 TSS 적용 |
| 2 | `interrupts_init_early()` | CPU 예외 0~31 수신 가능 |
| 3 | 후속 Paging: `descriptors_bind_df_directory(pd)` 후 공통 매핑 확인 및 PG/WP 활성화 | TODO-04 단독에서는 PG=0 유지 |
| 4 | `interrupts_init_devices()` | PIC 모두 마스크, IRQ 진입점 설치, timer 초기화, 기존 키보드 큐 준비 |
| 5 | `interrupts_start()` | IRQ0/1만 허용하고 마지막에 STI; 기존 Shell 실행 |
| 6 | 후속: `interrupts_register_syscall(entry)`, 검증한 ESP0 및 사용자 frame 준비 | Ring3 진입 가능 |

상태: RESET → DESCRIPTORS_READY → EARLY_READY → DEVICES_READY → STARTED. DF PD와 syscall 준비는 별도 flag. 이전 단계 미완료는 NOT_READY, 중복/잘못된 순서는 BAD_STATE, 잘못된 주소는 INVALID_ARG(해당 헤더의 enum). 검증 실패는 기존 공개 상태를 유지한다. 하드웨어 적용 도중 되돌릴 수 없는 오류는 panic. 장치 활성화 실패 시 다시 모두 마스크하고 IF=0 유지. NMI·동기 예외는 IF로 막을 수 없으므로 최소 진단은 먼저 준비한다.

## 3. TODO-04-1 — CPU가 사용할 GDT/TSS 만들기

파일: `src/l2_core/interrupt/descriptors.{h,c}`. 상위 FR-07/08, CV-05. 검증 IE-T01/09.

### 3.1 04-1a: GDT descriptor 인코딩 (사용자 구현)

Bootloader에서 이미 GDT를 만든 경험이 있다. 이번에는 커널이 직접 소유하는 GDT로 교체한다. 기존 kernel 코드/데이터 외에 사용자용 코드·데이터와 두 TSS 주소를 CPU에 알려주기 위해 필요하다.

정적 GDT는 7개 entry, 각 8바이트. **selector = index × 8 + 필요한 권한 비트**.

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

내부 인코더 예시: `encode_descriptor(uint8_t out[8], uint32_t base, uint32_t limit, uint8_t access, uint8_t flags)`.

| out 바이트 | 기록할 값(하위 8비트) |
|---:|---|
| 0, 1 | limit, limit >> 8 |
| 2, 3, 4 | base, base >> 8, base >> 16 |
| 5 | access |
| 6 | ((limit >> 16) & 0x0F) OR (flags << 4) |
| 7 | base >> 24 |

예: kernel code → `FF FF 00 00 00 9A CF 00`. TSS base=0x12345678 → `67 00 78 56 34 89 00 12`. bitfield 대신 shift/mask 사용. 입력 limit은 20비트, flags는 4비트. 내부 호출은 미리 검증한 상수/주소만 전달한다.

보조 작업(assistant): packed GDTR `{uint16_t limit; uint32_t base;}`를 만들고 size=6, GDT limit=55를 assert. 3.2까지 완료 후 다음 순서로 적용한다.

```c
cpu_load_gdt(&gdtr);
cpu_load_segments(0x08, 0x10);
cpu_load_tr(0x28);
```

CS/DS/ES/FS/GS/SS가 새 GDT 값을 사용하도록 해야 기존 Bootloader GDT 의존이 끝난다. LTR은 일반 TSS entry의 access를 busy(0x8B)로 바꾸므로 GDT를 read-only로 매핑하지 않는다.

### 3.2 04-1b: 일반 TSS와 비상 TSS 채우기 (사용자 구현)

TSS는 CPU가 스택이나 실행 환경을 선택할 때 읽는 메모리 구조체다. 여기서는 두 용도가 다르다.

- **일반 TSS:** 나중에 사용자 프로그램에서 커널로 들어올 때 커널 스택 top을 제공. 일반 스케줄링은 TSS 하드웨어 전환을 사용하지 않는다.
- **DF TSS:** 정상 스택에 예외 정보를 저장하지 못할 때 CPU가 별도 스택과 실행 주소로 전환하도록 준비.

둘 모두 정적 104바이트 packed 구조체를 0으로 초기화하고 아래 필드만 설정한다. 모든 필드와 reserved 영역을 합쳐 104바이트가 되도록 assert한다.

| Offset | 크기 | 필드 | 일반 TSS | DF TSS |
|---:|---:|---|---|---|
| 0 | 4 | backlink + reserved | 0 | CPU가 설정 |
| 4 | 4 | esp0 | initial_stack.value | 0 |
| 8 | 2 | ss0 | 0x10 | 0 |
| 12~27 | 16 | esp1/ss1/esp2/ss2(예약 포함) | 0 | 0 |
| 28 | 4 | cr3 | 0 | PG=0 초기에는 현재 CR3; Paging 전 검증된 kernel PD |
| 32 | 4 | eip | 0 | DF ASM entry 주소 |
| 36 | 4 | eflags | 0 | 0x2 |
| 40~68 | 32 | eax/ecx/edx/ebx/esp/ebp/esi/edi | 0 | esp(56)만 df_stack.value |
| 72~92 | 6×4 | es/cs/ss/ds/fs/gs(각 16비트 + reserved) | 0 | cs=0x08, 나머지 0x10 |
| 96 | 4 | ldt + reserved | 0 | 0 |
| 100 | 2 | trap | 0 | 0 |
| 102 | 2 | iomap_base | 104 | 104 |

I/O map offset=104는 TSS 한계 밖이므로 IOPL=0 사용자 프로그램의 직접 I/O를 허용하지 않는다. ESP0은 스택의 끝 주소(첫 push는 top-4), 바닥 주소가 아니다.

**주소 검증:** 초기 스택은 AD의 0x8C000~0x90000. DF는 0x300000~0x400000 예약 구간에서 별도 16KiB 스택과 4KiB guard를 할당한다. 구체 주소는 linker/메모리 DD 예약표와 대조해 확정한다. 두 스택 top은 4KiB 정렬, 16KiB 감산 시 underflow 없음, 예약 영역 내부, guard 포함 비중첩이어야 한다. 주소 인자가 잘못되면 DESCRIPTOR_INVALID_ARG. 실제 DF 주소 배치 확정 전 임의 주소를 사용하지 않는다.

`descriptors_init(VirtAddr initial_stack, VirtAddr df_stack)`: 위 검증 → 두 TSS 준비 → GDT entry 구성 → GDTR/segment/TR 적용 → ready. IF=0, PG=0 전제, 최초 한 번.  
`descriptors_bind_df_directory(PhysAddr directory)`: ready 및 IF=0, 검증된 4KiB 정렬 PD 주소를 DF TSS.cr3에 저장. 실제 매핑/소유권 검증은 Paging 담당. 미준비/잘못된 인자이면 기존 CR3 불변.  
후속 후보 `descriptors_set_tss_esp0(VirtAddr stack_top)`: 검증된 다음 프로세스 kernel stack top만 변경. 잘못된 주소면 이전 값 유지. 실제 호출은 Scheduler DD에서 정한다.

Paging 이후 GDT/TSS/IDT/DF 코드/비상 stack 및 진단 VGA는 공통 kernel mapping에 존재해야 하며 GDT/TSS는 RW, guard는 미매핑이다. DF는 일반 복귀를 하지 않는다.

## 4. TODO-04-2 — 인터럽트 진입점과 레지스터 저장

파일: `src/l2_core/interrupt/interrupt_control.{h,c}`, 기존 `interrupt_stub.asm` 이행 및 frame 공유 헤더. FR-07/08/17, DD-C23. 검증 IE-T02/03/12.

### 4.1 04-2a: IDT entry 만들기 (사용자 구현)

IDT는 CPU가 받은 번호(vector)로 **어느 함수 주소에서 실행을 시작할지 찾는 배열**이다. 기존 IRQ1에서는 IDT[0x21]만 설정했다. 이제 배열 256개 중 필요한 범위를 채운다.

```c
typedef struct __attribute__((packed)) {
    uint16_t offset_low, selector;
    uint8_t zero, attr;
    uint16_t offset_high;
} IdtGate;
```

size=8, IDTR size=6, IDTR.limit=2047. 내부 `set_gate(vector, address, selector, attr)`는 vector<256, 유효한 진입점, 정해진 selector/attr 조합을 검증하고 address 하위/상위 16비트를 나누어 채운다. 예: address=0x12345678, kernel gate → `78 56 08 00 00 8E 34 12`.

| 벡터 | Entry 값 | 설치 시점 |
|---|---|---|
| 0~31 (8 제외) | ASM stub 주소, selector 0x08, attr 0x8E | early |
| 8 (#DF) | offset 0, selector 0x30, attr 0x85 (task gate) | early |
| 0x20~0x2F | IRQ별 stub 주소, 0x08, 0x8E | devices |
| 0x80 | 검증된 L4 진입 주소, 0x08, 0xEE | 실제 syscall 준비 후 |
| 나머지 | 8바이트 전부 0 (non-present) | 항상 |

0x8E는 커널만 소프트웨어 INT로 호출 가능한 32비트 interrupt gate(진입 시 IF=0), 0xEE는 사용자도 호출 가능. 하드웨어가 자연 발생시키는 예외는 DPL0이라도 들어온다. 예약 CPU 예외도 안전 정지용 stub을 둔다. IRQ 16개 gate를 모두 두는 이유는 미등록 IRQ도 dispatcher에서 차단하기 위해서다.

`interrupts_init_early()`: descriptor ready 확인 → IDT 전체 zero → exception gate 구축 → cpu_load_idt(&idtr) → EARLY_READY.  
`interrupts_init_devices()`: EARLY_READY 확인 → pic_init_masked() → IRQ gates 등록 → timer_init() → 키보드 큐 준비 확인 → DEVICES_READY. STI 금지.  
`interrupts_start()`: DEVICES_READY 확인 → pic_unmask_irq(0), pic_unmask_irq(1) → STARTED → cpu_irq_enable(). 실패하면 mask/IF 복원 정책은 §2.  
`interrupts_register_syscall(entry)`: IF=0, early ready 및 L4 실제 실행 주소 검증 → gate 1회만 등록. TODO-04에서는 호출하지 않는다.

### 4.2 04-2b: 공통 ASM stub과 C 구조체 (사용자 구현)

인터럽트는 중단된 코드를 다시 실행해야 하므로 원래 레지스터 값이 필요하다. CPU가 자동 저장하는 정보와 ASM이 직접 저장하는 정보를 합쳐 C의 InterruptFrame으로 본다. CPU가 error code를 주지 않는 경우에는 0을 직접 push하여 구조를 동일하게 만든다.

![Frame 및 자료 소유권](uml/v0.4/interrupt_frame.svg)

```c
// core_types.h의 forward declaration을 유지하고 공유 헤더에서 정의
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

공통 구조체 68B, 사용자 진입 시 76B. `esp_saved`는 PUSHAD 직전 ESP이며 사용자 ESP가 아니다. `(frame->cs & 3) == 3`일 때만 +68/+72 접근. offsetof/sizeof와 NASM 상수의 일치 검증.

**ASM 작성 순서:**

1. vector별 stub: CPU가 error code를 넣지 않았다면 push dword 0, 그 뒤 push dword vector; 공통 entry로 JMP.
2. 공통 entry: PUSHAD → DS, ES, FS, GS 각각 zero-extended dword로 push (이 순서여야 frame 시작이 GS). 커널 데이터 selector(0x10)를 네 segment register에 설정하고 CLD.
3. 이때 ESP가 frame 시작 주소다. 저장된 일반 레지스터를 사용해 frame 주소를 보존하고 C ABI에 맞춰 호출용 스택 정렬. cdecl 인자 1개로 frame 주소를 push해 `interrupt_dispatch(frame)` 호출. 예: GPR 저장 뒤 EBX에 frame ESP를 보존 → AND ESP, -16 → SUB ESP, 12 → PUSH EBX → CALL interrupt_dispatch → MOV ESP, EBX. cdecl에서 EBX는 callee-saved이며 호출 직전 ESP는 16바이트 정렬이다.
4. 복귀: IF=0 상태에서 GS, FS, ES, DS를 역순으로 pop/복원 → POPAD → add esp, 8 (vector/error 제거) → IRETD. CPL 변경에 따른 추가 SS/ESP는 CPU가 복원한다.

CPU error code가 있는 기본 예외: 8,10,11,12,13,14,17(8은 일반 stub을 사용하지 않음). 나머지 및 IRQ/syscall에는 synthetic zero. 선택 CPU 기능(#CP 21, #VC 29, #SX 30)은 현재 baseline 미사용; 기능 활성화 시 stub 분류를 먼저 수정한다. 실제 error code가 생기는 #GP 같은 테스트는 INT 명령으로 흉내 내지 않는다. C 호출 중 frame 포인터는 빌린 값이며 반환 후 저장 금지. FPU/SIMD는 현재 제외, 커널 빌드에서도 사용 금지.

예: IRQ1 → CPU EFLAGS/CS/EIP 저장 → stub이 0,0x21 저장 → GPR/segment 저장 → C에서 vector=0x21 → EOI 후 IRETD. 단독 TODO-04에서는 동일 frame으로만 돌아간다. 후속 전환 ABI는 Scheduler DD에서 확정한다.

## 5. TODO-04-3 — IRQ 처리와 타이머

파일: `interrupt_control.c`, `interrupt/timer.{h,c}`. FR-02/14/15, NFR-03. 검증 IE-T04~07/13.

### 5.1 04-3a: IRQ Dispatcher (사용자 구현)

장치 요청 IRQ 번호(0~15)와 CPU vector(0x20~0x2F)를 구별한다. handler는 인자/반환 없는 기존 함수 형식 사용.

```c
static void (*const handlers[16])(void) = {
    [0] = timer_irq,
    [1] = keyboard_handler
};
static unsigned irq_depth; // 초기 0
```

`interrupt_dispatch(frame)` 처리 순서(의사코드):

```text
frame 유효 확인
vector 0..31 → fault_dispatch(frame); IRQ 처리하지 않음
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
현재 frame으로 복귀 (실제 전환은 후속)
```

주의: 실제 IRQ는 PIC에 EOI(처리 완료 통지)를 한 번 보내야 다음 요청을 받을 수 있다. HAL `pic_accept_irq`가 false를 반환한 가짜 IRQ는 이미 필요한 대응을 했으므로 dispatcher가 EOI를 중복 전송하면 안 된다. IRQ7은 EOI 없음, IRQ15는 master-only EOI. IRQ2는 일반 API가 처리하지 않는다. Slave EOI 순서는 HAL 소유. 미등록 실제 IRQ는 차단 → 기록 → EOI, 로그 실패에도 EOI.

### 제한적 중첩이 작동하는 이유

PIC의 고정 우선순위에서 IRQ0이 IRQ1보다 높다. IRQ1을 처리 중이라는 표시(in-service)를 EOI 전까지 유지한 채 잠시 IF를 켜면 IRQ0만 들어올 수 있다. 키보드 처리 시작 전에 STI, 끝나면 CLI. IRQ0 자체와 다른 IRQ에서는 STI하지 않는다. PIC mode/마스크 전제가 깨진 경우 STI하지 않고 진단한다.

![IRQ1 도중 IRQ0 실행 순서](uml/v0.4/interrupt_irq_sequence.svg)

IRQ0이 끼어든 경우 depth=1→2→1→0이고 EOI(0)가 EOI(1)보다 먼저이다. 중첩 최대 2(maskable IRQ 기준); exception/NMI는 별도. IRQ1 처리 중에는 block/lock/일반 console/스케줄 금지. 기존 큐에는 키보드만 쓰고 타이머는 접근하지 않는다. IRQ0에서는 실행 시간 계산과 재스케줄 요청만 하며 실제 전환은 가장 바깥 EOI 뒤, Scheduler가 safe-point/preempt_count/lock-held를 확인한 경우뿐이다.

### 5.2 04-3b: 64비트 tick (사용자 구현)

tick은 OS 부팅 이후 타이머 IRQ0을 받은 횟수다. 5ms마다 1씩 증가하지만 정확한 벽시계가 아니다. 32비트 CPU에서 uint64_t를 한 번에 읽으면 IRQ0이 중간에 값을 바꿀 수 있다. 따라서 상·하위 32비트로 나눈다.

```c
static uint32_t tick_low, tick_high; // 각각 자연 정렬
```

`timer_init()`: 최초 한 번, IF=0 및 IRQ0 masked → pit_configure((FrequencyHz){200}) → 성공 시 두 값 0, ready. 실패 TIMER_IO_ERROR(장치 설정 실패), 인자 오류는 TIMER_INVALID_ARG, 상태 미준비는 TIMER_NOT_READY. 중복은 TIMER_NOT_READY로 거부(기존 enum에는 BAD_STATE 없음; 구현 계약 기본값). 5ms는 명목 주기이며 실제 HAL divisor 내림 규칙 유지.  
`timer_irq()`: IRQ0에서만 호출, IF=0. low를 1 증가; 결과 0이면 high도 1 증가; 후속 Scheduler 준비 시 scheduler_tick(). EOI는 dispatcher 소유.  
`timer_get_ticks()`: TickCount 값 반환. 초기화 전 읽기는 초기값 0; 일반/IRQ1 문맥 및 IRQ0 갱신 후 사용 가능. NMI/예외/Panic에서 호출 금지(writer 중간 관찰 가능).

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

## 6. TODO-04-4 — 오류가 발생했을 때

파일: `interrupt/fault.{h,c}`, DF ASM entry, `console/log.{h,c}`. FR-07/08/28, CV-05. 검증 IE-T08~10/12.

![예외 판단과 정지](uml/v0.4/interrupt_fault.svg)

### 6.1 04-4a: 일반 예외 분류와 기록 (사용자 구현)

CPU가 잘못된 명령(#UD), 잘못된 권한(#GP), 잘못된 메모리 접근(#PF) 등을 감지하면 IDT의 예외 entry로 들어온다. IRQ가 아니므로 PIC EOI를 하지 않는다.

FaultRecord는 정적 1개(소유자 fault.c). 구현 기본 형태: 공통 InterruptFrame의 값 복사, cpl(u8), has_user_tail(bool), user_esp/user_ss(u32), has_cr2(bool), cr2(u32), valid flag. 외부 frame 포인터를 보관하지 않는다. DF는 별도 marker, 이 구조체로 표현하지 않는다.

`fault_dispatch(frame)`:

1. vector=14이면 `cpu_read_cr2()`로 오류 주소를 다른 처리보다 먼저 읽는다. 그 외에는 has_cr2=false/cr2=0.
2. `cpl = frame->cs & 3`; frame을 값 복사하고 CPL3일 때만 사용자 stack tail을 읽는다. error code는 hardware error 있는 vector만 의미가 있다.
3. 정적 record에 기록을 완성한 후 valid=true. 단일 CPU IF=0, 재진입 guard로 불완전·중첩 기록 방지. panic 중 추가 fault이면 이전 record 보존 후 최소 marker 및 halt.
4. TODO-04에서는 항상 kernel_panic(reason, frame). 후속에 사용자 발생 예외(예: #UD/#GP/#PF) + CPL3 + 종료 경로 준비일 때만 해당 프로세스를 TERMINATED로 표시하고 다른 스택으로 전환. 자원 해제는 L3 Reaper가 정상 문맥에서 수행한다. NMI, Machine Check, 예약 벡터, 커널 불변식 파괴는 CPL3에서 발생했어도 시스템 오류로 정지한다. #BP/#DB 복구는 제외.

#PF의 error_code 의미(비트가 1일 때): bit0 보호 위반(0이면 페이지 없음), bit1 쓰기, bit2 사용자 권한 접근, bit3 예약 비트 위반, bit4 명령어 fetch(지원 시). `(error_code >> n) & 1`로 각각 검사. raw 값은 보존. 예: CR2=0xDEAD0000, error=0x2 → 없는 페이지에 supervisor write 시도. fault가 발생한 코드의 권한은 CS에서 판단하며 오류 비트 U/S와 혼동하지 않는다. Demand paging/커널 fault 복구는 이번 범위가 아니다.

### 6.2 04-4b: Double Fault 비상 진입 (사용자 핵심 검토 + assistant 통합)

정상 예외를 전달하는 도중 연쇄 오류가 발생하여 일반 ISR 진입에 실패하는 상황에 대비한다. 단순히 예외 핸들러 안에서 다른 예외가 발생한다고 항상 #DF인 것은 아니다.

IDT[8]은 3.2의 DF TSS를 선택한다. CPU가 별도 TSS를 활성화하면 비상 ESP/EIP/CR3로 실행이 전환된다. 별도 ASM entry에서 IF=0 유지, CLD, CPU가 제공하는 0 error code를 고려해 호출 스택 정렬 후 `fault_double_fault()` 호출. 일반 InterruptFrame을 가정하지 않는다. 이 함수는 비상 marker를 출력하고 cpu_halt_forever() 호출. IRETD/task return 없음. normal TSS에 저장된 이전 상태는 유효성 검증된 값만 선택적으로 읽고 임의 포인터를 따라가지 않는다.

실제 guard 기반 #DF는 Paging 이후 시험한다. DF 전달마저 실패하면 triple fault로 이어질 수 있어 소프트웨어 복구를 보장하지 않는다.

### 6.3 04-4c: Panic 출력 및 정지 (사용자 구현)

일반 Console이 이미 lock을 갖고 있거나 그 상태 자체가 깨졌을 수 있으므로 Panic이 일반 Console을 사용하면 오류 메시지도 없이 멈출 수 있다. 아래 경로는 정적 저장소와 HAL만 사용한다.

`log_emergency(const char *text, ByteCount length)`:
- 유효한 kernel buffer만 전달받는다. NULL이면 출력하지 않는다. 입력은 최대 160B, 호출 중 직접 읽고 포인터를 보관하지 않는다.
- 독립 VGA cursor와 지정한 화면 영역에서만 쓴다. 구현 기본값: 마지막 2행(셀 1840~1999), cursor 초기값 1840, ASCII 일반 문자는 한 칸 전진, 줄바꿈은 다음 행 처음으로 이동, 2000 이상이면 1840으로 순환. 속성 0x4F(흰 글자/빨간 배경). 정상 Console의 cursor는 변경하지 않는다. 정상 출력이 나중에 덮어쓸 수 있으며 긴급 진단의 물리 출력 보호는 이번 범위 밖이다.
- 각 문자에 `vga_hw_write(index, (attr << 8) | byte)`, `serial_try_write(byte)` 호출. UART 실패 시 해당 문자 포기, 재시도 루프 없음. 양쪽이 실패해도 계속 정지 경로로 진행.
- IRQ-save/restore로 호출자의 IF 상태를 유지한다. heap/FS/lock/일반 console 금지.

`kernel_panic(const char *reason, const InterruptFrame *frame)`:
1. cpu_irq_disable(); static panic guard 확인. 이미 panic 중이면 최소 고정 marker만 시도하고 바로 halt.
2. 원인, vector/error/EIP/CPL, 유효한 GPR/segment/복귀 정보, PF 주소, 사용자 tail(유효할 때만)을 정적 buffer 또는 문자 단위 16진수 formatter로 출력. frame=NULL이면 원인만. PF 주소는 fault_dispatch에서 보존한 값 이용.
3. 전체 출력 512B 상한; 각 출력마다 남은 budget을 줄인다. reason은 정적 kernel 문자열, 길이는 최대 160B까지 검사. printf/heap/일반 log 금지.
4. cpu_halt_forever(). 반환하지 않는다.

정상 일반 로그 DEBUG/INFO/WARN/ERROR 계약은 그대로 두고 긴급 경로와 분리한다. UART 초기화 실패 시 VGA 우선; UART는 100000 polling 상한의 HAL 구현을 재사용한다.

## 7. 구현 분담 및 진행 순서

아래 사용자 TODO는 기존 결정대로 유지한다. 사용자 코드 작성 전에 assistant가 해당 테스트와 필요한 기반을 먼저 제공한다.

| TODO | 사용자가 채울 핵심 | assistant 준비/통합 |
|---|---|---|
| 04-1a | GDT byte encoder | 상수·packed 구조체·assert·HAL 적용 |
| 04-1b | normal/DF TSS 필드 | linker 예약 검증·주소 검사·DF entry |
| 04-2a | IDT entry 인코딩 | IDT 초기화 상태·vector map |
| 04-2b | 공통 ASM 저장/복원 | vector macro·ABI 검사·빌드 |
| 04-3a | IRQ 라우팅·accept/mask/EOI | depth 관리·중첩 전제·mock trace |
| 04-3b | tick 증가/읽기 | PIT 연동·향후 scheduler hook |
| 04-4a | CPL, #PF 비트 해석 | FaultRecord·분류 기준·시험 입력 |
| 04-4b | DF 핵심 설정 검토 | 비상 stack 및 격리 시험 |
| 04-4c | panic 정지 및 제한 출력 | guard·formatter·HAL 연결 |
| 04-5 | 공동 리뷰 | 기존 코드 중복 제거·빌드·TDD·CI·문서/manifest 일치 |

최소 emergency output은 04-1 전에 준비한다. 새 구현으로 이행하면서 기존 IRQ1 경로를 삭제하고, 기존 Shell·키보드 동작과 HAL/Bootloader 검증을 계속 유지한다. API Index/Manifest/계층 검사는 실제 구현에 맞춰 변경한다. 실패 enum과 데이터 수명을 각 함수 계약대로 검증한다.

## 8. SRS/AD/DD 추적과 시험 계획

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
| 13 | FR-14/15, TC-18/19 | 5ms nominal tick, safe-point/lock-held/preempt_count 조건과 중첩 후 EOI 완료→실제 전환 | 후속 Scheduler 통합 |

TDD 목표: 각 세부 케이스는 정상/경계/실패 입력, expected enum/output/order와 Mock port trace, QEMU isolated image 성공/실패 marker 및 timeout을 정의한다. TODO-04 단계에서는 Host와 실제 Ring0 실행을 요구하고 이전 HAL 필수 게이트를 유지한다. 후속 의존 케이스는 DEFERRED로 구분하며 PASS로 오인하지 않는다. 실제 CI 수정/실행은 테스트 구현 때 수행.



## 9. UML — 그림으로 보기

| 내용 | 바로 보기 | 편집 원본 |
|---|---|---|
| 모듈과 역할 | [SVG](uml/v0.4/interrupt_components.svg) | [PUML](uml/v0.4/interrupt_components.puml) |
| 레지스터 저장 구조 | [SVG](uml/v0.4/interrupt_frame.svg) | [PUML](uml/v0.4/interrupt_frame.puml) |
| 부팅 순서 | [SVG](uml/v0.4/interrupt_init.svg) | [PUML](uml/v0.4/interrupt_init.puml) |
| 중첩 인터럽트 | [SVG](uml/v0.4/interrupt_irq_sequence.svg) | [PUML](uml/v0.4/interrupt_irq_sequence.puml) |
| CPU 오류 대응 | [SVG](uml/v0.4/interrupt_fault.svg) | [PUML](uml/v0.4/interrupt_fault.puml) |

SVG는 동일 설계를 읽기 좋게 다시 그린 시각화(PlantUML 미설치 환경에서 Graphviz 및 별도 sequence 렌더러 사용)이며 편집용 PUML과 함께 유지한다. 재생성 스크립트: [render_interrupt_diagrams.py](uml/v0.4/render_interrupt_diagrams.py). C 구조체와 함수의 관계를 나타내며 C++ 상속이 아니다. 실제 ABI는 §4.2의 byte offset이 기준이다.
