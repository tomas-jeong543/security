# ToyOS 소프트웨어 요구사항 명세서 (SRS) v0.4

- 기준일: 2026-12-23 · 대상: BIOS/QEMU, 32-bit x86 (단일 CPU), C/NASM, WSL
- 기준 소스: `security` main의 ToyOS v0.3 리팩토링. 이 문서와 [AD v0.4](AD_v0.4.md)는 이후 개발 목표를 정의한다. 구현 완료를 주장하지 않는다.
- 결정 근거: [KD/SD/CV 및 이전 설계 대조](DECISIONS_v0.4.md). v0.3은 이력으로 보존한다.

## 1. 목적과 범위

ToyOS는 부팅부터 보호 모드, 페이징, 다중 사용자 프로그램, 동시성, 파일 시스템 및 IPC까지 OS 내부 동작을 직접 구현하고 검증하는 교육용 모듈형 모놀리식 커널이다. 개발 목표 시점은 2027년 1월 중순(계획이며 완료 보장 아님). 현재 구현은 부팅, VGA, IRQ1, 키보드 큐, 커널 Shell 및 계층 리팩토링까지다. 나머지는 목표 설계이며 구현/검증 상태를 분리한다.

### 범위 구분

| 구분 | 기능 |
|---|---|
| Must | BIOS EDD 부팅/A20/E820 검증, protected mode, IDT/PIC/PIT, selective paging, Ring 3 격리, 정적 물리 영역 및 커널/사용자 Heap, 8개 사용자 프로세스, 선점 및 안전 지점, syscall, ATA PIO, Inode/B+ Tree 파일 시스템, IPC 메시지 큐/공유 메모리, 커널 및 사용자 Shell, 경량 실행 환경, Panic/로그, 자동 및 직접 시험 |
| Could | 동적 물리 프레임 할당, fork 및 Unix식 wait, 고급 스케줄러 관측(응답/반환/이력), 사용자 파일 syscall 확대, 링크·파일 접근 권한·truncate/rename/move, 리다이렉션/히스토리. 핵심 구현 후 별도 결정/검증 |
| 제외 | SMP/APIC/TLB shootdown, 실제 하드웨어 호환 보장, Demand Paging/스왑, Journaling 및 완전한 crash recovery, 복잡한 B+ Tree redistribution/merge, Pipe/Job Control, 전체 리소스 모니터링/프로파일링, ELF loader/정식 SDK, crash dump/자동 서브시스템 복구 |

`spawn` 및 최소 특정 자식 종료 대기는 필수이며 Unix식 fork/wait와 별개다. 사용자 Shell의 조건부 실행은 SD-35에서 필수로 확정됨. Kernel Shell의 기존 명령은 유지한다.

## 2. 환경과 사용자

- 개발자: Linux/WSL, GCC i386 freestanding, NASM, GNU binutils/Make, Python/Graphviz(문서), QEMU. 빌드 산출물은 BIOS boot image, 별도 ATA FS image, 사용자 flat binary(+최소 헤더).
- 사용자: 키보드/콘솔로 Shell을 조작하고 외부 프로그램을 실행한다. User Program은 문서화된 syscall만 통해 커널 기능을 사용한다.
- 운영 환경: QEMU 단일 CPU, 32MiB RAM 기준 정적 주소 배치, E820으로 실제 가용 RAM 및 예약 범위를 확인. 부족하면 안전 정지. 디스크 FS 이미지 64MiB, 별도 BIOS boot image. 실제 물리 디스크를 대상으로 테스트하지 않는다.

## 3. 필수 기능 요구사항 및 검증 기준

기존 FR-01~09 ID는 의미를 유지하며 다중 주소 공간으로 확장한다. 신규 ID는 FR-10부터 사용한다. 검증 ID는 [별도 Test Plan 검증 목록](TEST_PLAN_v0.4.md)과 대응한다. 모든 신규 요구사항은 **설계/계획 상태**, 하드웨어 테스트는 실제 실행 기록이 필요하다.

| ID | 요구사항 (WHAT) | 수용 기준 |
|---|---|---|
| FR-01 | BIOS로부터 커널 진입, A20 및 E820 검사 | 정상 이미지 부팅; 부족/예약 중첩 RAM이면 명시적 오류, 잘못된 이미지나 읽기 실패는 정지 (TC-01/14) |
| FR-02 | 키 입력 편집, VGA 출력 및 콘솔 사용 | IRQ1, Shift/Caps, backspace, 긴 입력/스크롤; 입력 큐 초과 처리 (TC-02) |
| FR-03 | 기존 help/clear/version/echo 및 미인식 명령 | 기존 커널 Shell 회귀 (TC-02) |
| FR-04 | 필요한 페이지에만 매핑, paging 활성화 | CR3/PG 확인, 필수 영역 정상 접근, guard 미매핑 (TC-03/04) |
| FR-05 | map/unmap/remap 및 명시적 오류 | 중복/미매핑/비정렬 요청은 상태 불변 (TC-05/07) |
| FR-06 | 정적 Page Directory 9개, Page Table 32개 관리 및 명시적 빈 Table 회수 | Pool 고갈/회수, 공유 Kernel PT 참조, 동기화 후 재사용 (TC-06/08/13) |
| FR-07 | CPU Exception 분류, PF 진단 및 Double Fault 비상 경로 | 초기 kernel fault 진단 후 정지; 사용자 오류 격리; 비상 TSS/Stack 검증 (TC-09/15) |
| FR-08 | 커널/사용자 보호, 프로세스별 독립 주소 공간 | Ring 3에서 kernel/타 프로세스 private 접근 차단, code/rodata RO 및 CR0.WP 검증 (TC-10/15) |
| FR-09 | 페이지 관리 자료구조의 정렬과 물리 배치 | E820 및 linker/nm 검사; 각 PD/PT 4KiB 정렬; guard/예약영역 비중첩 (TC-03/14) |
| FR-10 | 정적 물리 사용자 영역 최대 8개 × 1MiB, eager mapping | 8개 생성 및 9번째 거절, 동일 VA의 서로 다른 PA, 영역 내 사용자 stack/heap (TC-15/16) |
| FR-11 | 커널 및 사용자 Heap | 1MiB 커널 heap, 프로세스별 heap, 16B 정렬, Segregated Free List + First Fit, 분할·병합 및 고갈 감지 (TC-17) |
| FR-12 | 독립 user binary 적재·실행·종료 | 최소 헤더 검증, argc/argv, BSS zero, Ring 3 진입, malformed/oversize 거절 (TC-15/16) |
| FR-13 | PCB/PID 및 자원 생명주기 | 정적 PCB 8개, Free List, 독립 PID, NEW/READY/RUNNING/BLOCKED/TERMINATED, 종료 후 off-stack 회수 및 종료 기록 (TC-16) |
| FR-14 | PIT와 스케줄러 | 200Hz, 우선순위 8단계, 동일 우선순위 RR(100ms/20 tick), Aging 300ms/60 tick, safe-point 선점/idle hlt (TC-18/19) |
| FR-15 | 공통 Blocking Lock 및 동시성 | Wait Queue/Sleep/Wakeup, 단순 Priority Inheritance, 락 순서/IRQ 금지 및 안전 지점 규칙 (TC-11/19) |
| FR-16 | 스케줄러 관측 | PID/상태/기본·유효 우선순위, 누적 CPU·Ready 대기 시간, context switch 횟수 (TC-18) |
| FR-17 | System Call 인터페이스 | int 0x80, EAX 번호/반환, EBX 인수 포인터, copy-in/out 및 오류 결과; 권한/범위 검증 (TC-20) |
| FR-18 | 기본 ATA 읽기/쓰기 | 분리된 64MiB FS image, Polling PIO, 섹터 범위/타임아웃/상태 오류 처리, 직렬화 (TC-21) |
| FR-19 | 디스크 파일 시스템 | 4KiB block, 최대 64 inode, inode/block bitmap, inode와 dir entry 분리, 31B 이름(종결 NUL 별도), 계층 탐색 (TC-22) |
| FR-20 | 파일별 논리→물리 블록 매핑 | B+ Tree 노드 4KiB, search/insert/split/delete, 빈 노드 반환 및 root 축소, 최소 점유율 완화 (TC-23) |
| FR-21 | 파일·디렉터리 연산 | create/open/close/read/write/delete/seek/append/stat, 디렉터리 생성·조회 및 경로 탐색; 파일별 락/공용 메타데이터 락 (TC-22/24) |
| FR-22 | 일관성 검사/제한 복구 | write-through, 정상 실패 시 가능한 rollback, 순서 보장, 재부팅 검사; 명확한 누수만 복구, 치명적 손상 시 RO/안전 중지 (TC-25) |
| FR-23 | 사용자 파일 및 콘솔 접근 | 프로세스당 FD 16개, open/close/read/write, User Shell 필수 조회/생성/삭제/콘솔/실행 서비스만 추가; 사용자 버퍼 검증 (TC-20/22/26) |
| FR-24 | Message Passing | 16개 queue, 각 16개 메시지, 최대 256B, blocking 및 실패 반환 모드, 대기자 깨우기 및 삭제 오류 (TC-27) |
| FR-25 | Shared Memory | 정적 256KiB frame pool; 여러 프로세스에 동일 프레임 매핑, 참조 관리, destroy-request 및 최종 detach 이후 회수 (TC-28) |
| FR-26 | Kernel Shell + Ring 3 User Shell | 디버깅 Shell 유지; 독립 User Shell, args/quotes/options, foreground/background, `;`, `&&`, `||`, 입력 최대 256B/인수 16개 (TC-26) |
| FR-27 | Foreground 콘솔 소유권 | foreground PID에만 입력 제공; 종료/오류 시 Shell 복원, background read 제한 (TC-26) |
| FR-28 | 공통 오류/로그 | 모듈 enum, kernel_panic, DEBUG/INFO/WARN/ERROR, VGA/Serial; 사용자 오류는 해당 process 종료 및 회수 (TC-09/29) |
| FR-29 | 사용자용 경량 개발 환경 | 공통 Make/linker, syscall wrapper, printf 일부, strlen/memcpy/malloc/free, 최소 실행 헤더 및 argc/argv (TC-16/20/26) |
| FR-30 | 검증 환경 | 모듈 단위/통합/회귀/기본 동시성 자동시험, make test 및 GitHub Actions 빌드/주요 unit test; 중요한 기능은 직접 확인 (TC-30) |

## 4. 비기능 요구사항

| ID | 요구사항 | 수용 기준 |
|---|---|---|
| NFR-01 | PDE/PTE/Pool/Metadata 일관성 | map/unmap/remap 및 공유 참조 수 교차검증 (TC-05~08/13) |
| NFR-02 | 경쟁/재사용 stale 참조 차단 | 락 순서, CR3 reload, generation/PID 확인, 자원 회수 (TC-11/13/16) |
| NFR-03 | IRQ/예외에서 blocking 금지, interrupt state 보존 | IRQ가 대기하지 않으며 lock-held/safe-point 규약 위반 진단 (TC-09/11/19) |
| NFR-04 | 정확한 실패 결과, 변경/회수 규약 | 고갈, 잘못된 주소, 디스크 오류, 잘못된 객체 ID 실패 일관성 (TC-07/17/20/21/27/28) |
| NFR-05 | 5계층 인접 공개 API, 동일 계층 DAG | include/call 그래프 검사; 부팅 조립·하드웨어 진입 경계 명시 (TC-12) |
| NFR-06 | 사용자 혼자 다른 private mapping/자원을 손상시키지 않음 | user copy 범위/권한, invalid PID/FD, 종료 후 자원 수 검증 (TC-10/15/16/20) |
| NFR-07 | bounded 자원, 실패 시 안전 | 32MiB RAM 및 정적 pool 제한, 고갈 시 무변경/정리 (TC-06/14/16/17/22/27/28) |
| NFR-08 | 동시성·진행성 | 동일 파일/Queue/Heap 경합, Aging 및 제한적 상속 확인; 연쇄 상속/일반 교착 탐지는 보장하지 않음 (TC-19/24/27) |
| NFR-09 | 디스크 안전/일관성 | 전송 완료/오류 확인, 이미지 범위 보호, crash 시 완전 복구 보장 없음 (TC-21/25) |
| NFR-10 | 재현성/유지보수성 | 깨끗한 빌드, 문서/API/시험 추적, 테스트 결과를 설계 상태와 분리 (TC-12/30) |

## 5. 주요 Use Case

### 5.1 시스템 경계 및 Actor

Use Case는 **Actor가 ToyOS 서비스를 이용하여 달성하는 목표와 관찰 가능한 결과**를 명세한다. Bootloader의 A20 처리, 페이지 매핑, System Call 권한 전환 같은 내부 메커니즘을 별도의 사용자 목표로 취급하지 않는다. 이러한 기술적 기능은 §3~4의 FR/NFR 및 AD의 내부 설계 시나리오로 추적한다.

이 그림에서 시스템 경계는 ToyOS가 제공하는 실행 환경, Shell, Runtime 및 커널 서비스다. 독립적으로 작성된 User Program은 ToyOS에서 실행되더라도 서비스를 요청하는 외부 클라이언트 Actor로 구분한다. 개발자/운영자와 콘솔 사용자는 역할 구분이며 동일한 사람이 둘 다 맡을 수 있다.

| Actor | 역할 |
|---|---|
| 개발자/운영자 | 시스템 부팅, 상태 확인, 디버깅 및 장애 대응 |
| 콘솔 사용자 | 프로그램 실행, 파일 작업, Shell 명령 및 프로세스 상태 조회 |
| 독립 User Program | 커널이 제공하는 파일, 프로세스 간 통신 및 데이터 공유 서비스를 사용 |

![Use case](uml/v0.4/01_use_case.svg)

### 5.2 실행 환경 Use Case

| UC / 목표 | Actor / 전제 | 정상 흐름 및 결과 | 예외 / 대체 흐름 | 관련 요구사항 |
|---|---|---|---|---|
| UC-01: 커널 상태 점검 및 진단 | 개발자/운영자; Kernel Shell 진입 | 진단·기존 명령 입력 → 결과 확인 | 미인식 명령, 오류 로그 확인 | FR-02/03/28 |
| UC-02: 시스템 시작 및 재시작 | 개발자/운영자; 부팅 이미지 | QEMU에서 시작 → 사용 가능한 Shell 진입, 데이터 디스크 확인; 재부팅 후 저장 데이터 이용 | 부팅 실패 안전 정지, 손상 디스크 RO 또는 mount 거부 | FR-01/04/07/09/22 |
| UC-05: 독립 프로그램 실행 및 종료 | 콘솔 사용자; 실행 가능한 바이너리 | 프로그램과 인수 선택 → 실행 → foreground 종료 결과 및 Shell 복귀, 또는 background 실행 | 잘못된 바이너리, 자원 부족, 실행 중 오류 결과 | FR-12~16/26/27/29 |
| UC-06: 파일과 디렉터리 사용 | 콘솔 사용자/독립 User Program; FS 사용 가능 | 경로 지정 → 허용된 생성·조회·읽기·쓰기·삭제 등을 요청 → 결과 확인 | 없는 경로, 잘못된 FD, 공간 부족, 디스크 오류 | FR-18~23 |
| UC-07: 다른 프로그램과 메시지 교환 | 독립 User Program; 통신 상대 존재 | 공유된 Queue 식별자로 메시지 전송/수신 → 상대 프로그램이 데이터 수신 | Queue 가득 참/비어 있음, 대기 또는 오류, Queue 삭제 통지 | FR-15/17/24 |
| UC-08: 다른 프로그램과 데이터 공유 | 독립 User Program; 공유 객체 식별자 | 공유 영역 생성 또는 연결 → 데이터를 읽고 갱신 → 사용 종료 및 연결 해제 | 공간 부족, 잘못된 ID, 삭제 요청 이후 신규 연결 거절 | FR-05/06/17/25 |
| UC-11: 복합 명령 실행 | 콘솔 사용자; User Shell 진입 | 인수·따옴표·옵션 및 순차/조건부 명령 입력 → 각 명령이 조건에 따라 실행 | 구문 오류, 실행 실패, foreground 입력 소유권 복원 | FR-02/26/27 |
| UC-12: 실행 현황 확인 | 콘솔 사용자/개발자; 실행 환경 사용 가능 | 프로세스 목록, 상태, 우선순위, CPU/대기 시간 및 전환 횟수를 조회 | 조회 가능한 프로세스가 없으면 빈 결과 또는 명시적 오류 | FR-13/14/16 |

다양한 사용자 목표가 동일한 내부 기능에 의존할 수 있다. 위 관련 요구사항은 대표 추적이며 모든 FR을 Use Case로 일대일 변환할 필요는 없다. 파일 API의 세부 제공 범위와 선택 기능은 §1, FR-21/23 및 AD에 따른다.

### 5.3 개발·검증 시나리오 및 기존 UC 추적

DS-01 (개발·검증): 개발자가 빌드, 자동/수동 시험, 로그 분석 및 재현 결과 기록을 수행한다. 이는 개발 환경에서의 작업이므로 런타임 Use Case Diagram에서는 제외한다. FR-28/30, NFR-10, TC-01/29/30을 통해 검증하며 재부팅/복구라는 런타임 목표는 UC-02에서 유지한다.

기존 UC 번호는 유지하여 추적 가능하게 하고, 새 UC-11/12만 추가한다. 숫자가 비어 있는 항목은 요구사항의 삭제가 아니라 다음과 같이 추상화 수준을 재분류한 것이다.

| 이전 UC | 이동/연결 | 유지한 기능/검증 |
|---|---|---|
| UC-03: map/unmap/remap | AD §7.3 IS-01 | FR-04~06/08~10, TC-03~08/13 |
| UC-04: syscall/protection | AD §7.3 IS-02 | FR-07/08/17, TC-09/10/15/20 |
| UC-09: heap allocate/free | AD §7.3 IS-03 | FR-11, TC-17 |
| UC-10: build/test/recover | DS-01 및 UC-02 | FR-22/28/30, TC-25/29/30 |

## 6. 제한과 승인 경계

- 범위 숫자는 최신 SD/CV가 우선. 32MiB는 기준 RAM 크기, 실측 E820 검증 필수. 프로세스당 1MiB는 코드/데이터/heap/user stack 합계이며 공유 window는 별도 정적 pool.
- B+ Tree는 삭제 시 최소 점유율을 보장하지 않는 변형이며 일반 B+ Tree와 동일하다고 주장하지 않는다. 제한 복구는 crash atomicity를 보장하지 않는다.
- 새 설계 기본값과 아직 리뷰 가능한 ABI/주소 배치/헤더 포맷은 AD에서 구분한다. 기존 소스에는 아직 새 기능이 구현되지 않았다.
