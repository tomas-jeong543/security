# ToyOS v0.4 — HAL 테스트 설계 및 RED 기준

**요구사항 기준:** [SRS v0.4](SRS_v0.4.md) · [시스템 Test Plan TC-01~30](TEST_PLAN_v0.4.md)  
**대상 설계:** [HAL 상세 설계서](DD_HAL_v0.4.md) · [공통 DD](DD_v0.4.md)  
**대상 구현:** TODO-03 / L1 HAL  
**기준 개정:** 2026-12-29  
**상태:** 초기 RED 기록을 보존하고 TODO-03-5에서 구현된 HAL의 필수 검증으로 전환

## 1. 목적과 범위

HAL의 공개 인터페이스, 하드웨어 제어 절차 및 오류 처리 계약을 구현 전에 실행 가능한 테스트로 정의한다. 테스트 결과는 실제 구현의 관찰값이며, 시험 대상 함수를 모의 구현으로 대체하여 정상 동작을 주장하지 않는다. 기존 ToyOS 부팅 이미지와 회귀 테스트는 유지한다.

## 2. 테스트 계층 및 대역

| 계층 | 시험 대상 | 대역/환경 | 검증 범위 |
|---|---|---|---|
| Host unit | PIC/PIT/Serial/VGA cursor/atomic load-store | C 테스트 대역: inb/outb, CPU IF save/restore | 포트 접근 순서, 입력 검증, 상태·횟수·오류 계약 |
| Ring0 fixture | CPU/IRQ/GDT/IDT/TR/CR3/PG/WP/TLB, atomic exchange, byte I/O, VGA | 기존 TODO-02 Bootloader + 독립 QEMU test kernel | 실제 특권 명령, page fault, 주소 변환, IF 및 MMIO |
| System integration | Scheduler, Interrupt Manager, Timer Manager, Lock Manager 및 Console | 실제 커널 이미지 | IRQ0/IRQ1, EOI 후 선점, 토큰 소유권, 기존 기능 회귀 |

~~~mermaid
flowchart TD
    A["Host test case"] --> B["Actual PIC/PIT/Serial/VGA HAL C code"]
    B --> C["Fake port I/O / fake IF state"]
    C --> D["Trace and state assertions"]
    E["QEMU Ring0 fixture"] --> F["Actual CPU / port / VGA HAL"]
    F --> G["QEMU x86 CPU and device"]
    G --> H["Guest debug-exit status"]
    I["System integration"] --> J["Actual L2 Core + HAL"]
~~~

Host 대역은 port 주소와 값, 읽기·쓰기 횟수, PIC ISR 선택, UART THRE 응답 시점 및 IF save/restore 횟수를 기록한다. PIC의 정상/가짜 IRQ는 ISR 값을 제어하여 재현하고 UART의 최종 검사 성공 및 timeout은 LSR의 준비 시점을 조정하여 재현한다. 각 case는 별도 프로세스로 실행되므로 UART의 정적 초기화 상태가 다른 case로 누출되지 않는다.

PIT/Serial은 각각 TODO-03-3a 및 TODO-03-4a부터 실제 pit.c 및 serial.c를 사용한다. TODO-03-5 이후 Host runner는 실제 소스만 컴파일하며 Skeleton fallback을 허용하지 않는다. PIC/CPU 목표 헤더가 없거나 함수 타입이 불일치하는 경우는 RED_BUILD이다. 실제 함수 동작을 실행하지 않은 컴파일 오류는 동작 검증 성공으로 간주하지 않는다.

## 3. 실행 방법

프로젝트 루트( projects/toyos_project )에서 실행한다.

~~~sh
make test-hal-host
make test-hal-ring0 QEMU=qemu-system-x86_64.exe
# Linux QEMU 환경
make test-hal-ring0 QEMU=qemu-system-i386
# 특정 컴포넌트만 실행
python3 tests/hal/run_host.py pic
python3 tests/hal/run_host.py pit serial
~~~

Host 실행에는 GCC 및 Python 3이 필요하다. Ring0에는 추가로 32-bit freestanding 빌드, NASM, ld, objcopy, QEMU가 필요하다. Ring0는 기존 Bootloader의 stage1/stage2 및 kernel entry를 재사용하며 테스트용 이미지와 object는 build/boot-target/hal-test/ 내부에 생성한다. 기본 os12.img 또는 기존 smoke kernel을 변경하지 않는다. QEMU는 isa-debug-exit을 이용하며 guest code 0x10의 프로세스 종료값 33만 PASS로 인정한다. 실행 timeout은 기본 15초이다.

Host는 build/hal-test/host에 실행 파일을 생성한다. 시험 결과가 하나라도 RED 또는 RED_BUILD이면 nonzero 종료 코드를 반환한다. 기존 baseline make test와 HAL TDD suite는 별도 명령으로 유지한다. GitHub Actions의 기존 Portfolio checks workflow에서 두 종류를 자동 실행한다(§9 참조).

## 4. 전체 테스트 추적 매트릭스 (HAL-T01~T11)

HAL-T01~T11은 상세 설계서의 상위 검증 요구 식별자이다. 각 요구는 실행 환경별 하위 case로 분해된다. Host case는 T04부터 시작하지만 T01~T03이 삭제된 것이 아니며 Ring0 fixture 및 일부 Host atomic case에서 검증한다.

| 요구 ID | 검증 목적 | 실행 case / 환경 | 범위 |
|---|---|---|---|
| HAL-T01 | C/NASM ABI, Port I/O, atomic 기본 계약 | atomic-load-store (Host), Ring0 0x26/0x28 및 word I/O 타입 검사 | 부분: 실제 word I/O 및 전체 ABI는 후속 |
| HAL-T02 | CPU IF 및 중첩 IRQ token | Ring0 0x22 | target 실행 필요 |
| HAL-T03 | CR0/CR3/TLB 및 supervisor WP | Ring0 0x23~0x25 | target 실행 필요 |
| HAL-T04 | PIC 초기화 / cascade / mask | PIC-init, PIC-mask (Host) | 자동 |
| HAL-T05 | PIC 잘못된 IRQ 및 출력 인자 | PIC-invalid (Host) | 자동 |
| HAL-T06 | 정상·spurious IRQ / EOI | PIC-IRQ (Host) | 자동 |
| HAL-T07 | PIT divisor / mode / 오류 | PIT-valid, PIT-invalid (Host) | 자동 |
| HAL-T08 | UART 초기화 / polling / timeout | UART-unready, UART-init, UART-bad, UART-ready, UART-timeout (Host) | 자동 |
| HAL-T09 | VGA cell / cursor / console 회귀 | VGA-cursor (Host), Ring0 0x27, 기존 Console 회귀 | 부분 자동 / 통합은 후속 |
| HAL-T10 | 부팅 및 실제 Timer/IRQ1/IRQ0 처리 | 기존 부팅 smoke + 신규 HAL 통합 kernel (후속) | 기존 smoke만 자동 |
| HAL-T11 | EOI 이후 스케줄링 / Lock / IRQ token 소유권 | L2 통합 시나리오 (후속) | NOT RUN, 통합 구현 전 |

T01~T11은 테스트 요구의 순서이고 아래 Host/Ring0 표는 실행 환경별 상세 분해이다. RED_BUILD 및 NOT RUN을 PASS로 취급하지 않는다.

### 4.1 SRS → 시스템 TC → HAL DD → 하위 시험 추적

SRS는 WHAT 및 시스템 수용 기준을, DD는 HOW 및 컴포넌트 계약을 명세한다. HAL 테스트는 두 문서를 함께 기준으로 작성한다. 아래의 연결은 HAL이 직접 소유하거나 지원하는 요구의 일부에 대한 추적이며, 시스템 TC 전체를 대체하지 않는다. SRS에 직접 수치가 없는 레지스터 설정과 오류 규약(예: PIC IRQ2 거부, UART 100000회)은 HAL DD에서 도출된 상세 수용 조건이다.

| HAL 요구 ID | SRS FR/NFR | 시스템 Test Plan ID | HAL DD 절 및 상세 계약 |
|---|---|---|---|
| HAL-T01 | FR-07, FR-18(Port I/O 기반만), NFR-10 | TC-09/15/21/30 | §4.2~4.3 C/NASM ABI, byte/word I/O; §5.2 Descriptor 적용; §5.6 Atomic |
| HAL-T02 | FR-15, NFR-03 | TC-11/19 | §5.4 IF 토큰; §5.5 문맥별 복원 |
| HAL-T03 | FR-04/05/07/08/09, NFR-01/02/06 (CPU primitive 부분) | TC-03/04/05/09/10/13/15 | §5.3 CR0/CR3/TLB; §8 초기화 |
| HAL-T04 | FR-02/14, NFR-03 | TC-02/04/18/19 | §6.2 PIC 초기화; §6.3 IMR 및 Cascade |
| HAL-T05 | NFR-04 (오류 계약의 HAL 상세화) | TC-11/30 (관련 검증) | §6.1, §6.3~6.4 잘못된 입력·출력 불변 |
| HAL-T06 | FR-02/14, NFR-03 | TC-02/04/18/19 | §6.4 IRQ 수락·EOI, spurious |
| HAL-T07 | FR-14, NFR-04 | TC-18/30 | §7.1 200Hz, divisor, range 검증, control word |
| HAL-T08 | FR-28, NFR-03/04 (장치 초기화 및 제한된 호출) | TC-29/30 | §7.3 COM1, IRQ 비활성, 100000회 polling |
| HAL-T09 | FR-02/03/28 | TC-02/29 | §7.2 VGA cell/cursor; §3.1 Console 소유권 |
| HAL-T10 | FR-01/02/04/07/14/28, NFR-07 | TC-01/02/04/09/14/18/29 | §8 초기화, §1.1 IRQ0 경로, §6.2~6.4, §7 |
| HAL-T11 | FR-14/15, NFR-02/03/08 | TC-11/18/19 | §5.4~5.5 IRQ token/idle/safe-point, §6.4 EOI |

**횡단 요구:** FR-30, NFR-05/10 및 TC-12/30은 전체 HAL 시험의 실행·의존성 검증 및 결과 추적에 적용한다. 기존 make test의 layer/API 검사와 Portfolio checks 자동 실행을 유지한다.

**요구 커버리지의 남은 범위:** FR-04~09의 guard, 동적 map/unmap, pool 및 Ring3 격리, FR-07/08의 실제 DF/사용자 fault 종료, FR-14의 RR 20 tick·aging 60 tick 및 idle 실행 검증, FR-15의 donation/lock 순서, FR-18의 ATA 전송, FR-28의 log level/panic 정상 경로는 각 L2/ATA 및 통합 검증에서 추가로 추적한다. HAL-T01~11의 구성만으로 이 요구 전체가 충족되었다고 판정하지 않는다.

## 5. 상세 시험 절차 (HAL-T01~T11)

각 HAL-Txx는 요구 추적 ID이며 하위 시험은 HAL-Txx-a, b 등으로 구분한다. 기존 실행기의 case 명칭은 변경하지 않는다. 각 하위 시험은 사전 상태, 입력 및 관찰 가능한 기대값을 정의한다. 현재 Host 자동 시험은 13 case, Ring0은 단일 test image 내부의 단계별 assertion이다. 하위 식별자는 독립 실행 파일이나 추가 자동 테스트 개수를 의미하지 않는다. 아래에서 **계획**으로 표시한 절차는 아직 자동화되지 않았다.

### 5.1 HAL-T01 — C/NASM 호출 계약, CPU descriptor 및 Port I/O

**목적:** 하위 명령 실행이 성공하더라도 C 호출자의 레지스터가 손상되거나 잘못된 주소·값이 적용되는 오류를 검출한다.

| 하위 ID / 실행 경로 | 사전 조건·실행 절차 | 기대 결과 및 PASS 기준 |
|---|---|---|
| T01-a / Host atomic-load-store | uint32_t word=0; atomic_store_release(&word, 0x12345678); relaxed/acquire load 각각 실행 | 두 반환값 모두 0x12345678 |
| T01-b / Ring0 0x26 | abi_word=3; EBP=0x12345678, EBX=0x87654321, ESI=0xAABBCCDD, EDI=0x55667788; cpu_atomic_exchange(&abi_word,8) 호출 후 caller가 인자 8 bytes 제거 | EAX=3, 메모리=8, 네 레지스터 모두 초기값 유지; fixture 함수가 호출자로 정상 복귀해 0 반환 |
| T01-c / Ring0 0x26 | 별도 word=5에 cpu_atomic_exchange(&word,9), 이후 release store 20 및 acquire load | 교환 반환 5, word=9; 이후 읽기=20 |
| T01-d / Ring0 0x21 | test GDT 5 entries(40 bytes), IDT 256 entries(2048 bytes), normal/DF TSS 구성; cpu_load_gdt, cpu_load_segments(8,0x10), cpu_load_tr(0x18), cpu_load_idt | SGDT: base=fixture GDT, limit=39; CS=8, DS=SS=0x10; STR=0x18; SIDT: base=fixture IDT, limit=2047 |
| T01-e / Ring0 0x28 | COM1 scratch port 0x3FF의 원래 값을 inb로 저장; outb(0x3FF,0x5A); inb 재조회 | 반환 0x5A; 시험 종료 전 원래 값을 되돌리는 write 실행(복원 재조회는 현 코드에 없음) |
| T01-f / Ring0 compile-time | inw, outw 포인터의 함수 타입 검사 | inw: uint16_t (*)(uint16_t); outw: void (*)(uint16_t,uint16_t); 컴파일 성공 |

**실패 조건:** 위 assertion 불일치 시 해당 Ring0 guest code로 종료하거나 Host exit 1. 예외, link 실패, timeout은 PASS가 아니다.

**계획 범위:** inw/outw의 실제 장치 word 전송, byte/word EAX 상위 비트 직접 관찰, 모든 NASM API의 callee-saved register·ESP 직접 비교, DF=0 확인, concurrent acquire/release publication은 별도 검증이 필요하다. 현재 T01-b는 대표 exchange를 대상으로 하며 전체 ABI 혹은 메모리 순서의 동시성 증명으로 해석하지 않는다.

### 5.2 HAL-T02 — IRQ 상태 저장 및 복원

**목적:** HAL이 저장 이전의 IF 상태를 잃어버리거나 중첩 임계구역 종료 시 IRQ를 조기 활성화하는 오류를 검출한다.

**사전 조건:** Ring0, 유효 GDT/IDT 준비 완료(전체 HAL fixture는 TSS 포함; 독립 IRQ 시험은 boot GDT와 시험용 IDT 사용). fixture가 직접 Master/Slave IMR에 0xFF를 기록하여 실제 장치 IRQ를 마스킹한다. 관찰은 HAL의 반환값뿐 아니라 PUSHFD/POP으로 읽은 실제 EFLAGS bit 9를 사용한다.

| 하위 ID | 실행 절차 | 기대 IF / 토큰 |
|---|---|---|
| T02-a | cpu_irq_disable → save_disable → restore | IF=0 → token.was_enabled=0, IF=0 → IF=0 |
| T02-b | cpu_irq_enable → save_disable(outer) → save_disable(inner) | IF=1 → outer=1, IF=0 → inner=0, IF=0 |
| T02-c | restore(inner) → restore(outer) → cpu_irq_disable | IF=0 → IF=1 → IF=0 |

각 단계의 관찰값이 일치해야 PASS. 하나라도 불일치하면 guest 0x22. 이 시험은 IRQ token과 실제 IF 상태를 검증하며 NMI 차단, Scheduler 선점 정책, idle의 STI/HLT 동작은 검증하지 않는다. 실제 IRQ context와 token ownership의 검증은 T11에서 수행한다.

**TODO-03-1a 독립 실행:** `make test-hal-irq-host`는 실제 C wrapper와 scalar raw 대역을 연결하여 3회 저장·복원의 값 전달 및 중첩 동작을 검증한다. 하드웨어 IF 검증은 아니다. `make test-hal-irq-ring0 QEMU=qemu-system-i386`는 기존 T02-a~c와 독립 IDT를 사용하여 실제 IF를 검증한다. 두 명령은 Portfolio checks의 필수 gate이며 전체 HAL RED와 분리된다. QEMU exit 33만 Ring0 PASS로 간주한다.

### 5.3 HAL-T03 — Paging, CR0.WP 및 TLB

**목적:** 잘못된 page directory 적용, 잔존 TLB 엔트리 및 supervisor write protection 누락을 발견한다.

**사전 조건:** 32-bit protected mode, PG=0, IF=0, 4KiB 정렬의 fixture page directory/table; 첫 4MiB는 identity mapping이고 VA 0x00400000은 별도 test PTE에 연결한다. page A[0]=0x12345678, page B[0]=0xABCDEF01. Page Fault handler는 test write 명령의 EIP만 승인하고 다른 예외를 실패 처리한다.

| 하위 ID / guest code | 실행 절차 | 기대값 / PASS 기준 |
|---|---|---|
| T03-a / 0x23 | 원래 CR0를 MOV로 읽고 cpu_read_cr0 비교; cpu_set_cr3(directory PA); cpu_read_cr3; cpu_enable_paging_wp | 읽기=원래 CR0; CR3의 directory 주소 일치; 새 CR0=원래 CR0 OR 0x80010000; alias read=0x12345678 |
| T03-b / 0x24 | alias를 page A에서 B로 변경 후 cpu_invlpg(0x00400000), alias read | 0xABCDEF01, 이전 A값이면 실패 |
| T03-c / 0x24 | alias를 B에서 A로 변경 후 cpu_reload_cr3(), alias read | 0x12345678 |
| T03-d / 0x25 | A의 PTE를 present=1, RW=0, user=0으로 변경; INVLPG 후 Ring0에서 alias에 0xDEADBEEF 쓰기 시도 | #PF 정확히 1회; error code 하위 3bit=0b011 (present/protection, write, supervisor); CR2=0x00400000; 원래 값 0x12345678 유지; fault handler가 지정된 후속 EIP로 복귀 |

비정상 예외는 0x2F, CPU 리셋/정지는 timeout으로 실패한다. 테스트 page table은 HAL 명령의 관찰을 위한 fixture이며 운영 PTM, frame allocator, Ring3 fault 정책의 검증을 대체하지 않는다.

**TODO-03-1b 독립 실행:** `make test-hal-paging-host`는 실제 C wrapper와 scalar raw 대역으로 CR3 하위 비트 마스킹 및 PhysAddr/VirtAddr 전달을 검사한다. `make test-hal-paging-ring0 QEMU=qemu-system-i386`는 기존 T03-a~d 시험 본문을 그대로 사용하고, Bootloader의 flat GDT와 시험용 IDT/#PF handler를 사용하므로 미구현 descriptor 및 word I/O API에 의존하지 않는다. 두 명령은 Portfolio checks의 필수 gate이다. QEMU exit 33만 Ring0 PASS로 판정한다.

### 5.4 HAL-T04 — PIC 초기화와 마스크 불변조건

**목적:** 잘못된 vector remap, 활성화 전 IRQ 전달, 다른 장치의 mask 손실 또는 slave cascade 누락을 검출한다. 환경은 Host의 모의 IMR과 IF이다.

**T04-a / PIC-init:** IF=0 및 초기 모의 포트 상태에서 pic_init_masked(). 전체 장치 write trace는 다음 12개와 순서까지 동일해야 한다. 선택적인 port 0x80 delay는 trace에서 제외한다.

| 단계 | Master write (port,value) | Slave write (port,value) | 의미 |
|---|---|---|---|
| 1 | (0x21,0xFF) | (0xA1,0xFF) | 기존 IRQ 차단 |
| 2 | (0x20,0x11) | (0xA0,0x11) | ICW1: 초기화 |
| 3 | (0x21,0x20) | (0xA1,0x28) | ICW2: vector base |
| 4 | (0x21,0x04) | (0xA1,0x02) | ICW3: cascade |
| 5 | (0x21,0x01) | (0xA1,0x01) | ICW4: 8086 mode, normal EOI |
| 6 | (0x21,0xFF) | (0xA1,0xFF) | 최종 all masked |

최종 pic_read_mask()=0xFFFF, IF=0.

**T04-b / PIC-mask:** 초기 Master=Slave=0xFF, IF=1. 1은 masked, 0은 enabled이다. 다음 함수는 모두 PIC_OK를 반환해야 한다.

| 순서 | 호출 | Master IMR(0x21) | Slave IMR(0xA1) | 판정 의도 |
|---|---|---|---|---|
| 0 | 초기 상태 | FF | FF | 전부 차단 |
| 1 | unmask(1) | FD | FF | IRQ1만 허용 |
| 2 | unmask(10) | F9 | FB | slave bit2 및 master cascade bit2 허용 |
| 3 | unmask(15) | F9 | 7B | IRQ1/10 유지, IRQ15 추가 |
| 4 | mask(10) | F9 | 7F | IRQ15가 남아 cascade 유지 |
| 5 | mask(15) | FD | FF | 마지막 slave 제거, cascade 차단 |
| 6 | mask(15) 반복 | FD | FF | 멱등성 |

현재 코드에서 step 1은 master 값만 직접 assertion하고, step 2는 Slave (0xA1,0xFB) → Master (0x21,0xF9) 순서까지 assertion한다. step 3~5는 두 IMR 값을 모두 비교하며 step 6 이후 pic_read_mask()=0xFFFD를 확인한다. 이후 IF=0에서 IRQ8 unmask/mask를 반복하고 IF=0 유지 여부를 검사한다. 모의 port 접근 중 IF는 0이어야 하며 save/restore 횟수는 균형을 이루어야 한다. 표에서 직접 assertion하지 않은 각 중간 상태까지 확인하는 보강은 후속 작업이다.

**TODO-03-2a 독립 필수 게이트:** `make test-hal-pic-mask-host`는 기존 PIC-init, PIC-mask와 T05-a 중 mask/unmask invalid 입력 3개(PIC-mask-invalid)를 실제 PIC 구현에 대해 실행한다. TODO-03-2b의 pic_accept_irq/EOI 선언 및 구현이 아직 없더라도 이 단계의 검증을 막지 않는다. 기존 전체 HAL Host 계약은 그대로 유지하며, PIC-invalid의 나머지 조건 및 PIC-IRQ는 TODO-03-2b에서 완료한다.

### 5.5 HAL-T05 — PIC 입력 검증 및 실패의 무부작용

**목적:** IRQ2(cascade 전용), 범위 밖 IRQ 및 NULL output pointer로 인한 잘못된 하드웨어 접근을 방지한다.

**T05-a / PIC-invalid:** 초기 port 접근 및 token 횟수=0, accepted=true.

| 입력 | 기대 결과 |
|---|---|
| pic_mask_irq(2) | PIC_INVALID_ARG |
| pic_unmask_irq(16) | PIC_INVALID_ARG |
| pic_mask_irq(255) | PIC_INVALID_ARG |
| pic_accept_irq(7,NULL) | PIC_INVALID_ARG |
| pic_accept_irq(2,&accepted) | PIC_INVALID_ARG, accepted=true 유지 |
| pic_eoi(16) | PIC_INVALID_ARG |

모든 호출 후 nreads=nwrites=saves=restores=0 이어야 한다. 오류 발생 시 기존 출력 인자 및 하드웨어 상태를 건드리지 않는지가 핵심이다. 모든 유효/무효 번호에 대한 조합 전수 검사는 현재 포함되지 않는다.

### 5.6 HAL-T06 — 정상 IRQ / Spurious IRQ / EOI

**목적:** 가짜 IRQ를 정상 처리하거나 Master/Slave의 EOI 전송을 누락·중복하는 오류를 검출한다.

**T06-a / PIC-IRQ:** IF=0인 Host 대역이 ISR bit7의 값을 제어한다. ISR은 현재 처리 중인 IRQ를 표시하는 In-Service Register이다. 0x0B는 ISR 선택, 0x0A는 IRR 선택 복구, 0x20 command는 EOI이다.

| IRQ / ISR 조건 | pic_accept_irq 결과 | 수락 검사에서의 write trace | 이후 별도 pic_eoi 호출 / 예상 trace |
|---|---|---|---|
| IRQ0 정상 | PIC_OK, true | 없음 | Master (0x20,0x20) |
| IRQ7 ISR=0x80 | PIC_OK, true | (0x20,0x0B), (0x20,0x0A) | Master (0x20,0x20) |
| IRQ7 ISR=0x00 | PIC_OK, false | (0x20,0x0B), (0x20,0x0A) | 호출하지 않음 |
| IRQ15 ISR=0x00 | PIC_OK, false | (0xA0,0x0B), (0xA0,0x0A), (0x20,0x20) | 호출하지 않음 |
| IRQ15 ISR=0x80 | PIC_OK, true | (0xA0,0x0B), (0xA0,0x0A) | Slave (0xA0,0x20) → Master (0x20,0x20) |

각 trace는 개수·포트·값·순서를 모두 비교한다. 최종 IF=0 및 save/restore 균형을 확인한다. Spurious의 handler 미호출은 L2의 책임이며 이 Host case는 handler 호출을 실제 관찰하지 않는다. 실제 dispatch와 EOI 후 안전 지점은 T11에서 검증한다.

**TODO-03-2b 필수 게이트:** `make test-hal-pic-host`에서 기존 PIC-init, PIC-mask, PIC-invalid, PIC-IRQ를 모두 실제 PIC 코드로 실행한다. 추가 Legacy IRQ1 dispatch Host fixture는 PIC API를 test double로 대체하여 정상 수락 시 검사→handler→EOI 순서, 수락 거부 또는 오류 시 handler/EOI 생략, 기타 vector 무시를 확인한다. 실제 IRQ7/15 하드웨어 전달 및 전체 Interrupt Manager 통합 검증은 후속 단계이다.

### 5.7 HAL-T07 — PIT frequency/divisor 설정

**목적:** divisor 산술·경계 입력 처리 및 low/high byte 기록 순서 오류를 검출한다. IF=0, port 접근 기록 초기화 상태에서 실행한다.

| 하위 ID | 요청 FrequencyHz | 계산 및 기대 결과 | port write trace |
|---|---:|---|---|
| T07-a / PIT-valid | 200 | floor(1193182/200)=5965=0x174D; PIT_OK | (0x43,0x34), (0x40,0x4D), (0x40,0x17) |
| T07-b / PIT-valid | 596591 | divisor=2=0x0002; PIT_OK | (0x43,0x34), (0x40,0x02), (0x40,0x00) |
| T07-c / PIT-invalid | 0 | 나눗셈 정의 불가; PIT_INVALID_ARG | 없음 |
| T07-d / PIT-invalid | 1 | divisor=1193182 > 65536; PIT_INVALID_ARG | 없음 |
| T07-e / PIT-invalid | 18 | divisor=66287 > 65536; PIT_INVALID_ARG | 없음 |
| T07-f / PIT-invalid | 1193182 | divisor=1; PIT_INVALID_ARG | 없음 |
| T07-g / PIT-invalid | UINT32_MAX | divisor=0; PIT_INVALID_ARG | 없음 |

0x34는 channel 0, low/high, mode 2, binary 설정이다. 잘못된 입력 모두 nreads=nwrites=0 및 IF=0을 유지해야 한다. 유효 입력은 위 trace와 순서가 일치해야 한다. divisor=65536의 0 encoding은 DD의 하드웨어 표현 계약이지만 정수 Hz 입력에서 이 값은 생성되지 않으므로 현재 API fixture에서는 별도 입력으로 도달하지 않는다. 주기적으로 발생하는 실제 IRQ0 및 tick 계수는 T10에서 검증한다.

**TODO-03-3a 필수 게이트:** `make test-hal-pit-host`는 기존 HAL-T07의 PIT-valid(2개 입력) 및 PIT-invalid(5개 입력)를 실제 `pit.c`에 대해 실행한다. 로컬 최초 구현 검증은 PASS=2, RED=0, RED_BUILD=0이며 32-bit freestanding C 컴파일도 통과했다. 실제 주기 IRQ0 및 tick 검증은 T10/T11에서 수행한다.

### 5.8 HAL-T08 — UART 초기화, 전송과 제한된 polling

**목적:** 초기화되지 않은 장치 접근, DLAB 설정 오류, 무한 대기, 준비 직전 timeout, 중복 전송 또는 IF 복원 누락을 검출한다. 각 Host case는 별도 프로세스에서 시작한다.

| 하위 ID / case | 사전 상태·입력 | 기대 반환 및 관찰 값 |
|---|---|---|
| T08-a / UART-unready | 미초기화; serial_try_write('x') | SERIAL_UNAVAILABLE; 읽기/쓰기 0회 |
| T08-b / UART-init | Scratch=0x39; serial_init | SERIAL_OK; scratch=0x39 복원, IF=0; 아래 11회 trace 일치 |
| T08-c / UART-bad | scratch read가 항상 0xFF 반환; serial_init 후 serial_try_write('x') | 두 호출 모두 SERIAL_UNAVAILABLE; 초기화 실패 시 scratch port 이외 write 금지; 반환 전 scratch의 관찰 초기값 0xFF로 복원; 후속 출력 I/O 0 |
| T08-d / UART-ready | 초기화 성공, IF=1; LSR bit5가 첫 읽기부터 1; serial_try_write('A') | SERIAL_OK; LSR 1회, THR(0x3F8)에 0x41 1회; save=restore=1; IF=1 |
| T08-e / UART-ready | 초기화 성공, IF=1; 99999회까지 LSR=0, 100000번째 LSR=0x20; serial_try_write('B') | SERIAL_OK; LSR=100000, THR에 0x42 정확히 1회; save=restore=100000; IF=1 |
| T08-f / UART-timeout | 초기화 성공; 준비 시점을 100001번째로 설정; 초기 IF=0/1 각각 serial_try_write('x') | SERIAL_TIMEOUT; 각 LSR=100000, THR write=0, save=restore=100000, 각 초기 IF 보존 |

**T08-b 초기화 trace:**

| 순서 | Port | Value | 대상 |
|---:|---|---|---|
| 1 | 0x3FF | 0x5A | scratch test |
| 2 | 0x3FF | 0xA5 | scratch test |
| 3 | 0x3FF | 0x39 | scratch restore |
| 4 | 0x3FB | 0x03 | LCR: 8N1, DLAB=0 |
| 5 | 0x3F9 | 0x00 | IER: IRQ disable |
| 6 | 0x3FB | 0x80 | LCR: DLAB=1 |
| 7 | 0x3F8 | 0x01 | DLL: divisor low |
| 8 | 0x3F9 | 0x00 | DLM: divisor high |
| 9 | 0x3FB | 0x03 | LCR: 8N1, DLAB=0 |
| 10 | 0x3FA | 0x00 | FCR: FIFO off |
| 11 | 0x3FC | 0x03 | MCR: DTR/RTS |

T08-d~f에서 모의 LSR 읽기와 THR 쓰기 시 IF=0이 아닌 경우 즉시 실패한다. 검사 100000회는 시간 단위가 아니며 실제 전송 완료나 외부 장치 수신을 보장하는 검사가 아니다. Host runner의 case별 5초 timeout은 무한 루프에 대한 별도 외부 감시이다.

**TODO-03-4a 필수 게이트:** `make test-hal-serial-host`는 기존 HAL-T08의 5개 Host 실행 case(T08-a~f)를 실제 `serial.c`에 대해 실행한다. 최초 로컬 검증에서 UART PASS=5, RED=0, RED_BUILD=0; 전체 HAL Host PASS=13, RED=0, RED_BUILD=0; 32-bit freestanding C 컴파일 통과. 실제 UART 송신/Logger 통합은 후속 TC-29 검증 범위로 유지한다.

### 5.9 HAL-T09 — VGA MMIO 및 cursor

**목적:** 80×25 화면 셀의 위치 계산, 16bit cell 입출력, hardware cursor port 순서 및 기존 콘솔 동작 회귀를 검출한다.

| 하위 ID / 환경 | 입력 | 기대 결과 |
|---|---|---|
| T09-a / Host VGA-cursor | vga_hw_cursor(0) | (0x3D4,0x0F),(0x3D5,0x00),(0x3D4,0x0E),(0x3D5,0x00) |
| T09-b / Host VGA-cursor | vga_hw_cursor(1999=0x07CF) | (0x3D4,0x0F),(0x3D5,0xCF),(0x3D4,0x0E),(0x3D5,0x07) |
| T09-c / Ring0 0x27 | vga_hw_write(0,0x1F41), vga_hw_write(1999,0x2E5A), 동일 index read | 각각 0x1F41/0x2E5A; 직접 volatile MMIO read at 0xB8000 및 0xB8F9E도 동일 |
| T09-d / 기존 baseline | 기존 keyboard/console/shell regression, help/echo/version/clear, backspace, long input/scroll | 기존 test_core assertions 및 legacy kernel/shell prompt smoke 통과 |

0x1F41의 하위 byte 0x41은 문자 A, 상위 byte 0x1F는 속성 값이다. 1999는 마지막 유효 위치이며 범위 밖 index는 HAL에서 검증하는 것이 아닌 호출자 전제 조건이므로 invalid index로 실제 메모리를 건드리는 시험을 하지 않는다. 신규 Console/HAL 통합 경로의 화면 회귀는 해당 L2 구현 후 재시험한다.

**TODO-03-4b 필수 게이트:** 기존 `vga_hw.c` 동작은 변경하지 않는다. `make test-hal-vga-host`는 T09-a/b를, 기존 `make test-hal-ring0`는 Paging 활성화 이후 fixture의 하위 4MiB identity mapping에서 T09-c를 실행하며 두 step 모두 CI 필수이다. 기존 `make test` 및 QEMU legacy smoke는 T09-d를 검증한다. 로컬 Host VGA PASS=1, RED=0, RED_BUILD=0; baseline keyboard/console/shell 회귀 및 32-bit VGA·Ring0 C 컴파일 통과. 실제 운영 L2 Paging의 0xB8000 supervisor R/W 매핑 및 Console 동기화는 해당 L2 구현 후 재검증한다. NASM/QEMU가 없는 로컬에서 Ring0 실행 결과는 추정하지 않는다.

### 5.10 HAL-T10 — 실제 부팅, PIT/IRQ/키보드 통합 (계획 + 기존 baseline)

**목적:** 개별 HAL 함수가 성공하더라도 초기화 순서나 PIC/IDT/PIT 연결이 어긋나 실제 IRQ가 전달되지 않는 문제를 검증한다.

| 하위 ID | 사전 조건·실행 순서 | 기대 결과 | 현재 범위 |
|---|---|---|---|
| T10-a | 기존 os12.img 빌드 후 QEMU 부팅 | kernel 및 shell prompt 도달 | 기존 CI 자동 |
| T10-b | TODO-02 독립 image 부팅, 손상된 header/CRC fixture 사용 | 정상 BootInfo import 완료; header 실패 E06; CRC 실패 E08 | 기존 CI 자동 |
| T10-c | 신규 통합 kernel; IF=0, PIC IMR=0xFFFF; IDT/필수 manager 준비 → PIT 200Hz 및 IRQ0/IRQ1 handler 등록 → 필요한 라인만 unmask → STI | 최종 Master IMR=0xFC, Slave=0xFF(IRQ0/1만 활성화하는 fixture 조건); IDT vector 0x20/0x21 대응; 준비 전 handler 진입 없음 | 계획 |
| T10-d | IRQ0/1만 unmask하고 IF=1; test tick 초기값 T를 기록; QEMU에서 IRQ0 관측 및 특정 수의 IRQ 처리를 기다림 | 시험용 counter에서 정상 IRQ0 handler/EOI 횟수 일치, tick이 실제 처리 횟수만큼 증가. 예: 정상 IRQ0 10회 처리 시 tick delta=10. 정해진 timeout 내 진전 없거나 중복 tick/EOI면 FAIL | 계획 |
| T10-e | QEMU에 단일 키(예: A의 make/break)를 주입, 기존 입력 queue/console 경로 관측 | IRQ1 handler 진입과 정상 IRQ별 EOI, make/break 상태에 맞는 기존 입력 정책 및 shell 출력; 유령 문자 없음 | 계획 |
| T10-f | 준비된 VGA/Serial 진단 API 각각 사용; Serial 미가용 fixture도 별도 실행 | VGA로 예상 문자열, Serial 사용 가능 시 byte 출력; Serial 실패 시 준비된 VGA fallback 및 정상 진단 경로 유지 | 계획 |
| T10-g | 200Hz로 PIT 설정한 실제 QEMU timer; 시험용 virtual-time/IRQ counter를 사용해 nominal 5ms 주기를 관찰 | 명목 200Hz와 일치하는 주기; 예: 1초 virtual-time에서 약 200회(경계 1 tick 오차를 고려한 검증 예시). 측정 기준·허용 오차는 통합 fixture에서 명시 | 계획 |

실제 QEMU 통합 fixture에서는 디버그 counter 또는 이벤트 trace를 별도로 제공하여 조건을 판정한다. 정확한 timeout, 키 주입 fixture 및 trace 수집은 통합 테스트 구현 시 확정하며, 위 표의 예시 횟수는 검증 입력이지 Scheduler/PIT의 새 제품 정책이 아니다. Host 모의 포트 검증 및 legacy smoke만으로 T10-c~f에 PASS를 부여하지 않는다.

### 5.11 HAL-T11 — 선점, IRQ token 및 EOI 안전 지점 (계획)

**목적:** HAL과 Scheduler/Interrupt/Lock Manager의 책임 경계를 실제 실행 문맥에서 검증한다. IRQ 전달과 EOI, 선점 여부 결정, blocking token의 소유권, IRET으로의 복귀가 서로 충돌하지 않아야 한다. 테스트용 task A/B, timer IRQ, trace buffer 및 stack/IRQ 상태 관측 장치가 구축된 통합 kernel이 필요하다.

| 하위 ID | 사전 조건·자극 | 기대 이벤트/상태 및 실패 조건 |
|---|---|---|
| T11-a 정상 선점 | A RUNNING, B RUNNABLE, IF=1, 선점 허용 및 resched 요청 발생이 보장된 fixture; 실제 IRQ0 발생 | IRQ entry → tick/update/resched 요청 → 정상 EOI → L2 safe-point 검사 → A→B switch; EOI 누락·중복, EOI 이전 switch 및 IRQ depth 비정상은 FAIL |
| T11-b 선점 제한 | A preempt_count=1, IF=1; IRQ0로 resched 요청; 이후 A가 preempt_count를 0으로 되돌림 | IRQ handler와 EOI는 정상 수행되지만 제한 중 task switch 없음; resched_pending 유지; 제한 해제 후 계약된 안전 지점에서만 전환 |
| T11-c blocking token | A가 IF=1에서 IRQ token=1을 획득하여 blocking handshake; Lock 대기 등록 및 BLOCKED 전이; B 실행, A wake/reacquire/resume | A token은 A kernel stack/실행 문맥에만 보존; B가 A token을 복원하지 않음; A 재개 경로에서 소유된 token 정확히 1회 소비, 이전 IF 복원 |
| T11-d 중첩/IRET | IF=1인 A에서 IRQ 진입; IRQ handler 내부 save/restore scope 수행; handler 종료 후 IRET | IRQ gate에서 IF=0, inner token=0, inner restore 후 IF=0; frame의 IF를 IRET으로 복구(원래 IF=1); 같은 상태의 중복 restore 또는 EOI 전 IRQ 조기 허용은 FAIL |
| T11-e spurious dispatch | IRQ7/15 spurious fixture; Interrupt Manager dispatch에 전달 | 일반 handler 호출 0회; fake IRQ7 EOI 0회, fake IRQ15 master EOI 1회·slave EOI 0회; IRQ depth 균형. 정상 handler 실행이나 일반 EOI 추가는 FAIL |
| T11-f idle/wakeup | Scheduler에 runnable task 없음, IF=0에서 대기 조건 검사; cpu_idle_wait 실행; 후속 IRQ/event로 runnable task 생성 | STI/HLT 연속 명령 경로에서 wakeup을 잃지 않고 IRQ 처리 후 작업 재개. IRQ가 도달해도 idle 상태에 고착되거나 IF 조건 위반이면 FAIL |

T11-a/b의 test trace는 event ID와 task ID를, T11-c/d는 token 획득·소비 ID(시험용 추적), owner, IF 및 IRQ depth 상태를 기록한다. T11-e의 spurious 재현 방식은 실제 L2 integration fixture에서 결정한다. Context frame, 실제 스케줄 선택 알고리즘 및 Lock handshake는 후속 DD에 따르며 시험 명세가 이를 선결정하지 않는다.

## 6. 실행 판정과 범위

- Host runner는 위 실제 case들을 컴파일하여 개별 프로세스에서 실행한다. assertion 실패 및 5초 timeout은 RED, 컴파일/link 실패는 RED_BUILD이다.
- Ring0 단일 image는 0x21(descriptor), 0x22(IRQ), 0x23(paging), 0x24(TLB), 0x25(WP), 0x26(ABI/atomic), 0x27(VGA), 0x28(byte I/O), 0x2F(unexpected exception) 중 첫 실패의 guest code를 보고한다. 전부 끝난 경우에만 guest 0x10/QEMU exit 33으로 PASS. 초기 RED에서는 목표 API 부족으로 RED_BUILD였으며, 현재는 실제 Ring0 fixture를 필수 실행한다.
- T10-c~f 및 T11 전체는 신규 L2 통합 시나리오로 아직 테스트 코드가 존재하지 않는다. T01·T09·T10의 부분 통과를 상위 요구 전체 PASS로 확대 해석하지 않는다.
- 기존 CI Run #58에서는 baseline/Bootloader/RVP4가 성공했고 Host 전체는 PASS 2, RED 7, RED_BUILD 4이며 Ring0는 RED_BUILD였다. 개발 브랜치의 non-blocking HAL 결과를 포함한 CI workflow 성공은 HAL GREEN을 의미하지 않는다.

## 7. 최초 RED 실행 기록

기준: HAL DD commit 30367982ef1f3ab0f92a2379819b8fee2f28644c의 HAL 파일을 별도 실행 작업 디렉터리에 복사하여 GCC 14.2.0 (x86_64 host)로 테스트를 실행했다.

| 그룹 | PASS | RED (실행) | RED_BUILD | 미실행/근거 |
|---|---:|---:|---:|---|
| PIC | 0 | 0 | 4 | 기존 pic.h에 목표 API/enum 부족 |
| PIT | 0 | 2 | 0 | PIT_NOT_IMPLEMENTED |
| Serial | 0 | 5 | 0 | SERIAL_NOT_IMPLEMENTED |
| VGA cursor | 1 | 0 | 0 | 기존 구현 통과 |
| Atomic load/store | 1 | 0 | 0 | 기존 구현 통과 |
| **Host 합계** | **2** | **7** | **4** | **13 cases** |

Ring0 test C 파일은 기존 목표 미충족 CPU/Port API에서 컴파일 실패(RED_BUILD). 승인된 목표 선언만 임시로 제공한 환경에서 PIC 및 Ring0 C 테스트의 컴파일 가능성을 확인했으나 해당 선언은 실제 구현이 아니며 저장소에 추가하지 않는다. NASM/QEMU가 실행 환경에 설치되어 있지 않아 Ring0 fixture assembly, image link 및 CPU 실행은 NOT RUN이다. 통합 검사 역시 NOT RUN이다.

## 8. TDD 완료 조건

1. **RED:** 현재 구현의 미충족 계약을 실행 실패 또는 목표 인터페이스 컴파일 실패로 관찰한다.
2. **GREEN:** TODO-03 구현별 대상 group을 통과시키고 나머지 group을 함께 실행하여 회귀를 방지한다.
3. **REFACTOR:** 구현 중복·의존성을 정리한 뒤 대상 테스트와 기존 baseline 회귀를 재실행한다.
4. Ring0 및 실제 통합 테스트의 성공 결과를 별도 기록한다. NOT RUN이나 mock 통과를 실제 하드웨어 검증으로 해석하지 않는다.

테스트 소스: [Host contract](../tests/hal/test_hal_host.c) · [Host runner](../tests/hal/run_host.py) · [Ring0 test kernel](../tests/hal/test_hal_ring0.c) · [Ring0 fixture](../tests/hal/ring0_fixture.asm) · [Ring0 runner](../tests/hal/run_ring0.py).


## 9. 기존 GitHub Actions와의 연동

[Portfolio checks workflow](../../../.github/workflows/portfolio-checks.yml)는 `main` 및 `toyos/**` 브랜치 push, 관련 경로의 pull request 및 수동 실행 시 동작한다.

| Job | 자동 검사 | 판정 정책 |
|---|---|---|
| ToyOS clean build and boot smoke | 기존 `make rebuild`, `make test`, legacy QEMU smoke | 항상 필수 |
| 동일 Job — TODO-02 Bootloader | `make boot-target-host`, `make boot-target-check`, `make boot-target-range-test`, `make boot-target-qemu-check` | 항상 필수 |
| ToyOS HAL TDD | `make test-hal-host`, `make test-hal-ring0` | 모든 브랜치 필수; Host wrapper 및 IRQ1 dispatch, 별도 descriptor fixture 포함 |
| RVP4 Python regression | 기존 Python 검사 | 기존 정책 유지 |

TODO-02의 host 검사는 CRC/image fixture 및 BootInfo import 검증, image check는 구조 검증, range test는 실제 Stage1로 진입한 실모드 범위 검사, qemu-check는 정상 부팅과 헤더/CRC 오류 경로 검사이다. TODO-02 구현 이후 미구현 상태 E7F를 기대하는 study smoke를 실제 성공·오류 경로 검사로 교체한다. validate_range 시험용 이미지에서는 관련 없는 EDD/CRC helper를 제외하며 운영 Stage2에는 영향을 주지 않는다.

TODO-03-5부터 모든 브랜치에서 전체 Host/Ring0 검증을 필수로 실행한다. Host aggregate는 기존 13개 case와 IRQ/Paging C wrapper 및 IRQ1 dispatch 검증을 포함한다. Ring0 aggregate는 기존 full fixture와 별도 descriptor/TSS fixture를 포함한다. 중복되는 개별 실행은 CI에서 제거하고 디버깅용 Make target은 유지한다. 정적 인터페이스 검사는 통합 헤더와 실제 CPU/Port/PIC object, 공개 선언 및 타입, private raw 심볼을 검증한다. Actions summary와 로그 artifact를 유지하며 실패 시 CI를 실패 처리한다. ATA와 미구현 L2의 Skeleton 및 T10~11 후속 통합 범위는 유지한다.

## 10. TODO-03-1a 구현 체크포인트

- `cpu_irq.asm`은 IF 저장/정규화, IF-only 복원 및 STI/CLI를 구현한다. 기존 `cpu.c`와 이름이 같은 NASM 파일은 Makefile의 object 이름 충돌을 발생시키므로 별도 이름을 사용한다.
- `cpu_irq_wrapper.c`는 C 구조체 ABI와 scalar NASM ABI 사이의 변환만 수행한다. 순수 C wrapper를 독립적으로 Host에서 시험할 수 있다. 기존 `cpu.c`의 나머지 primitive는 후속 TODO까지 유지한다.
- `cpu_irq_disable`은 실제 구현으로 이전하여 skeleton과 manifest에서 제거했다. 나머지 CPU control 헤더/스텁은 TODO-03-1b~d까지 유지한다.
- 구현 전용 Host wrapper 시험 및 기존 Host/Interface/BootInfo 검사는 통과했고, IRQ 전용 Ring0 C fixture의 32-bit 컴파일도 성공했다. 로컬 환경에 NASM/QEMU가 없어 실제 Ring0 실행은 CI gate에서 판정한다. 전체 HAL은 아직 PASS가 아니다.

## 11. TODO-03-1b 구현 체크포인트

- `cpu_paging.asm`: CR0/CR2 읽기, 사용자 구현 CR3 읽기/설정/재적재, PG/WP 설정 및 INVLPG. 기존 CR2/CR3 reload 인라인 구현을 제거했다.
- `cpu_paging_wrapper.c`: CR3 base mask와 물리/선형 주소의 scalar cdecl 경계. 이미 구현한 CPU control 후보 다섯 개는 skeleton/manifest에서 제거하고 공개 선언을 cpu.h로 통합했다.
- 로컬 Host wrapper, 기존 IRQ wrapper, baseline Host, Interface, BootInfo, 32-bit 커널 C 및 독립 Ring0 C fixture 컴파일은 통과했다. 로컬 NASM/QEMU 미설치로 실제 Ring0 판정은 CI 필수 gate에서 수행한다. 전체 HAL RED와 혼동하지 않는다.

## 12. TODO-03-1c 구현 체크포인트

- `cpu_atomic.asm`: 사용자 구현 그대로 cdecl32 exchange를 제공하며, 이전 `cpu.c`의 GCC exchange 정의를 제거한다. EAX 반환 및 EDX 주소 사용, 메모리 XCHG의 암묵적 LOCK을 이용한다.
- `atomic.h`: 기존 GCC relaxed/acquire/release load/store를 유지한다. 대상은 유효하고 자연 정렬된 일반 RAM의 32-bit word이다.
- `make test-hal-atomic-host`는 기존 T01-a를 실행한다. `make test-hal-atomic-ring0`는 기존 T01-b/c를 동일 test_atomic 함수 및 ABI fixture에서 분리 실행하며 CI 필수 gate에 포함한다. 전체 HAL-T01 및 동시성 검증 완료를 의미하지 않는다.

## 13. TODO-03-1d-1 descriptor checkpoint

- Actual NASM GDT/IDT/TR and segment reload; old C IDT definition removed.
- Independent T01-d fixture reuses the original setup and additionally checks ES/FS/GS. Run `make test-hal-descriptor-ring0 QEMU=qemu-system-i386`. CI required gate; execution result is recorded by Actions, not assumed here.
- Idle, halt, word I/O and TSS esp0 remain outside this checkpoint.
