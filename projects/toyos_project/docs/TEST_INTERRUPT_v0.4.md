# ToyOS v0.4 — Interrupt / Exception 테스트 케이스 명세서

- 대상: TODO-04, INT-DESC / INT-CTRL / INT-ENTRY / INT-TIME / INT-FAULT / INT-LOG
- 참조: [SRS v0.4](SRS_v0.4.md) · [상세 설계 v0.4](DD_INTERRUPT_v0.4.md) · [상위 Test Plan](TEST_PLAN_v0.4.md)
- 상태: TDD 작성 완료(Host Mock 26개, Host 실제 HAL 11개, ABI 1개, Ring0 3개); 구현 전 RED. 미작성 통합시험은 §5 참조.

## 1. 시험 환경 및 판정 규칙

| 구분 | 시험 대상 및 방법 | 합격 조건 |
|---|---|---|
| Host | 실제 L2 후보 소스(미구현 시 skeleton), HAL/키보드 Mock 및 ASM 주소 stand-in. 케이스마다 독립 프로세스에서 실행 | 모든 CHECK 통과, 종료 코드 0, 3초 이내; `PASS <case>` 출력 |
| ABI | GCC 32-bit freestanding, 헤더 및 정적 assert 검사 | 컴파일 오류/경고 0, 종료 코드 0 |
| Ring0 | BIOS 부팅 이미지, QEMU i386/32MiB, 실제 HAL·L2·ASM. 복귀 가능한 CPU 예외만 시험 dispatcher로 처리 | 20초 이내 I/O 0xF4에 0x10 기록 → QEMU 종료 코드 33 |
| 회귀 | 기존 Bootloader/HAL/Keyboard/Console/Shell 및 계층·API 검증 | 기존 필수 CI 게이트 전부 PASS |

- Host 초기값: IF=0, PIC IMR=0xFFFF(모든 IRQ 차단), 카운터/trace=0, PIC accept=true, PIT/UART 정상. Mock CR3=0x100000, CR2=0xDEAD0000; 별도 명시한 입력만 변경한다.
- `desc 준비`: `descriptors_is_ready()` false 확인 → `descriptors_init({0x90000},{0x3F0000})` = DESCRIPTOR_OK → ready=true. DF stack top은 시험 전용 주소이며 생산 배치가 아니다.
- `IRQ 준비`: desc 준비 → early → devices → start (각각 INTERRUPT_OK) → Mock IF=0으로 설정(IRQ 진입 모사).
- IF는 CPU 인터럽트 허용 비트, IMR은 PIC 마스크, EOI는 IRQ 처리 완료 통지다. `high:low`는 64비트 tick의 상·하위 32비트(16진수)이다.
- 각 케이스의 **합격 조건은 현재 코드의 실제 검사 범위**, §5는 아직 검사하지 않는 설계 계약이다. 선행 초기화 실패는 해당 케이스 RED이나 목표 기능 자체의 결함으로 단정하지 않는다. 빌드 실패(ERROR BUILD), 실행 불가(NOT RUN), 실행 실패(RED), 미작성(DEFERRED)을 구별한다.

## 2. 요구사항 및 테스트 추적

기존 IE-T01~13과 상위 TC 번호를 유지한다. 아래 Host 케이스 ID는 실행 인수와 동일하며 DD 절 번호는 위 상세 설계서 기준이다.

| ID | SRS / 상위 TC | 상세 설계 | 실행 시험 / 남은 검증 |
|---|---|---|---|
| IE-T01 | FR-07/08, TC-09/15 | §3, DD-C23 | desc-invalid, desc-layout, Ring0 |
| IE-T02 | FR-07/08/17, TC-09/20 | §4.1~3 | ctrl-order, ctrl-gates, Ring0 |
| IE-T03 | FR-07, TC-09 | §5, KD-03 | ABI, Ring0; 사용자 tail 등 §5 |
| IE-T04 | FR-02, NFR-03, TC-02 | §4.4~5 | irq0, irq1, spurious7, spurious15, Ring0 IRQ0 |
| IE-T05 | FR-07/28, TC-09/29 | §4.4~5, IE-04 | unregistered, irq2, accept-error; 추가 오류 주입 §5 |
| IE-T06 | FR-14/15, NFR-03, TC-19 | §4.4, IE-05 | nested; 실제 중첩/깊이 §5 |
| IE-T07 | FR-14, TC-18 | §6, IE-06 | timer, timer-fail, timer-rollover, Ring0 |
| IE-T08 | FR-07/28, TC-09 | §7.1~3 | fault, fault-ud; 실제 PF 및 record §5 |
| IE-T09 | FR-07, TC-09/15 | §7.4, CV-05 | DEFERRED (Paging/DF) |
| IE-T10 | FR-28, NFR-03/07, TC-29 | §8, IE-08 | log, log-fail, panic; 재진입/출력 장애 §5 |
| IE-T11 | FR-02/03/30, NFR-05/10, TC-02/12/30 | §2, §9 | ABI, 기존 회귀/CI |
| IE-T12 | FR-07/08/17, TC-10/15/20 | §3~5, §7 | DEFERRED (Ring3/Scheduler/Paging) |
| IE-T13 | FR-14/15, TC-18/19 | §4.4, §6 | DEFERRED (Scheduler/Lock) |

## 3. Host 단위 테스트 명세 (기존 20개)

소스: [test_host.c](../tests/interrupt/test_host.c), [run_host.py](../tests/interrupt/run_host.py). 공통 환경은 §1을 따른다. 각 행의 모든 조건을 만족해야 해당 케이스가 합격한다.

### 3.1 Descriptor Manager — IE-T01

| 케이스 / 목적 | 사전조건 및 시험 절차 | 기대 결과 |
|---|---|---|
| `desc-invalid` — 준비 전 binding 및 주소 검증 | 초기 상태에서 `descriptors_bind_df_directory({0x100000})` 호출. 이어 스택 top (0x90001, 0x3F0000), (0x90000, 0x90000)으로 각각 init 호출 | 순서대로 DESCRIPTOR_NOT_READY, DESCRIPTOR_INVALID_ARG, DESCRIPTOR_INVALID_ARG. GDT load=0, segment load=0, TR=0 |
| `desc-layout` — GDT/TSS 구성 및 CPU 적용 | desc 준비 수행. 저장된 GDTR을 통해 GDT/TSS 메모리 직접 읽기. PD=0x100001로 binding 후 0x120000으로 재호출. 동일 스택으로 init 재호출 | GDTR.limit=55, TR=0x28, GDT/segment load 각 1회, trace=`GST` (GDT→segment→TR). 아래 byte/field 비교 전부 일치. 비정렬 PD는 DESCRIPTOR_INVALID_ARG 및 DF.cr3=0x100000 유지; 정렬 PD는 DESCRIPTOR_OK 및 DF.cr3=0x120000. 중복 init은 DESCRIPTOR_BAD_STATE, GDT load 여전히 1회 |

**desc-layout의 직접 비교 데이터:** GDT index 0~4는 다음 40B를 완전 비교한다(각 행 8B, 메모리 순서).

| Index | 기대 byte (hex) |
|---|---|
| 0 | 00 00 00 00 00 00 00 00 |
| 1 | FF FF 00 00 00 9A CF 00 |
| 2 | FF FF 00 00 00 92 CF 00 |
| 3 | FF FF 00 00 00 FA CF 00 |
| 4 | FF FF 00 00 00 F2 CF 00 |
| 5, 6 | limit 하위 16bit=103, byte[5]=0x89, byte[6]=0; 복원한 TSS base는 각각 nonzero이며 서로 다름 |

| TSS | 검사할 offset(바이트): 기대값 |
|---|---|
| 일반 | 4: ESP0=0x90000; 8: SS0=0x10; 102: iomap_base=104 |
| DF | 28: CR3=0x100000; 32: EIP≠0; 36: EFLAGS=2; 56: ESP=0x3F0000; 76: CS=8; 80: SS=16; 102: iomap_base=104 |

### 3.2 Interrupt Manager 초기화 — IE-T02

| 케이스 / 목적 | 사전조건 및 시험 절차 | 기대 결과 |
|---|---|---|
| `ctrl-order` — 준비 전 호출 거절 | 초기 상태에서 start → init_devices → init_early 호출 | 세 호출 모두 INTERRUPT_NOT_READY. IF=0, IMR=0xFFFF 유지 |
| `ctrl-gates` — IDT 단계별 공개 | desc 준비 → init_early; 저장 IDTR로 256개 entry 검사. register_syscall({0}) → register_syscall({시험 stub 주소}); init_devices → start | 각 초기화 INTERRUPT_OK. early의 IDTR.limit=2047. vector 0~31 및 나머지 초기값은 아래 표와 일치. syscall NULL은 INTERRUPT_INVALID_ARG 및 gate 상위 4B=0 유지; 유효 주소는 INTERRUPT_OK, attr=0xEE. devices 후 IRQ gate 16개의 attr=0x8E, selector=8, IF=0, IMR=0xFFFF. start 후 IF=1, IMR=0xFFFC |

| early 상태의 vector | 기대 gate 값 |
|---|---|
| 0~31, 8 제외 | selector=0x08, zero byte=0, attr=0x8E, offset≠0 |
| 8 (#DF) | selector=0x30, zero byte=0, attr=0x85, offset_low=offset_high=0 |
| 32~255 | 8B 전부 0 (syscall 등록 전 0x80 포함) |

### 3.3 IRQ 라우팅 및 중첩 — IE-T04/05/06

공통 사전조건: IRQ 준비, trace 초기화. `InterruptFrame{.cs=8,.vector=V}`로 dispatch 호출한다(나머지 필드 0, IF=0). 실제 IRQ 발생이 아니라 Host Mock 호출이다.

| 케이스 / 목적 | 입력 및 절차 | 기대 결과 |
|---|---|---|
| `irq0` — timer 라우팅 | V=0x20, accept=true | tick=1, trace 정확히 `a0`, IF=0 복귀 |
| `irq1` — keyboard 라우팅 | V=0x21, accept=true | key_count=1, EOI=1, trace에 `a+K-1` 포함, IF=0 복귀 |
| `unregistered` — 미등록 IRQ 차단 | V=0x23, accept=true | EOI=1, IMR bit3=1, trace에 `ame` 포함, IF=0 복귀. 로그의 내용·실제 호출 및 재전달 억제는 이 검사에 포함되지 않음 |
| `spurious7` — 허위 IRQ7 | V=0x27, Mock accept=false | key_count=0, 추가 EOI=0, trace 정확히 `a`, IF=0 복귀 |
| `spurious15` — 허위 IRQ15 | V=0x2F, Mock accept=false | key_count=0, 추가 EOI=0, trace 정확히 `a`, IF=0 복귀. master-only EOI 동작은 HAL 시험 책임 |
| `nested` — IRQ1 처리 중 IRQ0 | V=0x21. Mock keyboard 진입 시 IF=1 확인 후 IF=0으로 바꾸고 V=0x20 dispatch, 복귀 IF=0 확인 후 원래 IF=1 복원 | key_count=1, tick=1, EOI=2, trace에 `a+Ka0-1` 포함(EOI0→EOI1), 최종 IF=0 |
| `irq2` — cascade 위반 | V=0x22, halt Mock 활성화 | IF=0에서 halt 정확히 1회, key_count=0, EOI=0, 정상 반환 금지 |
| `accept-error` — PIC 승인 실패 | V=0x21, pic_accept_irq가 PIC_INVALID_ARG 반환, halt Mock 활성화 | IF=0에서 halt 정확히 1회, key_count=0, EOI=0, 정상 반환 금지 |

trace 범례: `a`=PIC accept, `m`=mask, `+`=STI, `-`=CLI, `K`=keyboard, `0/1/e`=IRQ0/IRQ1/기타 EOI. HAL의 IRQ 번호/IF 조건이나 예상하지 않은 HAL 호출 위반도 CHECK 실패로 처리한다. 초기 IMR에서 IRQ3은 이미 차단되어 있으므로 `m` 호출 및 bit3 상태만 확인한다.

### 3.4 Timer — IE-T07

| 케이스 / 목적 | 사전조건 및 시험 절차 | 기대 결과 |
|---|---|---|
| `timer` — 초기값·정상 누적·중복 초기화 | 초기 get_ticks → timer_init → IF=0에서 timer_irq 100회(호출마다 get_ticks) → IF=1에서 get_ticks → IF=0으로 설정 후 timer_init 재호출 | 초기 0, init=TIMER_OK 및 PIT 요청 200Hz, IF=0. i번째 IRQ 뒤 tick=i(1~100). IF=1 읽기 뒤 tick=100/IF=1. 중복 init=TIMER_NOT_READY, tick=100 유지 |
| `timer-fail` — PIT 실패 후 재시도 | 초기 get_ticks, PIT Mock=PIT_IO_ERROR → timer_init → PIT_OK로 변경하고 재호출 | 초기 0, 최초 TIMER_IO_ERROR, 요청 200Hz, IF=0 및 tick=0 유지. 재시도 TIMER_OK |
| `timer-rollover` — 32비트 carry와 일관된 읽기 | timer_init 성공, 시험 seed 제공 확인. (1) 3:FFFFFFFF seed → IRQ 1회. (2) 5:FFFFFFFF seed, IF=1, reader hook에 wrap 1회 주입. (3) 6:FFFFFFFF seed, IF=1, hook에 연속 두 wrap 주입(첫 wrap 뒤 7:FFFFFFFF 재설정), fallback 호출수 초기화 | (1) 4:00000000. (2) 6:00000000, 주입 잔여 0, IF=1. (3) 8:00000000, 주입 잔여 0, IRQ-save-disable 호출 1회, IF=1 복원. 오래된 high와 새 low가 섞인 값이면 실패 |

### 3.5 Emergency Log / Panic — IE-T10

| 케이스 / 목적 | 사전조건 및 시험 절차 | 기대 결과 |
|---|---|---|
| `log` — NULL 및 길이 상한 | UART 정상, log_init → 출력 카운터 초기화. IF=1에서 log_emergency(NULL,10) → 'X' 200B 버퍼(길이 200) 전달 | LOG_OK, NULL 호출은 Serial/VGA 0회, 200B 호출은 각각 160회, VGA index 1840~1999 및 상위 byte 0x4F, 최종 IF=1 |
| `log-fail` — UART 실패 시 VGA 유지 | UART init=SERIAL_UNAVAILABLE, write=SERIAL_TIMEOUT 주입. 이후 log와 동일 | log_init=LOG_OK, NULL 0회, UART 실패에도 VGA 160회 및 Serial 시도 160회, 동일 VGA 범위/속성, IF=1 |
| `panic` — 긴 원인 메시지와 출력 실패 | log_init 정상 후 UART write timeout 설정, IF=1, 'R' 699자+NUL 문자열로 kernel_panic(reason,NULL) 호출 | Serial 시도 1~512회, VGA 512회 이하(쓰는 경우 지정 범위 및 속성), IF=0에서 halt 1회, CR2 읽기 0회, 정상 반환 금지 |

### 3.6 Fault — IE-T08

공통 사전조건: log_init 정상 후 UART write timeout 주입. IF=0에서 `fault_dispatch(&frame)` 직접 호출. 실제 CPU 예외 발생 시험이 아니다.

| 케이스 / 목적 | 입력 | 기대 결과 |
|---|---|---|
| `fault` — #PF 주소 선행 읽기 | vector=14, error_code=2, EIP=0x12345678, CS=8, Mock CR2=0xDEAD0000 | CR2 읽기 1회, 첫 trace=`C`; Serial 시도 1~512회, VGA 512회 이하, IF=0 halt 1회, 정상 반환 금지 |
| `fault-ud` — PF 외 CR2 미접근 | vector=6, CS=8, EIP=0x12345678, error_code=0 | CR2 읽기 0회, 동일 출력 상한 및 halt 조건. 실제 #UD의 synthetic error=0은 Ring0에서 별도 검사 |

fault/fault-ud는 §3.7의 읽기 전용 시험 hook으로 FaultRecord도 비교한다. 진단 문자열의 정확한 포맷은 검증하지 않는다.

### 3.7 단위 테스트 추가 (6개)

| 케이스 | 입력 / 기대 결과 |
|---|---|
| ctrl-repeat | early 및 syscall 중복 요청 → 거부, IDT 기존 2048B 불변; PIT 오류 후 start 거부, IMR=FFFF 및 IF=0 |
| timer-preinit | 초기화 전 timer_irq → IF=0 halt 1회, EOI 0회 |
| mask-error | IRQ3 mask 실패 주입 → halt 1회, 키보드 및 추가 EOI 0회 |
| eoi-error | IRQ0 EOI 오류 주입 → halt 1회, 성공한 EOI 0회 |
| bad-vector | 지원하지 않는 vector=0x30 → halt, EOI 0회 |
| fault-user-unready | 합성 CPL3 #UD (CS=0x1B, ESP=0x800000, SS=0x23), Scheduler 미준비 → 현재 범위의 panic 경로, CR2/EOI 0회; FaultRecord 값 복사와 tail 검증 |

기존 desc-invalid에 스택 top=0/DF 예약 영역 밖 주소(0x200000)를, timer-rollover에 IF=0 snapshot을 추가했다. fault 및 fault-ud는 실제 C frame 전체, CPL, tail/CR2 유효 flag 및 값까지 비교한다. 시험 전용 `ie_test_fault_snapshot`은 `tests/interrupt/test_hooks.h`에 정의한 읽기 전용 복사 인터페이스이며, 미구현 시 RED이다. invalid tail 값은 0, 유효하지 않은 CR2는 0으로 초기화한다. 사용자 frame 변경 후에도 저장된 EIP가 불변인지 확인한다. production 빌드에는 hook을 노출하지 않는다.

### 3.8 Host 실제 HAL 부분 통합 테스트 (11개)

기존 L2 구현 후보 + 실제 L1 PIC/PIT/UART/VGA/CPU IRQ·paging wrapper + 실제 Keyboard 입력 큐를 함께 링크한다. Host에서 실행할 수 없는 CPU raw 명령, port register와 VGA 물리 주소만 시험 환경으로 제공하며, VGA 구현은 0xB8000에 4KiB 시험 메모리를 매핑한 뒤 실제 함수를 호출한다. 하드웨어 자체를 검증하는 시험은 Ring0이다. 독립 프로세스마다 fresh state로 실행한다.

| 케이스 | 입력 및 기대 결과 |
|---|---|
| hal-boundary | 기존 HAL 단독 sanity: PIC mask FFFF→FFFD, PIT 200Hz=34/4D/17, UART A, VGA 0x4F41, 키보드 0x1E→a, Slave/Master EOI 각 1회 |
| hal-irq0 | 실제 PIC/PIT 경로와 L2 dispatch; tick=1, master EOI 1회 |
| hal-irq1 | 실제 Keyboard에 scan 0x1E 제공; poll=a, 추가 event 없음, STI→read→CLI→EOI |
| hal-unregistered3 | 실제 PIC IRQ3 unmask → dispatch → mask bit3=1, mask→UART 로그→master EOI |
| hal-unregistered15 | 실제 PIC IRQ15 unmask, ISR bit7=1 → mask bit15=1, 로그 후 slave→master EOI |
| hal-spurious7 | ISR bit7=0 → EOI 0회, tick/key 불변 |
| hal-spurious15 | ISR bit7=0 → master-only EOI 1회, L2 추가 EOI 0회 |
| hal-log | 실제 UART와 VGA: 161B 입력→160B, 1840~1999=0x4F58, 앞 1840칸 불변, 다음 Z는 1840, IF 보존 |
| hal-log-down | UART scratch 장치 응답 없음 → UART 출력 0, 실제 VGA는 hal-log와 동일 |
| hal-panic | 실제 UART/VGA 진단, 512B 한도, IF=0 및 halt 호출, EOI 없음 |
| hal-df | 실제 fault_double_fault 호출 → 실제 UART/VGA 비상 출력, IF=0 halt, EOI 없음 |

`hal-boundary`는 신규 L2가 미구현이어도 통과해야 하는 fixture 자체의 검증이다. 위험한 명령만 Mock으로 남긴다. `hal-df`는 C 비상 함수 직접 시험이며 실제 CPU task-gate 검증은 아래 Ring0 DF가 담당한다.

## 4. ABI 및 Ring0 통합 테스트 명세

### 4.1 ABI — IE-T03/11

소스: [test_abi.c](../tests/interrupt/test_abi.c), [frame.h](../src/l2_core/interrupt/frame.h). `make test-interrupt-abi` 실행.

- 32-bit pointer=4B, InterruptFrame=68B, interrupt_entry_table=48×4=192B.
- Frame 필드 offset: gs/fs/es/ds=0/4/8/12; edi/esi/ebp/esp_saved/ebx/edx/ecx/eax=16/20/24/28/32/36/40/44; vector/error_code/eip/cs/eflags=48/52/56/60/64.
- 새 L2 헤더와 legacy interrupts.h를 동시에 포함하고, descriptors_is_ready/init/bind_df_directory, interrupts_init_early/init_devices/start/register_syscall, interrupt_dispatch, timer_init/irq/get_ticks, fault_dispatch, log_emergency의 13개 함수 포인터 타입을 헤더 계약과 비교한다.
- 모든 static assertion 통과 및 GCC 종료 코드 0이면 PASS. 이는 C ABI 검사이며 NASM의 전체 register 복원을 단독으로 증명하지 않는다.

### 4.2 Ring0 — IE-T01/02/03/07

소스: [test_ring0.c](../tests/interrupt/test_ring0.c), [ring0_probe.asm](../tests/interrupt/ring0_probe.asm), [run_ring0.py](../tests/interrupt/run_ring0.py). 테스트용 kernel_main에서 아래 순서로 실행한다. 실제 CPU 상태 및 L2/HAL을 사용한다.

| 실행 단계 | 입력/동작 | 합격 조건 | 실패 guest code |
|---|---|---|---|
| R01 | log_init; descriptors_init({0x90000},{0x3F0000}) | LOG_OK; DESCRIPTOR_OK | 0x30/0x31 |
| R02 | 실제 SGDT, STR, CS/DS 조회 | GDTR.limit=55, TR=0x28, CS=8, DS=16; GDT byte[45]=0x8B(normal TSS busy) | 0x32/0x33 |
| R03 | interrupts_init_early, SIDT 및 gate 조회 | INTERRUPT_OK; IDTR.limit=2047, DF gate selector 하위 byte=0x30 및 attr=0x85, syscall attr=0 | 0x34/0x35 |
| R04 | EAX=0x12345678 설정 뒤 UD2 실행 | vector=6 경로에서 CS=8, DS/ES=0x10, error=0, EIP=ie_ud_fault, EAX=0x12345678. 시험 handler가 EIP=ie_ud_resume로 변경; IRETD 후 EAX 동일, exceptions=1 | 0x36/0x37 |
| R05 | EAX=0x0000FFF8 설정 뒤 mov ds,ax로 실제 #GP 발생 | vector=13 경로에서 CS=8, DS/ES=0x10, error=0xFFF8, EIP=ie_gp_fault. EIP=ie_gp_resume로 변경하여 복귀; EAX=0xFFF8, exceptions=2 | 0x36/0x38 |
| R06 | interrupts_init_devices, tick 조회, interrupts_start | 각각 INTERRUPT_OK, devices 직후 IMR=0xFFFF, 초기 tick=0 | 0x3A/0x3B/0x3C |
| R07 | HLT 대기하며 실제 PIT IRQ0 수신. 4회 이상 수신 후 CLI | 각 IRQ0 frame error=0, CS=8; 누적 tick=실제 IRQ0 count≥4, 최종 IMR=0xFFFC | 0x39/0x3D/0x3E |

모든 단계 통과 시 guest code 0x10(호스트 33). 실패 code c는 호스트 종료값 (c×2+1)로 변환된다. 20초 초과 또는 다른 종료값은 RED이며 `qemu-trace.log`에서 마지막 예외/리셋을 확인한다. #UD/#GP의 정상 복귀는 시험용 `--wrap=interrupt_dispatch`가 EIP를 변경하여 검사한다. 실제 치명 오류 처리 경로의 복귀를 의미하지 않는다.

### 4.3 추가 Ring0 검증 (실제 HAL 및 CPU)

기존 normal fixture에 VGA 비상 영역 검사(0x40) 및 i8042 output-buffer 명령을 통한 실제 IRQ1/Keyboard 입력 검증(0x41, 0x4B~0x4D)을 추가한다. 키보드 scan=0x1E, poll=a, IMR=0xFFFC. 별개 이미지에서 아래 치명 예외들을 검증한다. 두 fatal 이미지에서는 실제 CPU/HAL/L2로 처리하며 마지막 `cpu_halt_forever` 호출만 링크 wrap으로 관찰하여 IF=0 및 실제 VGA marker를 확인하고 종료 코드 33으로 종료한다. 영구 정지 명령 자체는 기존 HAL 테스트의 책임이다.

| 독립 fixture | 시험 입력 | 기대 결과 / 실패 코드 |
|---|---|---|
| page-fault | 시험 전용 PD/PT(0x200000/0x201000)로 처음 4MiB identity map; 실제 HAL CR3/PG/WP 적용 후 VA 0xDEAD0000에 supervisor write | CR3 binding/PG/WP(0x42~43), 실제 #PF CR2=0xDEAD0000·error=2·CS=8(0x44), 실제 dispatcher→fault→panic→halt, VGA marker 및 IF=0(0x45~48) |
| double-fault | #GP gate의 Present 제거 후 실제 invalid segment load; 예외 전달 중 contributory #NP 발생으로 #DF 유도 | 실제 task gate 전환, TR=0x30, ESP=0x3EC000~0x3EFFFF, 실제 비상 출력 및 IF=0 halt(0x45~49); #DF가 일반 복귀하면 실패 |

PD/PT는 Paging Manager의 가짜 구현이 아니라 시험 상황을 만들기 위한 최소한의 시험 데이터이며 실제 HAL을 사용한다. #DF 시험은 예외 전달 실패를 이용하므로 production guard 배치 또는 실제 프로세스 address space 통합의 증명은 아니다.

## 5. 설계 계약 중 추가 시험 필요 항목 (DEFERRED)

아래 표는 기존 추적성을 보존한다. §3.7~3.8과 §4.3에서 보강된 항목(IRQ3/15, Mask/EOI 오류, PF record/실제 PF, DF task gate, 로그 길이/랩어라운드 등)은 부분 검증되며 나머지 조건은 여전히 미작성이다. 번호는 상위 IE-T를 유지하며 실제 통합에 필요한 입력·관찰 기준을 기술한다. 새로운 실행 케이스가 이미 존재한다는 뜻이 아니다.

| 추적 / 대상 | 추가 입력 및 절차 | 합격 조건 / 의존성 |
|---|---|---|
| IE-T01, §3 | stack top=0, 예약영역 외 주소, guard 중첩, IF=1/PG=1, 중복 binding으로 각각 호출; TSS 모든 필드와 reserved byte 검사 | 해당 INVALID_ARG/BAD_STATE, 적용 횟수 및 이전 상태 불변; DD의 TSS 초기화 표와 전부 일치. 생산 DF 배치는 Paging/linker 확정 필요 |
| IE-T02, §4 | early/devices/start 중복 또는 순서 위반, PIT 설정 실패, syscall 중복 등록; IDT offset을 실제 entry table의 각 주소와 비교 | 정의된 실패 enum, gate/공개 상태 불변 및 실패 시 전체 마스크·IF=0; 설치된 gate 주소/selector/attr 일치 |
| IE-T03, §5 | GPR/segment/EFLAGS에 구별되는 canary 설정 후 실제 예외/IRQ, CPL0 frame 끝을 미매핑 페이지 경계에 배치 | IRETD 후 모든 저장 대상 일치, +68/+72 접근 없음; Ring3 tail 별도 IE-T12 |
| IE-T05, §4.4 | 실제 또는 Mock IRQ3/15 accept=true, mask/log/EOI 호출을 분리 추적. mask/EOI 실패 enum 주입 및 미지원 vector=0x30 dispatch | mask→IRQ 번호 기록→EOI 순서, EOI 정확히 1회, 추가 전달 차단; 오류면 IF=0 panic. 실제 PIC 동작은 QEMU/HAL 필요 |
| IE-T06, §4.4 | QEMU에서 IRQ1 handler 실행 중 실제 PIT IRQ0 발생 유도, depth와 EOI 및 IF 관찰 | depth 1→2→1→0, EOI0→EOI1, IRQ0 중 재중첩 없음, 최외곽 EOI 전 switch 0회; 마지막 항목은 Scheduler 의존 |
| IE-T07, §6 | rollover reader를 IF=0에서도 주입; timer_irq 준비 전 호출; 일반 및 fallback 반환값과 IF 확인 | 일관된 tick, IF=0 복원, 준비 전 writer는 panic; production 빌드에 시험 hook 심볼 없음 |
| IE-T08, §7 | Paging 활성화 후 미매핑 VA 0xDEAD0000에 supervisor write 하여 #PF; 원본 frame 및 record 관찰 | CR2=0xDEAD0000, error=0x2, CPL=0, EIP=실제 fault 명령 주소, record 값 복사 및 valid, user tail 미접근, PIC 호출 0회와 진단 후 정지. #UD/#GP는 has_cr2=false/cr2=0 |
| IE-T09, §7.4 | DF TSS/PD 및 guard 확정, 일반 kernel stack의 guard에서 예외 전달 실패를 유도; 독립 QEMU 이미지로 확인 | DF 전용 ESP/CR3/EIP로 진입, 독립 marker, 일반 frame/lock 사용 0회, IF=0 영구 정지, 재부팅 없음. Paging/비상 stack 및 DF 진입 구현 의존 |
| IE-T10, §8 | 159/160/161B, 줄바꿈 및 1999→1840 wrap, panic 재진입, 두 출력 경로 장애 주입 | 문자 및 위치/속성 일치, 호출당 최대 160B, 일반 cursor 불변, IF 보존, panic 총 512B 이내 및 재진입 최소 marker 후 halt. VGA HAL은 void이므로 물리 오류 주입 방식 미확정 |
| IE-T12, §3~5/7 | Ring3 사용자 ESP/SS 설정 후 int 0x80 및 사용자 #UD/#GP/#PF; 정상 프로세스 함께 실행 | 유효 syscall gate DPL3, 사용자 tail +68/+72 값 일치, 오류 프로세스만 TERMINATED, 다음 프로세스 실행, off-stack 회수; Paging/Scheduler/L4 의존 |
| IE-T13, §4/6 | 동일 우선순위 task 두 개를 실행하고 20 tick 경계에서 lock-held/preempt_count 및 safe-point를 변경; 중첩 IRQ도 주입 | nominal 5ms tick, 20 tick RR 요청, lock-held 또는 preempt_count>0에서 switch 없음; 허용 safe-point 및 최외곽 EOI 완료 후 전환, 60 tick Aging 등은 Scheduler 시험에서 확인 |

## 6. 실행 명령 및 CI

프로젝트 루트에서 실행한다.

```sh
make test-interrupt-abi
make test-interrupt-host
make test-interrupt-real-hal
python3 tests/interrupt/run_host.py desc-layout nested timer-rollover
make test-interrupt-ring0 QEMU=qemu-system-i386  # normal/PF/DF 독립 실행
make test
make test-hal-host
make test-hal-ring0 QEMU=qemu-system-i386
```

- CI: Portfolio checks의 별도 Interrupt job에서 ABI/Host/실제 HAL Host/Ring0을 독립 실행하며 기존 Boot/HAL/RVP4 job 유지. RED는 실패로 처리한다.
- 산출물: `build/boot-target/interrupt-test/` (host/ring0).
- timer rollover hook은 TOYOS_INTERRUPT_TEST 빌드에서만 제공한다. `tests/interrupt/test_hooks.h` 참조. PF 주소를 FaultRecord에서 panic으로 전달하는 인터페이스 및 legacy IRQ1 이행은 구현 시 확정할 사항이며 역방향 Log→Fault 의존을 추가하지 않는다.
- CI/자동시험 완료는 §5의 미작성 시험 통과를 의미하지 않는다.

## 7. 기존 기준 실행 기록 (2026-12-31, 로컬)

명세 수정 전 기록이며 본 문서 변경 후 재실행 결과가 아니다.

- ABI PASS; Host 0/20 PASS(20 RED: skeleton -127/trap 및 선행 단계 실패).
- C manifest 44 objects, 278 symbols, 중복 없음; 제안 호출 DAG 49 nodes, header layer PASS.
- TODO-01 22 checks, Keyboard/Console/Shell, HAL Host, types/lifetime PASS.
- Ring0 C fixture 컴파일 PASS; 당시 NASM/QEMU 미설치로 실행 NOT RUN. 전체 ASM manifest/부트 이미지 회귀는 CI 별도 확인.

## 8. 보강 fixture 기준 실행 기록

- Host Mock: 0/26 PASS, 26 RED (신규 L2 skeleton -127/trap 및 선행 초기화 실패).
- Host 실제 HAL: 1/11 PASS (hal-boundary), 10 RED (신규 L2 skeleton).
- Ring0 normal/PF/DF 각각 C fixture 컴파일 PASS; NASM/QEMU 미설치 환경에서 실제 실행 NOT RUN. CI에서 실제 빌드 및 실행 결과 확인 필요.
- Scheduler ready 판별 및 프로세스 전환 ABI는 아직 설계 미확정이므로 임의의 mock 계약을 강제하지 않는다. CPL3 미준비 fallback은 검증하지만 실제 Ring3 종료·lock/safe-point scheduling은 해당 DD 이후 테스트한다.
