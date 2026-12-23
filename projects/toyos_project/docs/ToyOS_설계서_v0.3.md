# ToyOS 소프트웨어 요구사항 및 설계서 v0.3

- 갱신: 2026-12-23 (Shell 입력 편집 보완) | 32-bit x86, BIOS/QEMU, C/NASM
- 기준: v0.2 및 AD-01~06, RD-01~07, CR-01~09 최종 결정. PG·DD 결정은 최신 CR과 충돌하지 않는 범위에서 유지한다.
- 이 문서는 현재 유효한 기술 설계의 기준이다. 이전 DOCX 워크북과 v0.2는 요구사항 및 결정 이력으로 보존한다. 설계 확정, 코드 구현, 검증 완료는 서로 다른 상태다.

## 1. 범위 및 기준 소스

| 영역 | 상태 |
|---|---|
| BIOS/Bootloader, Protected Mode, Kernel Entry, VGA, IRQ1, Keyboard Queue, Shell | 기존 기능, 계층 리팩토링 대상 |
| Paging, Page Table Manager, Lock Manager, Exception Dispatcher 및 Page Fault Handler | 설계 확정, 미구현 |
| Ring 3 단일 프로그램, 시스템 콜, 사용자 fault 격리 | 후속 목표 |
| PIT, 스케줄링, 파일 시스템 | 후속 개발; PIT, 다중 작업 및 파일 시스템은 필수 목표 |
| 동적 물리 메모리 할당, ATA | 후속 선택 기능 |

원격 main 기준 커밋: `f78e7508c111da9c94c5d3c7eb0de92a3c4d684c`. 원격 소스와 프로젝트 첨부 Makefile은 16KiB/32섹터였으며, 사용자 WSL에서는 40KiB/80섹터로 변경했다고 확인했다. WSL 파일 자체는 직접 읽을 수 없으므로 이 작업 브랜치는 확인된 원격 소스에 합의된 80섹터, A20, BSS 및 링커 정렬을 복원한 재구성본이다. 개인 로컬 변경분을 덮어쓰지 않는다. 현재 작업 브랜치의 목표 이미지 크기는 73728B(72KiB)다.

## 2. 요구사항 (WHAT)

| ID | 요구사항 | 검증 |
|---|---|---|
| FR-01 | BIOS로부터 커널에 진입해야 한다. | TC-01 |
| FR-02 | 키 입력에 따른 편집 및 화면 출력이 동작해야 한다. | TC-02 |
| FR-03 | help, clear, version, echo, 미인식 명령을 처리해야 한다. | TC-02 |
| FR-04 | 필수 영역에 한해 매핑하고 Paging을 활성화해야 한다. | TC-03/04 |
| FR-05 | map/unmap/remap 결과와 실패 사유를 구분해야 한다. | TC-05/07/08 |
| FR-06 | 유한한 Page Table Pool에서 테이블을 할당·명시적으로 반환해야 한다. | TC-06/08 |
| FR-07 | CPU 예외를 공통 경로로 분류하고 Page Fault 진단을 출력해야 한다. | TC-09 |
| FR-08 | 권한이 없는 커널 메모리 접근을 차단해야 한다. | TC-10 |
| FR-09 | 페이지 구조가 정렬 및 주소 배치 규약을 지켜야 한다. | TC-03 |
| NFR-01 | PDE/PTE/Pool/Metadata가 일관성을 유지해야 한다. | TC-05~08 |
| NFR-02 | 같은 테이블에 대한 경쟁 및 재사용 중 stale 참조를 방지해야 한다. | TC-11/13 |
| NFR-03 | IRQ·예외에서 Paging Lock 대기로 인한 교착이 없어야 한다. | TC-09/11 |
| NFR-04 | 기능 책임과 실패 반환 규약이 명확해야 한다. | TC-05~08/12 |
| NFR-05 | 허용된 계층 및 동일 계층 비순환 의존성을 유지해야 한다. | TC-12 |

후속 요구사항: Ring 3 실행/시스템 콜, PIT 및 task 관리, 파일 CRUD. 세부 인수·정책·수용 기준은 각 단계에서 정의한다. 이 문서의 FR/TC ID는 v0.2 설계서의 ID를 유지하며 기존 워크북의 별도 TC 번호와 혼용하지 않는다.

## 3. 시스템 모델링

| 이벤트 | 동작 |
|---|---|
| 부팅 | BIOS → Bootloader → Kernel Entry → Kernel Main |
| 키 입력 | IRQ1 → Interrupt Stub → IRQ Dispatcher → Keyboard Queue; Dispatcher가 PIC EOI 처리 |
| 명령 처리 | Kernel Main이 Keyboard Queue 이벤트를 poll → Shell → Console → VGA HAL |
| Paging 초기화 | Kernel Main → Paging Facade → Page Table Manager → CPU HAL; 예외 환경 준비 후 IRQ 활성화 |
| 페이지 변경 | Paging → Page Table Manager → 공통 Lock Manager·CPU HAL; 직접 Metadata 갱신 |
| CPU 예외 | Exception Stub → Dispatcher → Page Fault Handler → CR2 조회·Console 출력·fatal 정지 |

UC-01 Shell 명령(FR-02/03), UC-02 커널 초기화(FR-01/04/09), UC-03 페이지 관리(FR-05/06), UC-04 보호 위반(FR-07/08). L5→L4 시스템 콜은 후속 단계다.

## 4. 아키텍처 (HOW)

Layered Modular Monolithic, 5계층, 기능 영역별 Facade. 상위 계층은 바로 아래 계층의 공개 인터페이스만 사용한다. 같은 계층의 직접 호출은 허용하되 순환 의존성은 금지한다. 모듈 계층은 논리적 책임 구분이며 Ring 번호와 동일하지 않다. BIOS/Bootloader/Kernel Entry는 정상 런타임 의존성에서 제외되는 부팅 제어 인계 경계다. IRQ/예외의 하드웨어 진입도 의존성의 상향 API 호출이 아니다.

| 계층 | 모듈 | 책임 |
|---|---|---|
| L5 User Space | User Program, 향후 사용자 Shell | Ring 3 실행 |
| L4 System Call Interface | Syscall Entry/Interface | 검증 후 커널 서비스 호출 |
| L3 Kernel Services | Kernel Main, 초기 Shell, File System | 서비스 정책·초기화·이벤트 조율 |
| L2 Kernel Core | Paging Facade, Page Table Manager, Lock Manager, Interrupt Stub/IDT, IRQ/Exception Dispatcher, Page Fault Handler, Scheduler Core, Keyboard Queue, Console | 커널 메커니즘·자원 관리 |
| L1 HAL | CPU Control, Atomic/IRQ, PIC, Port I/O, VGA HW, 향후 PIT HW | 하드웨어 직접 접근 및 원자 연산 |

Page Table Manager(PTM)는 Directory/PDE/PTE, 정적 Pool, Metadata, Paging Lock 객체의 소유자다. Paging은 외부 Facade이며 PTM 내부 상태에 직접 접근하지 않는다. Lock Manager는 공통 락 연산을 제공하되 Paging 전용 락 객체를 소유하지 않는다. Scheduler Core는 HAL Atomic/IRQ 사용이 가능하다. 후속 blocking lock에서 Lock Manager → Scheduler 의존성을 고려하되 Scheduler가 Lock Manager를 재호출하여 순환하지 않도록 한다. 현재는 구현하지 않는다.

Keyboard Queue는 Shell을 호출하지 않는다. Kernel Main이 L2 입력 이벤트를 받아 같은 계층 Shell에 전달한다. Shell은 입력 버퍼의 길이와 편집 커서 위치를 별도로 관리하며 방향키·삽입·Backspace를 처리한다. 편집 커서는 0~입력 길이 범위로 제한한다. Console은 행 경계를 포함한 화면 좌표 및 출력 정책을, VGA HAL은 화면 메모리와 포트 접근을 담당한다. IRQ Dispatcher는 IRQ1 처리 후 PIC HAL에 EOI를 요청한다.

## 5. 통합 결정

중복 결정을 별도 규칙으로 반복하지 않는다. 표는 현재 설계 규범이고 괄호 안은 출처·대체 관계다.

| 통합 ID | 유효 결정 | 기존 결정 대응 |
|---|---|---|
| A-01 | 5계층 모듈형 모놀리식, 인접 계층 의존, 같은 계층 비순환, Facade, 순차 구현 | AD-01~04, RD-01/02, CR-01/02 |
| A-02 | Paging과 PTM 분리; PTM이 Directory/PDE/PTE/Pool/Metadata/락 소유 | AD-05/06, DD-01 수정, RD-05, CR-06-1 |
| A-03 | HAL CPU/Atomic/IRQ 분리; Scheduler는 HAL 사용 | DD-02, CR-03 |
| A-04 | 공통 Exception Dispatcher, switch-case, 기존 예외 스택 | DD-03/04/05, CR-02/08 |
| M-01 | 링커 정적 1MiB 시작, 32개 테이블, 내부 정렬·경계 자동 산정 | PG-01/02, DD-06/07/15 |
| M-02 | Metadata 3필드, PTM에서 직접 동기 갱신, 다중 주소 공간 후속 | DD-08/09 수정, RD-06, CR-09 |
| M-03 | Supervisor RW 시작, 필수 선택 매핑; 향후 RO/WP | PG-03/04 |
| M-04 | 16KiB stack + 4KiB guard, 일반 예외 스택; 초기 fault는 출력 후 정지 | PG-05/06, DD-05, CR-08 |
| M-05 | 80섹터; BSS 명시적 초기화; RAM 전용 paging NOLOAD | PG-07 |
| M-06 | map 중복 거절, 명시적 remap 및 빈 Table 반환 | PG-08/09, RD-07 |
| S-01 | Global 1 + Region 8 + Table 32; PTE 일반 경로와 구조 경로 분리 | DD-10/12 수정, RD-03, CR-04 |
| S-02 | Blocking Lock 목표; 초기 IRQ 컨텍스트에서 Paging Lock 금지 | DD-11, RD-04, CR-03/05 |
| S-03 | PDE 인덱스 연속 128개 기준 Region | CR-06-2 |
| S-04 | 필요 시 CR3 재적재; 완료 후 Table 재사용 | PG-10 대체, CR-07 |
| I-01 | enum 기반 실패 규약 | DD-13 |
| I-02 | Kernel Main이 초기화 순서 관리, Paging 내부 초기화는 Facade/PTM | DD-14 |

폐기·통합: 16개 Pool(32로 변경), 독립 Pool/Metadata Manager(PTM 내부로 통합), 별도 동기 이벤트 인터페이스(직접 갱신), 독립 Directory Manager(AD-07 보류), 구조 변경에서도 상위 락 조기 반환(일반 PTE 변경에만 적용), INVLPG를 기본 정책으로 사용(PG-10은 CR-07로 대체). 이전 Level 배치와 Region 미정 상태도 대체한다.

## 6. Paging 상세 설계

비 PAE 32-bit, 페이지 4KiB; Directory 1024 PDE 및 Table 1024 PTE, 각 엔트리 4B. VA의 [31:22] PDE 인덱스, [21:12] PTE 인덱스, [11:0] 오프셋. Region = PDE index / 128 (0~7). 각 Region 512MiB 가상 주소 범위이며 서로 다른 물리 메모리 할당량을 의미하지 않는다.

### 6.1 Pool과 Metadata

Directory 4KiB + 32개 Table 128KiB = 최소 132KiB. 물리 프레임 할당기가 아니며 최대 32개의 4MiB 가상 구간을 표현한다. 테이블마다 4KiB 정렬; Metadata/락 및 padding은 별도 계산한다.

| 필드 | 의미 |
|---|---|
| used | 슬롯 예약/할당 여부 |
| pde_index | 해당 슬롯에 연결된 PDE 인덱스; free 상태에서는 유효하지 않음 |
| present_count | 실제 present PTE 개수(0~1024) |

불변조건: 공개된 Present PDE는 used인 유일한 슬롯을 가리킨다. present_count는 실제 PTE와 일치한다. Free 슬롯을 참조하는 Present PDE가 없어야 한다. PTM이 같은 임계 구역 안에서 PTE/PDE와 Metadata를 직접 갱신한다. map은 +1, unmap은 -1, remap은 불변. 일시 예약·회수 상태는 구조 락으로 외부 관찰을 차단하며 추가 영구 Metadata 필드는 도입하지 않는다. 빈 Table은 자동 반환하지 않는다. TLB 재적재 이후에만 재사용 가능하다.

### 6.2 Lock 규약

획득 순서 Global(G) → Region(R) → Table(T). 상위 Lock을 다시 필요로 하면 보유 중인 하위 Lock을 모두 해제하고 G부터 재시도한다. 해제한 뒤에는 PDE, slot, present 상태를 재검증한다.

| 경로 | 순서 | 범위 |
|---|---|---|
| 일반 PTE 변경 | G→R, G 반환→T, R 반환→검증/변경→TLB 필요 시 재적재→T 반환 | 기존 Table의 PTE와 해당 Metadata |
| 구조 변경 | G→R→T (slot 탐색/예약은 G 보호), 전체 구조 갱신·TLB 동기화→T→R→G 반환 | 새 PDE/Table 할당, 빈 Table 명시적 반환 |
| 일반 경로에서 Table 부재 | R 반환 후 G부터 구조 경로 재진입 | map만 새 테이블 생성 가능; unmap/remap은 NOT_MAPPED |

구조 변경이 T를 확보하기 전에 기존 일반 경로 작업이 끝나기를 기다려 stale 포인터를 방지한다. 신규 테이블 초기화 후 PDE를 공개한다. 반환은 present_count=0 확인, PDE 제거, 필요한 CR3 재적재, Metadata free 전환 순이다. 실패 시 예약만 되돌리고 기존 매핑과 Metadata를 보존한다. CR3 동기화는 활성 주소 공간, 단일 CPU, 비전역 페이지 전제다. SMP shootdown·다중 주소 공간은 후속.

초기 IRQ 및 예외 컨텍스트는 Paging Lock이나 blocking 경로를 사용하지 않는다. 현재 단일 CPU 비선점 환경에서의 임시 동기화는 스케줄러를 요구하지 않는다. IRQ 저장·복원 HAL 사용 시 이전 IF를 보존하며 무조건 STI하지 않는다. 스케줄러 도입 후 Blocking Lock 규약 및 선점 안전성을 별도 검증한다.

### 6.3 오류 반환 (enum)

| 결과 | 값 | 처리 |
|---|---:|---|
| OK | 0 | 상태 갱신과 필요한 TLB 동기화 완료, 획득한 락만 반환 |
| INVALID_ARG | -1 | 정렬·범위 등 잘못된 입력, 변화 없음 |
| POOL_EXHAUSTED | -2 | 32개 슬롯 사용 중, 기존 PDE/PTE/Metadata 유지 |
| ALREADY_MAPPED | -3 | 기존 map 보존, 명시적 remap 요구 |
| NOT_MAPPED | -4 | 해제/재매핑 또는 반환 대상 없음 |
| TABLE_NOT_EMPTY | -5 | 반환 거절, 해당 Table 유지 |

실패는 부분 공개·성공 이벤트·불필요한 TLB 재적재를 남기지 않는다. 초기화 전용 오류 상세와 C 함수 시그니처는 구현 시 결정한다.

### 6.4 초기화 및 예외

Kernel Entry가 BSS를 zeroing한 뒤 Kernel Main 진입. 인터럽트 초기화와 IRQ 활성화는 분리한다. 이후 Paging 구현 단계에서는 #PF 진입 환경을 IRQ 활성화 및 CR0.PG 설정 전에 준비한다. Paging Facade의 paging_init()이 PTM을 초기화하고 필수 영역 identity map, CR3 설정, CR0.PG 설정을 수행한다. 실패하면 IRQ를 활성화하지 않고 진단 후 정지한다. CR3 재적재는 활성 주소 공간에서 필요한 시점에 사용한다.

Page Fault(vector 14): CPU 오류 코드와 CR2, EIP 등 프레임을 취득하고 Console 진단 후 정지한다. 일반 예외 스택 사용. 스택 자체 고갈 시 동일 스택 예외 진입이 실패할 수 있으며, guard는 접근 검출이지 복구 보장이 아니다. 사용자 프로세스 fault 격리는 후속 구현.

## 7. 메모리 배치

| 영역 | 물리 범위/규칙 |
|---|---|
| Bootloader 및 잔존 GDT | 0x7C00~0xFC00, 실제 참조 페이지 확인 |
| Kernel | 0x10000부터, load limit 40KiB(80 × 512B); .text/.rodata/.data/.bss 4KiB 경계와 링커 심볼 |
| Guard | [0x8B000,0x8C000), Paging 도입 후 미매핑 |
| Kernel stack | [0x8C000,0x90000), 16KiB, ESP 초기값 0x90000 |
| VGA | 0xB8000부터 화면 페이지 |
| Paging 관리 | 0x100000부터 NOLOAD, Directory/Pool/Metadata/Lock의 내부 정렬·끝 주소는 링커 산정 |

초기 supervisor RW, 후속 code/rodata RO + CR0.WP. Paging 영역은 실제 구성 없을 때 빈 예약 섹션이며 Pool이 구현되면 명시적으로 초기화한다. 132KiB 최소치는 사용 가능 RAM과 겹치지 않는다는 보장이 아니다. QEMU 메모리 및 A20 검사, GDT/IDT, 예외 경로, 실행 코드·스택·VGA·관리 구조의 필수 매핑을 활성화 전 확인한다. raw 파일 40KiB 제한은 NOBITS 메모리와 별개다.

## 8. 인터페이스와 파일 배치

| 제공자 | 호출자 | 인터페이스 | 상태 |
|---|---|---|---|
| Boot/Entry | BIOS/Bootloader | kernel_entry → kernel_main | 리팩토링 |
| L2 Interrupt | L3 Main | init_interrupts(), interrupts_enable() | 리팩토링(IRQ1 경로) |
| L2 Keyboard | L3 Main | keyboard_poll(event*) | 리팩토링 |
| L3 Shell | L3 Main | shell_init(), shell_handle_char(), shell_move_cursor_left(), shell_move_cursor_right() | 입력 편집 보완 |
| L2 Console | L3 Main/Shell | print_string(), put_char(), clear_screen(), cursor API | 리팩토링 |
| L1 HAL | L2 Core | Port I/O, VGA HW, PIC, IDT/IRQ/Atomic, CR2/CR3 재적재 | 기초 코드 제공 |
| L2 Paging | L3 Main/Services | paging_init(), map/unmap/remap/release_empty → enum | 설계 명칭 |
| L2 PTM | L2 Paging | Directory 및 Table 관리·Metadata 원자적 갱신 | 설계 명칭 |
| L2 Lock | L2 PTM | acquire/release, PTM 소유 객체 | 설계 명칭 |
| L2 Exception Dispatcher | L2 Exception Stub | vector 및 정규화 프레임 → switch | 설계 명칭 |

src/boot, src/l1_hal, src/l2_core, src/l3_services에 현재 소스를 배치한다. L4/L5 및 미구현 L2 모듈은 빈 파일로 구현된 척하지 않는다. 초기 큐는 64칸 SPSC, 실효 63개; 초과 새 입력 폐기, release/acquire로 순서 보존. IRQ EOI는 Dispatcher 책임이다.

## 9. UML

- [Component](uml/01_system_component.puml): 다섯 계층·소유권과 의존성
- [Sequence](uml/02_paging_init_sequence.puml): 부팅·예외 준비·Paging 초기화
- [Activity](uml/03_mapping_activity.puml): 두 Lock 경로, 오류·TLB 처리
- [State Machine](uml/04_pool_state.puml): Pool 슬롯의 생명주기
- [Component preview](uml/01_system_component.svg)

## 10. 검증 계획

| ID | 검증 | 기대 결과 / 상태 |
|---|---|---|
| TC-01 | make rebuild; QEMU 부팅·VGA 메시지 | Shell 진입, 신규 브랜치 재검증 필요 |
| TC-02 | help/clear/version/echo/오입력, 중간 삽입·Backspace, 방향키 범위, Enter, 행 경계·스크롤, 63개 큐/127자 입력 | 화면과 입력 버퍼 일치, 기존 동작 유지 |
| TC-03 | linker/readelf/nm, 40KiB raw 제한, 1MiB NOLOAD, 각 Table 4KiB | 겹침 없음; Paging 구현 후 추가 검증 |
| TC-04 | A20, CR3, PG, Shell/IRQ | 정상 활성화, 미실행 |
| TC-05 | map→중복→remap | ALREADY_MAPPED, present_count 보존 |
| TC-06 | 32개 할당 후 33번째 요청 | POOL_EXHAUSTED, 기존 상태 보존 |
| TC-07 | 비정렬/미매핑 요청 | INVALID_ARG/NOT_MAPPED; 무변경 |
| TC-08 | 비어 있지 않은 Table 반환 후 empty 반환 | TABLE_NOT_EMPTY → OK |
| TC-09 | 보호 위반·guard 접근 | CR2 및 error code 진단 후 정지 |
| TC-10 | Ring 3에서 supervisor/RO 보호 | 후속 |
| TC-11 | 락 획득/반환·오류 추적; IRQ context 검증 | 누수·역순·교착 없음 |
| TC-12 | include/call 의존성 검사 | 인접 계층 및 동일 계층 DAG |
| TC-13 | 매핑 교체/해제/회수 후 재접근 | stale TLB 없음, 재사용은 CR3 동기화 뒤 |

검증 실행 기록은 [REFACTOR_VALIDATION.md](REFACTOR_VALIDATION.md)를 참조한다. 과거 CI 성공 결과는 이전 소스에 한정한다.

## 11. 후속 구현 순서

1. WSL 최신 변경분과 작업 브랜치 대조, 80섹터 빌드/부팅 회귀.
2. #PF·Exception Dispatcher와 최소 CPU 제어, A20/메모리 정합성 검증.
3. Page Table Manager/Lock Manager 구현, Metadata 및 NOLOAD Pool 구조와 정렬 검증.
4. Paging Facade API, 일반/구조 Lock 경로, enum 및 CR3 무효화 검증.
5. paging_init() 통합, guard 및 RW→RO 확장, Ring 3/시스템 콜, PIT와 파일 시스템.

남은 구현 상세는 실제 구조체 stride, 링커 심볼 부가 항목, 초기화 실패 코드 및 후속 스케줄러/사용자·파일 시스템 API다. 확정된 CR을 다시 선택해야 하는 사항으로 취급하지 않는다.
