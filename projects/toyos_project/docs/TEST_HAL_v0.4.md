# ToyOS v0.4 — HAL 테스트 설계 및 RED 기준

**대상 설계:** [HAL 상세 설계서](DD_HAL_v0.4.md)  
**대상 구현:** TODO-03 / L1 HAL  
**기준 개정:** 2026-12-29  
**상태:** 테스트 우선 작성(RED), HAL 구현 및 QEMU 실행 검증 전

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

기존 PIT/Serial의 fail-closed skeleton은 실제 구현이 존재하지 않을 때만 시험 대상으로 링크된다. 실제 소스가 생성되면 자동으로 실제 소스를 선택한다. PIC/CPU 목표 헤더가 없거나 함수 타입이 불일치하는 경우는 RED_BUILD이다. 실제 함수 동작을 실행하지 않은 컴파일 오류는 동작 검증 성공으로 간주하지 않는다.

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

### 4.1 Host case 명세

| DD 추적 | Case | 주요 자극 | 기대 결과 |
|---|---|---|---|
| HAL-T04 | PIC-init | PIC 초기화 | ICW1~4 정확한 순서, 최종 IMR 0xFFFF, IF 보존 |
| HAL-T04 | PIC-mask | IRQ1, IRQ10, IRQ15 허용·차단, 반복 mask | 다른 bit 보존, cascade 유지, 마지막 slave 차단 시 master IRQ2 차단, IF 0/1 복원 |
| HAL-T05 | PIC-invalid | IRQ2, IRQ16, IRQ255, NULL | INVALID_ARG, port I/O·출력 인자·IF state 불변 |
| HAL-T06 | PIC-IRQ | IRQ0, 실제/가짜 IRQ7 및 IRQ15 | ISR 선택 0x0B/복원 0x0A, EOI 없음/master only/slave→master |
| HAL-T07 | PIT-valid | 200Hz, divisor=2 | 200Hz 0x34/0x4D/0x17 및 divisor=2 low/high 출력 |
| HAL-T07 | PIT-invalid | 0, 1, 18, 1193182, UINT32_MAX Hz | INVALID_ARG, port 접근 없음 |
| HAL-T08 | UART-unready | 초기화 없이 전송 | UNAVAILABLE, I/O 없음 |
| HAL-T08 | UART-init | scratch 성공 | scratch 복원, DLAB/DLL/DLM/IER/FCR/MCR 순서 |
| HAL-T08 | UART-bad | scratch read 실패 | UNAVAILABLE, 설정하지 않음, 후속 전송 불가 |
| HAL-T08 | UART-ready | THRE 첫 검사 및 100000번째 검사 준비 | byte 1회 전달, 정확한 검사/IRQ 복원 횟수 |
| HAL-T08 | UART-timeout | THRE 계속 미준비, 진입 IF=0/1 | 100000회 제한, THR write 없음, IF 복원 |
| HAL-T09 | VGA-cursor | index 0 및 1999 | cursor 4번 port write와 위치 값 일치 |
| HAL-T01 (부분) | atomic-load-store | release store, relaxed/acquire load | 관찰값 일치; 실제 메모리 순서 검증은 별도 |

PIC 초기화 및 UART 설정 trace는 DD에 명시된 구현 기본값을 기준으로 한다. 선택 구현인 legacy I/O delay port 0x80은 장치 제어 trace에서 제외한다. PIC 및 UART의 짧은 IF 보호는 실제 특권 명령 대신 host 상태 모델로 검증하며, 특권 명령 자체는 Ring0에서 검증한다.

## 5. Ring0 fixture 및 판정

| Guest code | DD 추적 | 검사 내용 |
|---|---|---|
| 0x21 | CPU descriptor / HAL-T01 일부 | GDTR/IDTR, CS/DS/SS, TR에 적용된 값 |
| 0x22 | HAL-T02 | IF 0/1 및 LIFO 중첩 토큰의 실제 EFLAGS 복원 |
| 0x23 | HAL-T03 | CR3 physical address, CR0 PG/WP 및 기존 bit 보존 |
| 0x24 | HAL-T03 | 페이지 재매핑 후 INVLPG 및 CR3 reload 결과 |
| 0x25 | HAL-T03 | supervisor RO 쓰기의 #PF error code/CR2, 원본 값 보존 |
| 0x26 | HAL-T01 일부 | 실제 atomic exchange 값·EBX/ESI/EDI/EBP 보존, load/store 값 |
| 0x27 | HAL-T09 일부 | index 0/1999에 대한 VGA 셀 및 MMIO 관찰값 |
| 0x28 | HAL-T01 일부 | COM1 scratch byte port I/O round trip |
| 0x2F | 예외 실패 | 예상치 못한 CPU exception |
| 0x10 | 전체 fixture 성공 | QEMU process exit 33 |

Ring0 fixture는 test-owned GDT, IDT, normal/DF TSS, identity page table과 별도 VA 0x400000 alias를 준비한다. #PF fixture는 의도한 쓰기 명령의 fault만 허용하고 다음 명령으로 복귀한다. 테스트용 자료구조는 운영용 Descriptor Manager의 구현이 아니며 Scheduler/Lock/Timer 초기화도 대체하지 않는다. inw/outw는 목표 헤더의 함수 타입을 compile-time 검사한다. 실제 16-bit device I/O, 모든 CPU routine의 ABI, idle/halt 및 실제 메모리 순서는 이 fixture에서 완전하게 검증되지 않으므로 별도 target/integration 시험이 필요하다.

## 6. 통합 검증: 선행 구현 필요

| DD 추적 | 실행 시나리오 | 기대 결과 | 현재 상태 |
|---|---|---|---|
| HAL-T09 | 기존 Console/shell 출력 및 스크롤 | 기존 기능 회귀 없음 | NOT RUN |
| HAL-T10 | 부팅 후 실제 IRQ0/IRQ1, timer tick, VGA 및 serial | 정상 IRQ 및 필수 상태 준비 후 활성화 | NOT RUN |
| HAL-T11 | Timer IRQ 발생 / Lock blocking / context switch | 정상 EOI 이후 전환, token 정확히 1회 소비, IRET 중복 복원 없음 | NOT RUN |

이 항목은 L2 컴포넌트의 실제 구현과 통합 kernel에 의존하며 host 모의 동작으로 PASS 처리하지 않는다.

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
| ToyOS HAL TDD | 기존 VGA/atomic 회귀, `make test-hal-host`, `make test-hal-ring0` | VGA/atomic 필수; 개발 브랜치에서는 전체 HAL RED를 경고로 기록, main 및 main 대상 PR은 필수 |
| RVP4 Python regression | 기존 Python 검사 | 기존 정책 유지 |

TODO-02의 host 검사는 CRC/image fixture 및 BootInfo import 검증, image check는 구조 검증, range test는 실제 Stage1로 진입한 실모드 범위 검사, qemu-check는 정상 부팅과 헤더/CRC 오류 경로 검사이다. TODO-02 구현 이후 미구현 상태 E7F를 기대하는 study smoke를 실제 성공·오류 경로 검사로 교체한다. validate_range 시험용 이미지에서는 관련 없는 EDD/CRC helper를 제외하며 운영 Stage2에는 영향을 주지 않는다.

개발 브랜치에서는 초기 RED가 기존 회귀 검사를 막지 않도록 HAL host/Ring0 step의 실패를 명시적으로 경고로 기록한다. Actions step summary와 `toyos-hal-test-logs` artifact에 실제 결과를 보존한다. 저장소 변수 `TOYOS_HAL_STRICT=true`를 설정하거나 main 또는 main 대상 PR에서 실행하면 HAL RED도 CI 실패로 처리한다. 각 테스트는 원래의 nonzero 종료값을 유지한다. CI 성공 표시만으로 HAL GREEN을 주장하지 않는다.
