# ToyOS v0.4 — Interrupt / Exception 검증 항목

상태: TDD Host/ABI 및 Ring0 fixture 구축 · 구현 전 RED · 통합 의존 케이스 미완료.  
참조: [상세 설계](DD_INTERRUPT_v0.4.md) · [SRS](SRS_v0.4.md) · [Test Plan](TEST_PLAN_v0.4.md)

## 세부 검증 항목

본 표는 상세 설계 계약에 대응하는 검증 목표이며 실행 결과가 아니다. 시스템 TC 번호는 [Test Plan](TEST_PLAN_v0.4.md)을 유지한다. IE-T는 세부 시험 식별자 초안이다.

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

시험 설계 규약: 각 세부 케이스는 정상/경계/실패 입력, expected enum/output/order와 Mock port trace, QEMU isolated image 성공/실패 marker 및 timeout을 정의한다. Interrupt / Exception 단독 검증에서는 Host와 실제 Ring0 실행을 요구하고 이전 HAL 필수 게이트를 유지한다. 후속 의존 케이스는 DEFERRED로 구분하며 PASS로 오인하지 않는다. CI 연동 및 실행 명령은 아래 실행 환경 절을 참조한다.


## 실행 환경 및 케이스 (TODO-04 TDD)

기존 SRS/ DD 추적표의 ID를 유지하고 하위 실행 케이스를 추가한다. 테스트는 실제 L2 소스(미구현 시 skeleton)를 링크하며, Host에서는 L1과 키보드의 장치 동작만 대체한다. 초기화 상태가 선행되는 케이스는 실패 시 그 단계에서 종료한다. 따라서 선행 모듈 RED는 후속 기능 자체의 실패라는 증거가 아니다.

| 케이스 | 입력 및 합격 기준 | 추적 |
|---|---|---|
| desc-invalid | binding 전 NOT_READY, 정렬 오류/스택 중첩 INVALID_ARG, HAL 적용 0회 | IE-T01 |
| desc-layout | GDT 5개 고정 entry의 40B 완전 비교, TSS limit/base/access 및 초기 필드, GDTR55, GST 순서, PD invalid→불변, valid→갱신, 중복 init 거절 | IE-T01 |
| ctrl-order | 초기화 전 early/devices/start 모두 NOT_READY, IF=0, IMR=FFFF | IE-T02 |
| ctrl-gates | 32 exception gates, DF task gate, 나머지 absent, syscall 0 거절/유효 주소 DPL3, IRQ 16개, start 전 FFFF/IF0 → FFFC/IF1 | IE-T02 |
| irq0/irq1 | accept→타이머/키보드→EOI, tick 또는 handler 정확히 1회, IF=0 | IE-T04 |
| unregistered | IRQ3 실제 요청: mask→로그→EOI, mask 설정 | IE-T05 |
| spurious7/spurious15 | HAL accept=false 이후 handler/추가 EOI 0 | IE-T04, HAL-T |
| nested | IRQ1에서 IF=1 확인, IRQ0 모의 중첩, EOI0→EOI1, 복귀 IF=0, tick1 | IE-T06 |
| irq2/accept-error | cascade 또는 실패 enum → halt, 정상 handler/EOI 0 | IE-T05 |
| timer/timer-fail | 초기 0, PIT200, 100회 tick, IF 보존, 중복 초기화/설정 실패 후 재시도 | IE-T07 |
| timer-rollover | high3/lowFFFFFFFF→4:0, 읽기 중 IRQ wrap 및 재시도, 연속 불일치 인위 유도 후 fallback 1회, IF 복원 | IE-T07 |
| log/log-fail | NULL 무출력, UART 성공/timeout, 200B 입력→160B, VGA 1840~1999/0x4F, IF 보존 | IE-T10 |
| panic | UART timeout, 699B reason, 512B 이내 출력 후 IF0 halt | IE-T10 |
| fault/fault-ud | #PF CR2 0xDEAD0000 먼저 읽고 1회 halt, #UD CR2 미접근 | IE-T08 |
| ring0 | 실제 SGDT/STR/CS/DS 및 TSS busy, SIDT/DF gate, 실제 UD2/#GP 오류 코드와 EAX canary 및 복귀, PIT IRQ0 4회 이상과 tick 일치 | IE-T01/02/03/07 |
| abi | C 32-bit offset 전수/size68, entry table48, 공개 시그니처 및 legacy 헤더 동시 포함 | IE-T03/11 |

실행 명령(프로젝트 루트):

```sh
make test-interrupt-abi
make test-interrupt-host
python3 tests/interrupt/run_host.py timer timer-rollover
make test-interrupt-ring0 QEMU=qemu-system-i386
# 기존 필수 회귀
make test
make test-hal-host
make test-hal-ring0 QEMU=qemu-system-i386
```

Host는 개별 프로세스 제한 3초; Ring0는 20초 및 isa-debug-exit: 0x10→33만 PASS, 0x30~0x3E는 실패 단계, timeout은 RED. 도구 부재/빌드 실패는 실행 RED와 구별한다. CI는 Portfolio checks의 별도 Interrupt job으로 독립 실행하며, 기존 Boot/HAL/RVP4 job을 유지한다. 미구현에 따른 RED도 해당 job을 실패 처리한다. 테스트 빌드 산출물은 build/boot-target/interrupt-test에 격리한다.

### 구현 시 연결해야 할 테스트 계약 및 제한

- `frame.h`는 공통 68B C ABI, `entry.h`는 ASM 진입표(0~47)와 DF 진입 함수의 연결명이다. NASM offset 일치는 실제 stub 구현 후 Ring0으로 검증한다. Host에는 이 두 ASM 심볼의 주소 stand-in만 존재한다.
- `descriptors_is_ready()`는 EARLY_READY 전제 검증에 필요한 읽기 전용 질의이다. skeleton은 false; 실제 manager가 적용 후에만 true 반환한다. INT-CTRL의 graph에 Descriptor/Log 의존성을 추가했다. legacy IRQ1/TDD는 당장 제거하지 않고 실제 이행 시 기존 경로를 통합한다.
- 타이머 rollover/fallback은 `tests/interrupt/test_hooks.h`를 참조하여 `TOYOS_INTERRUPT_TEST`가 정의된 빌드에서만 seed 함수와 reader hook을 제공한다. 배포 빌드에서는 심볼·호출 모두 없어야 한다.
- DF 스택 주소 0x3F0000은 QEMU 시험 전용이며 생산 linker 확정값 아님. 실제 guard/PD 배치는 Paging 통합(IE-T09)에서 확정한다.
- 현재 VGA HAL은 void 반환이라 물리 출력 실패를 반환값으로 주입할 수 없다. UART timeout 및 VGA 호출 범위만 현재 시험 가능하다. 실제 VGA 오류 및 panic 재진입, FaultRecord 내부 값 복사/선택 tail의 guard 검증, IRQ1 실제 하드웨어 중첩, #PF 실제 Paging fault, Scheduler/Ring3 복귀는 후속 케이스로 남는다. PF 주소를 이미 보존한 FaultRecord에서 panic으로 전달하는 인터페이스는 구현 전에 방향을 확정해야 한다(역방향 Log→Fault 의존을 추가하지 않는다).
- 현재 시험은 프로덕션 초기화와 실제 IRQ entry가 구현되기 전이므로 Host RED와 Ring0 RED를 정상 구현 성공으로 해석하지 않는다.

### 기준 실행(2026-12-31, 로컬)

- ABI PASS; Host 0/20 PASS (20 RED, skeleton의 -127 / trap 및 선행 실패).
- C manifest 44 objects, 278 symbols, 중복 없음; 제안 호출 DAG 49 nodes, header layer PASS.
- TODO-01 22 checks, Keyboard/Console/Shell, HAL Host, types/lifetime PASS.
- Ring0 C fixture 컴파일 PASS; 현재 환경 NASM/QEMU 미설치로 실행 NOT RUN. 전체 ASM manifest/부트 이미지 회귀는 CI 실행 결과로 별도 확인한다.
