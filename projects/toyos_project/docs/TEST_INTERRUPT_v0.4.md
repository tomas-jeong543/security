# ToyOS v0.4 — Interrupt / Exception 테스트 케이스 명세서

- 대상: TODO-04, INT-DESC / INT-CTRL / INT-ENTRY / INT-TIME / INT-FAULT / INT-LOG
- 참조: [SRS v0.4](SRS_v0.4.md) · [상세 설계 v0.4](DD_INTERRUPT_v0.4.md) · [상위 Test Plan](TEST_PLAN_v0.4.md)
- 상태: TDD 보강(격리 Host 32개, 실제 모듈 Host 통합 16개, ABI 1개, Ring0 독립 이미지 4개). 신규 구현 전 RED; 실행 환경 및 후속 의존 검증은 §5~7 참조.

## 1. 시험 환경 및 판정 규칙

| 구분 | 시험 대상 및 방법 | 합격 조건 |
|---|---|---|
| Host 단위 | 실제 L2 후보 소스(미구현 시 skeleton), 오류 주입용 HAL/키보드 Mock 및 벡터별 서로 다른 ASM 주소 stand-in. 케이스마다 독립 프로세스에서 실행 | 모든 CHECK 통과, 종료 코드 0, 3초 이내; `PASS <case>` 출력 |
| Host 통합 | 실제 PIC/PIT/UART/VGA/IRQ wrapper/Keyboard/Console/Shell C 소스 및 TODO-04 후보. CPU 특권 명령과 장치 레지스터만 시험 대역; VGA C 코드는 고정 주소에 시험용 RAM을 매핑하여 실행 | 케이스당 5초 이내, 종료 0; 완성 모듈 기준 케이스와 신규 케이스를 각각 판정 |
| ABI | GCC 32-bit freestanding, 헤더 및 정적 assert 검사 | 컴파일 오류/경고 0, 종료 코드 0 |
| Ring0 | BIOS 부팅 이미지, QEMU i386/32MiB, 실제 HAL·L2·ASM. 정상/치명 #PF/guard #DF/전달 실패 #DF는 별도 부팅. 복귀 시험의 EIP와 치명 시험의 최종 halt 관찰만 test wrap | 20초 이내 I/O 0xF4에 0x10 기록 → QEMU 종료 코드 33 |
| 회귀 | 기존 Bootloader/HAL/Keyboard/Console/Shell 및 계층·API 검증 | 기존 필수 CI 게이트 전부 PASS |

- Host 초기값: IF=0, PIC IMR=0xFFFF(모든 IRQ 차단), 카운터/trace=0, PIC accept=true, PIT/UART 정상. Mock CR3=0x100000, CR2=0xDEAD0000; 별도 명시한 입력만 변경한다.
- `desc 준비`: `descriptors_is_ready()` false 확인 → `descriptors_init({0x90000},{0x3F0000})` = DESCRIPTOR_OK → ready=true. DF stack top은 시험 전용 주소이며 생산 배치가 아니다.
- `IRQ 준비`: desc 준비 → early → devices → start (각각 INTERRUPT_OK) → Mock IF=0으로 설정(IRQ 진입 모사).
- IF는 CPU 인터럽트 허용 비트, IMR은 PIC 마스크, EOI는 IRQ 처리 완료 통지다. `high:low`는 64비트 tick의 상·하위 32비트(16진수)이다.
- 각 케이스의 **합격 조건은 현재 코드의 실제 검사 범위**, §5는 아직 검사하지 않는 설계 계약이다. 선행 초기화 실패는 해당 케이스 RED이나 목표 기능 자체의 결함으로 단정하지 않는다. 빌드 실패(ERROR BUILD), 실행 불가(NOT RUN), 실행 실패(RED), 미작성(DEFERRED)을 구별한다.

## 2. 요구사항 및 테스트 추적

기존 IE-T01~13과 상위 TC 번호를 유지한다. 아래 Host 단위 및 통합 케이스 ID는 실행 인수와 동일하며 DD 절 번호는 위 상세 설계서 기준이다.

| ID | SRS / 상위 TC | 상세 설계 | 실행 시험 / 남은 검증 |
|---|---|---|---|
| IE-T01 | FR-07/08, TC-09/15 | §3, DD-C23 | desc-invalid, desc-layout, desc-boundaries, Ring0 |
| IE-T02 | FR-07/08/17, TC-09/20 | §4.1~3 | ctrl-order, ctrl-gates, ctrl-repeat, Ring0 |
| IE-T03 | FR-07, TC-09 | §5, KD-03 | ABI, Ring0 GPR/segment/EFLAGS; fault-record-pf/ud의 CPL0 경계 |
| IE-T04 | FR-02, NFR-03, TC-02 | §4.4~5 | irq0, irq1, spurious7/15, irq-shell, hal-spurious7/15, Ring0 IRQ0/1 |
| IE-T05 | FR-07/28, TC-09/29 | §4.4~5, IE-04 | unregistered, irq2, accept-error, mask-error, eoi-error, bad-vector |
| IE-T06 | FR-14/15, NFR-03, TC-19 | §4.4, IE-05 | nested, Ring0 실제 IRQ0 중첩; 내부 depth 및 switch는 §5 |
| IE-T07 | FR-14, TC-18 | §6, IE-06 | timer, timer-fail, timer-rollover, timer-preinit, timer-pit, Ring0 |
| IE-T08 | FR-07/28, TC-09 | §7.1~3 | fault, fault-ud, fault-record-pf/ud, fault-user-unready, Ring0 page-fault |
| IE-T09 | FR-07, TC-09/15 | §7.4, CV-05 | df-direct, Ring0 double-fault 및 double-fault-delivery(시험용 페이지 테이블); 생산 배치 §5 |
| IE-T10 | FR-28, NFR-03/07, TC-29 | §8, IE-08 | log, log-fail, panic, log-positions, panic-reentry, log-console, log-uart-timeout |
| IE-T11 | FR-02/03/30, NFR-05/10, TC-02/12/30 | §2, §9 | ABI, completed, irq-shell, Ring0 Shell, 기존 회귀/CI |
| IE-T12 | FR-07/08/17, TC-10/15/20 | §3~5, §7 | DEFERRED (Ring3/Scheduler/Paging) |
| IE-T13 | FR-14/15, TC-18/19 | §4.4, §6 | DEFERRED (Scheduler/Lock) |

## 3. Host 단위 테스트 명세 (32개)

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
| `unregistered` — 미등록 IRQ 차단 | V=0x23, accept=true | EOI=1, IMR bit3=1, trace에 `amLe` 포함, IF=0 복귀. 실제 긴급 VGA 출력이 mask와 EOI 사이에 시작됨. IRQ 번호 문자열의 세부 형식과 재전달 억제는 별도 검증 |
| `spurious7` — 허위 IRQ7 | V=0x27, Mock accept=false | key_count=0, 추가 EOI=0, trace 정확히 `a`, IF=0 복귀 |
| `spurious15` — 허위 IRQ15 | V=0x2F, Mock accept=false | key_count=0, 추가 EOI=0, trace 정확히 `a`, IF=0 복귀. master-only EOI 동작은 HAL 시험 책임 |
| `nested` — IRQ1 처리 중 IRQ0 | V=0x21. Mock keyboard 진입 시 IF=1 확인 후 IF=0으로 바꾸고 V=0x20 dispatch, 복귀 IF=0 확인 후 원래 IF=1 복원 | key_count=1, tick=1, EOI=2, trace에 `a+Ka0-1` 포함(EOI0→EOI1), 최종 IF=0 |
| `irq2` — cascade 위반 | V=0x22, halt Mock 활성화 | IF=0에서 halt 정확히 1회, key_count=0, EOI=0, 정상 반환 금지 |
| `accept-error` — PIC 승인 실패 | V=0x21, pic_accept_irq가 PIC_INVALID_ARG 반환, halt Mock 활성화 | IF=0에서 halt 정확히 1회, key_count=0, EOI=0, 정상 반환 금지 |

trace 범례: `a`=PIC accept, `m`=mask, `+`=STI, `-`=CLI, `K`=keyboard, `0/1/e`=IRQ0/IRQ1/기타 EOI. HAL의 IRQ 번호/IF 조건이나 예상하지 않은 HAL 호출 위반도 CHECK 실패로 처리한다. IRQ3은 시험에서 먼저 unmask하여 실제 mask bit 전이를 확인한다. L=긴급 VGA 첫 출력.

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

기본 fault 케이스는 CR2 및 정지 경로를 검사하고, 추가 fault-record 케이스는 값 복사/권한/tail을 직접 검사한다. 진단 문자열의 구체적인 서식은 설계에서 고정하지 않았으므로 내용 전체의 일치 여부는 별도 확인한다.

### 3.7 보강 단위 케이스 (12개)

| 케이스 | 시험 절차 | 합격 조건 |
|---|---|---|
| desc-boundaries | stack=0, 초기 top=0x91000, DF top=0x300000/0x401000; IF=1 또는 PG=1; 정상 init 후 두 TSS 104B 비교 | 주소 INVALID_ARG, 상태 BAD_STATE, 실패 중 GDT load=0/ready=false; 정상 TSS의 전 필드 및 reserved byte DD와 일치 |
| ctrl-repeat | 초기화 후 early 반복, syscall gate를 다른 주소로 중복 등록, PIT 실패로 devices 및 start 요청 | 앞 두 호출 BAD_STATE 및 IDT 전체 불변; PIT 실패 NOT_READY, IMR=0xffff/IF=0 |
| mask-error | IRQ3 unmask 후 입력, Mock mask 결과 INVALID_ARG | mask 시도 1회, IRQ3 mask bit 불변, halt 1회, IF=0, EOI=0 |
| eoi-error | IRQ0에서 Mock EOI 결과 INVALID_ARG | halt 1회, IF=0, EOI 시도 1회 |
| bad-vector | vector=0x30 | halt 1회, IF=0, EOI=0 |
| timer-preinit | 초기화 전 timer_irq | IF=0 halt, EOI=0 |
| log-positions | 159B 후 XY, 이어 160/161B | X는 index1999, Y는1840, 속성0x4f; 호출 상한160, IF=1 유지 |
| df-direct | 초기화 후 fault_double_fault() 직접 호출 | CR2 읽기/EOI=0, 제한 출력 및 halt 1회; CPU task 전환은 Ring0 별도 |
| fault-record-pf | 접근 금지 페이지 바로 앞에 68B CPL0 frame, #PF error2/EIP0x12345678/EAX0x11223344; halt 후 원본 페이지도 접근 금지 | CR2 선행 1회/EOI0, 저장값 전체 일치, valid, CPL0, user tail 없음, CR2=0xdead0000. 원본 접근 시 실패 |
| fault-record-ud | 같은 경계에 #UD error0, 동일 원본 접근 금지 | 전체 frame 사본, valid, CPL0, user tail 없음, has_cr2=false/cr2=0, EOI0 |
| fault-user-unready | 합성 CPL3 #UD, CS=0x1b, user ESP=0x800000, SS=0x23; Scheduler 준비 전, 원본 EIP 수정 | panic/halt, CR2/EOI0, snapshot에 CPL3/tail 정확, 저장 EIP=0x400000 유지 |
| panic-reentry | 첫 Serial write에서 kernel_panic 재호출 | 재진입 후 IF=0 halt 1회, 총 출력 경계512B 이하 |

기존 ctrl-gates는 실제 entry table의 각 주소까지 비교하고 timer-rollover는 IF=0 fallback도 확인한다. fault record 확인용 `ie_test_fault_snapshot`는 시험 전용 값 복사 인터페이스(유효 record일 때 true)이며 구현 시 TOYOS_INTERRUPT_TEST에서만 제공한다(실제 공개 API 변경 없음). 제공 전에는 RED이다.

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
| R08 | QEMU i8042 D2 명령으로 help+Enter 및 break(0x9e) 입력 | 실제 IRQ1 6회, keyboard_poll의 문자 5개와 break 무출력, 실제 Shell help 결과가 VGA에 존재 | 0x40~0x46 |
| R09 | IRQ1 내 실제 keyboard_handler 호출 후 시험 wrapper가 IRQ0 도착까지 HLT | 각 IRQ1에서 IRQ0 중첩, tick=IRQ0 횟수, IMR=0xfffc, PIC ISR의 IRQ0/1 비트 모두 해제 | 0x47~0x49 |
| R10 | UD2 전 EAX~EDI/EBP 및 FS=0x23/GS=0/DF·CF=1 설정 | frame 및 IRETD 후 canary 복원, C dispatcher에서 DF=0, IF=0; 실제 예외 entry table 주소와 IDT 일치 | 0x4a~0x4d |
| R11 | 기존 HAL VGA와 신규 emergency log 연결 | index1839 불변, 1840=0x4f58 | 0x4e |
| R00 | log_init 성공 후 실제 ASM export 확인 | interrupt_entry_table 및 interrupt_double_fault_entry 주소 nonzero, 미구현이면 RED (시험용 weak 참조만 허용; 가짜 정의 없음) | 0x4f |

모든 단계 통과 시 guest code 0x10(호스트 33). 실패 code c는 호스트 종료값 (c×2+1)로 변환된다. 20초 초과 또는 다른 종료값은 RED이며 `qemu-trace.log`에서 마지막 예외/리셋을 확인한다. #UD/#GP의 정상 복귀는 시험용 `--wrap=interrupt_dispatch`가 EIP를 변경하여 검사한다. 실제 치명 오류 처리 경로의 복귀를 의미하지 않는다.

### 4.3 실제 완성 모듈 연동 — Host (16개)

소스: [test_real_hal.c](../tests/interrupt/test_real_hal.c), [run_host.py --real-hal](../tests/interrupt/run_host.py).

| 케이스 | 연결 및 입력 | 합격 조건 |
|---|---|---|
| hal-boundary | 기존 HAL 실제 C 소스 단독 기준: PIC IRQ1 unmask, PIT 200Hz, UART A, VGA 쓰기, scan 0x1e, IRQ15 EOI | IMR0xfffd, PIT 34/4d/17, UART A, VGA0x4f41, key a, slave/master EOI 각1회 |
| completed | 실제 Keyboard → Shell → Console → VGA로 help+Enter 입력 | 키 5회 읽기, VGA help 표시, 직접 handler에서는 EOI0. 새 TODO 미구현과 무관하게 PASS |
| hal-irq0 | L2 dispatch의 IRQ0 | 실제 PIC EOI1, tick1 |
| hal-irq1 | scan0x1e, IRQ1 dispatch | 실제 STI→read→CLI→EOI, poll a 1회 |
| hal-unregistered3 / hal-unregistered15 | IRQ3/15 unmask 이후 dispatch, IRQ15 ISR bit7=1 | mask→UART 로그→EOI; IRQ15 slave→master |
| hal-spurious7 / hal-spurious15 | ISR bit7=0 | IRQ7 EOI0, IRQ15 master-only EOI1, tick/key 불변 |
| hal-log / hal-log-down | UART 정상 또는 scratch probe 실패, 161B X 후 Z | VGA 1840~1999 X, 앞 영역 불변, 다음 Z index1840, UART 160 또는 0, IF 보존 |
| hal-panic / hal-df | kernel_panic 또는 fault_double_fault 직접 호출 | 실제 UART/VGA 제한 출력, IF0 halt, EOI0, 일반 VGA 영역 불변 |
| irq-shell | 신규 INT-CTRL → 실제 PIC/Keyboard → Shell/Console/VGA. help+Enter, break 0x9e, IRQ0 | help 표시, 키 6회 읽음, break 이벤트 없음, master EOI 7회, tick=1 |
| timer-pit | 신규 Timer + 실제 PIT configure, IRQ 100회 | 실제 divisor bytes 0x34/0x4d/0x17, 매 tick 정확히 증가, IF 보존 |
| log-console | 실제 VGA/Console/UART, 일반 A 출력, 긴급 X/newline/Y 후 B | 1840/1920 cell 0x4f58/0x4f59, 정상 A/B 및 cursor 불변, UART 문자열 일치, IF 보존 |
| log-uart-timeout | 위와 동일하되 UART THRE=0 | VGA 및 cursor 동일, UART write0회, 3문자×100000회 LSR polling 후 반환, IF 보존 |

완성 모듈은 링크 단계에서 실제 소스를 사용한다. 시험 대역은 x86 특권 명령, PIC/PIT/UART/i8042 레지스터 값만 제공한다. VGA는 시험 프로세스가 0xb8000에 mmap한 메모리에 **실제 VGA 코드**가 접근한다. 단위 Mock은 하드웨어 정상동작으로는 만들기 어려운 반환 오류/재진입 등 주입을 위해서만 별도 유지한다. Host는 CPU 자체의 동작을 증명하지 않는다.

### 4.4 치명 예외 Ring0 독립 이미지 (3개)

소스: [test_fatal_ring0.c](../tests/interrupt/test_fatal_ring0.c). 사용자 프로세스나 생산 Paging 없이 시험 전용 4MiB identity map과 guard를 만든다. 실제 HAL CR3/PG/WP, TSS와 IDT를 사용한다.

| 실행 | 입력 | 합격 조건 |
|---|---|---|
| page-fault | 미매핑 0xdead0000에 supervisor write | 실제 vector14/error2/CS8/CR2 정확, production dispatcher/fault/log 진행, TR0x28, IF0 및 VGA 긴급 출력 후 halt 호출 |
| double-fault | 일반 ESP=0x8c000, 바로 아래 0x8b000 미매핑 guard에서 UD2 예외 전달 실패 유도 | DF task gate로 TR0x30, ESP 0x3ec000~0x3effff, 지정 CR3, 일반 dispatch 호출 없음, IF0, VGA 비상 진단 및 halt 호출 |

| double-fault-delivery | #GP gate Present 제거 후 invalid selector load → 예외 전달 중 #NP 발생 | 실제 DF task gate TR0x30, 비상 ESP/CR3 및 IF0, 긴급 VGA 출력 후 halt |

halt의 마지막 경계만 wrap해서 guest 성공/실패 코드로 QEMU를 종료한다. 따라서 실제 영구 HLT 반복 자체의 증거는 아니며, HAL 정지 구현의 별도 검증과 구별한다. 각 이미지의 실패 코드는 0x50~0x5d, 성공은 0x10이다.

## 5. 추후 통합 또는 미검증 계약 (DEFERRED)

| 추적 | 남은 항목 / 의존성 |
|---|---|
| IE-T01/09 | 생산 linker/Paging의 DF stack 및 guard 실제 예약, 공유 매핑, PD binding 소유권 및 재등록 정책 확정; 현재 QEMU fixture 주소/시험 PD와 구별 |
| IE-T02 | devices/start 성공 이후 반복 호출 및 불변 상태 확인 추가; syscall 실제 서비스 주소 검증은 L4 연동 |
| IE-T03/06 | 내부 irq_depth 1→2→1→0 직접 관찰 및 모든 IRQ에서 전체 레지스터 복원, CPL3 tail과 syscall 복귀는 후속 Ring3 연동 |
| IE-T05 | 긴급 로그의 정확한 IRQ 번호 문자열/실제 미등록 IRQ 재전달 억제: 출력 형식 및 물리 IRQ 별도 검증 |
| IE-T08/10 | 실제 진단 문자열 전체/두 출력 장치 동시 물리 장애(VGA HAL은 void); production halt 영구 정지 및 재진입 record 보존 추가 관찰 |
| IE-T12 | Ring3, 사용자 syscall/fault, 다른 프로세스 실행 및 off-stack 회수: Paging/Scheduler/L4 의존 |
| IE-T13 | scheduler safe-point / lock-held / preempt_count / RR 및 Aging: Scheduler/Lock 의존 |

## 6. 실행 명령 및 CI

프로젝트 루트에서 실행한다.

```sh
make test-interrupt-abi
make test-interrupt-host
make test-interrupt-real-hal
python3 tests/interrupt/run_host.py desc-layout nested timer-rollover
make test-interrupt-ring0 QEMU=qemu-system-i386 # 정상 및 치명 이미지 4개
# 개별 실행: test-interrupt-ring0-normal / test-interrupt-ring0-fatal
make test
make test-hal-host
make test-hal-ring0 QEMU=qemu-system-i386
```

- CI: Portfolio checks의 별도 Interrupt job에서 ABI/Host 단위/Host 통합/Ring0 정상/Ring0 치명 시험을 독립 실행하며 기존 Boot/HAL/RVP4 job 유지. RED는 실패로 처리한다.
- 산출물: `build/boot-target/interrupt-test/` (host/ring0).
- timer rollover hook은 TOYOS_INTERRUPT_TEST 빌드에서만 제공한다. `tests/interrupt/test_hooks.h` 참조. PF 주소를 FaultRecord에서 panic으로 전달하는 인터페이스 및 legacy IRQ1 이행은 구현 시 확정할 사항이며 역방향 Log→Fault 의존을 추가하지 않는다.
- CI/자동시험 완료는 §5의 미작성 시험 통과를 의미하지 않는다.

## 7. 실행 기록 (2027-01-02)

**CI 53294239213:** Bootloader/기존 OS, 기존 HAL Host/Ring0, RVP4 및 신규 ABI PASS. Host 단위 32 RED(-127 또는 skeleton trap SIGILL), 실제 모듈 Host 2/16 PASS 및 14 RED(선행 skeleton). 치명 Ring0 3개는 이미지 생성 및 QEMU 진입 후 guest 0x58(log_init NOT_IMPLEMENTED) RED. 정상 Ring0는 미구현 ASM export로 링크 실패. 후속 시험 수정은 이 심볼들을 시험 코드에서만 weak 참조하여 정상 이미지도 부팅 가능하게 하되, 실제 export가 없으면 0x4f RED로 판정한다. 생산 코드 링크 규약은 변경하지 않는다.

**기존 로컬 기록:**

- ABI PASS; Host 단위 0/32 PASS (32 RED, 미구현 skeleton 및 선행 초기화 실패). Host 통합 2/16 PASS (hal-boundary 및 completed PASS, 신규 14 RED).
- 기존 Keyboard/Console/Shell, HAL Host 13개 및 wrapper/PIC dispatch 회귀, TODO-01 22 checks, types/lifetime PASS.
- Ring0 정상 및 치명 fixture C 컴파일 PASS; NASM/QEMU 부재로 실제 이미지 빌드/실행 및 전체 인터페이스 ASM 검사 NOT RUN. 실제 후보 구현 및 Ring0 검증을 통과한 것은 아니다.

### 이전 기준 (2026-12-31)

명세 수정 전 기록이며 본 문서 변경 후 재실행 결과가 아니다.

- ABI PASS; Host 0/20 PASS(20 RED: skeleton -127/trap 및 선행 단계 실패).
- C manifest 44 objects, 278 symbols, 중복 없음; 제안 호출 DAG 49 nodes, header layer PASS.
- TODO-01 22 checks, Keyboard/Console/Shell, HAL Host, types/lifetime PASS.
- Ring0 C fixture 컴파일 PASS; 당시 NASM/QEMU 미설치로 실행 NOT RUN. 전체 ASM manifest/부트 이미지 회귀는 CI 별도 확인.
