# ToyOS 아키텍처 및 설계 명세서 (AD) v0.4

2026-12-24 | 32-bit x86, BIOS/QEMU, C/NASM | [SRS v0.4](SRS_v0.4.md) · [결정 이력](DECISIONS_v0.4.md) · [UML 목록](uml/v0.4/README.md) · [용어집](GLOSSARY_v0.4.md) · [Test Plan](TEST_PLAN_v0.4.md)

이 문서는 목표 아키텍처와 구현 계약이다. KD/SD/CV로 승인된 정책은 규범이며, 아래 **기본값/제안**으로 표시한 구체 주소·ABI 번호·구조체 배치 등은 구현 검증에 따라 조정할 수 있다. 수치 변경이 기존 합의의 범위를 바꾸면 별도 리뷰한다. v0.3 코드/시험은 그대로 보존; 이 커밋은 문서만 갱신한다.

## 0. 전체 시스템 아키텍처와 읽는 방법

### 0.1 통합 아키텍처 구조도

![전체 서브시스템의 통합 아키텍처](uml/v0.4/11_integrated_architecture.svg)

[통합 구조도 원본 SVG (확대 가능)](uml/v0.4/11_integrated_architecture.svg) · [간략한 5계층 Overview](uml/v0.4/00_architecture_overview.svg) · [Component Diagram](uml/v0.4/02_component.svg)

이 그림은 **실행 중 요청이 어느 컴포넌트의 공개 인터페이스를 거치고, 어떤 컴포넌트가 자원을 관리하며, 외부 사건이 어떻게 처리되는지** 설명한다. 다섯 층은 그대로 유지한다. L2 내부의 Storage, Process, Memory, IPC, Interrupt/Console, Synchronization은 기능별 그룹이지 새로운 계층이 아니다.

**그림 읽는 순서**

1. 상단에서 User Shell/Program이 사용자 라이브러리와 System Call을 통해 Ring 3에서 Ring 0으로 진입하는 경로를 읽는다.
2. L3의 Service에서 L2의 관리 컴포넌트로 내려가는 공개 요청을 따라간다. 각 그룹 안에는 내부 관계와 관리 자원을 표시했다.
3. L1 HAL은 CPU, 디스크, PIC/PIT, VGA 등 실제 하드웨어에 접근한다. HAL에서 서비스 정책을 결정하지 않는다.
4. 하단의 Cross-subsystem collaboration은 수평·장거리 협력 관계를 이름이 붙은 별도 연결로 표현한다. 위쪽 컴포넌트 명칭을 반복하므로 별도 인스턴스나 새 모듈이 아니다. Service → Core 그룹 선은 대표 인터페이스 경계를 뜻하며 그룹 내부 모든 컴포넌트를 직접 호출한다는 뜻이 아니다.

| 선의 종류 | 의미 |
|---|---|
| 파란색 실선 화살표 | 공개 API 호출 및 그룹 내부의 대표 연산. 호출자에서 제공자로 향한다. |
| 녹색 실선 화살표 | 관리자가 소유·관리하는 상태나 자원으로 향한다. 호출 관계 또는 락 자체를 의미하지 않는다. |
| 주황색 실선 화살표 | 타이머 tick, IRQ, 예외 등의 사건 전달 방향. 일반 동기 함수 호출 의존과 구별한다. |
| 보라색 점선 화살표 | 부팅 시 제어 인계, CPU 권한 전환, IDT entry 등록 등 특수 경계. 상위 계층을 역호출할 권한을 뜻하지 않는다. |
| 회색 점선 | 관리 자원에 대한 ID/참조, 또는 논리적 협력 관계. 방향 없는 선은 정확한 호출 방향을 확정한 것이 아니다. |

선이 교차해도 접점(점)이 없으면 연결되지 않는다. 호출 및 사건 선은 대표 관계를 설명하며 완전한 함수 호출 그래프나 시퀀스가 아니다. 각 인터페이스의 실제 계약과 실행 문맥은 [DD](DD_v0.4.md)에서 구체화한다.

**주요 서브시스템 협력**

| 경로 | 목적과 방향의 이유 |
|---|---|
| Process Service → File System Service; FS Service → PCB Manager | Loader가 실행 파일을 읽고 Reaper가 파일 참조를 정리한다. FS Service는 L2의 FD 조회 API를 사용하므로 Process Service를 역호출하지 않는다. |
| Process Service → Memory Core; SHM → Paging Facade | 독립 주소 공간 생성/정리와 공유 메모리의 map/unmap은 메모리 관리자가 수행한다. PD/PT 내부에 다른 모듈이 직접 접근하지 않는다. |
| L3 Reaper → IPC Object Manager; Process Service — Console Service | 프로세스 종료 후 참조를 정리하고 foreground 입력 소유권을 돌려준다. 소유권 협력의 구체 호출 방향은 개별 DD에서 확정한다(동일 계층 순환 의존 금지). |
| CPU/PIC → Interrupt/Exception Entry → Timer/Scheduler 또는 Exception Handler | 하드웨어가 IDT entry에 제어를 전달한다. 사용자 예외는 L2에서 종료 상태·fault 기록을 남기고 전환한 뒤 L3 Reaper가 정상 문맥에 자원을 회수한다. 커널 예외는 안전한 진단/중단 경로를 사용한다. |
| Storage/Memory/IPC → Lock Manager → Scheduler/Wait Queue | 자원 소유자가 동기화 API를 사용한다. 획득 대기와 깨우기, 우선순위 상속을 조정하되 Scheduler는 Lock Manager를 역호출하지 않는다. |
| Message Queue → Scheduler/Wait Queue; Keyboard IRQ/Queue → IRQ-safe notification | 메시지 조건 대기와 락 획득 대기를 구분한다. 키보드 IRQ는 안전한 사건 통지만 하고 Console Service가 공개 큐 연산으로 입력을 소비한다. Blocking Lock은 IRQ에서 금지한다. 정확한 wake API는 DD에서 정의한다. |

**예시 흐름 — 사용자 프로그램 실행:** User Shell → L4 Syscall → L3 Process Service. Loader는 FS Service로 파일을 읽고 Memory Core가 주소 공간/스택을 준비하도록 요청한다. 준비가 완료되면 PCB를 READY로 공개하고 Scheduler가 CPU를 배정한다. 종료 시 Reaper가 다른 안전한 실행 문맥에서 각 자원 관리자를 통해 참조와 매핑을 회수한다(§3~4).

#### 자원 소유권과 참조 구조도

![자원 소유권과 참조 관계](uml/v0.4/12_resource_ownership.svg)

[자원 소유권 구조도 원본 SVG](uml/v0.4/12_resource_ownership.svg)

PCB, PTM, Kernel Heap Allocator, Block Manager, IPC Object Manager, Lock Manager가 관리하는 데이터를 분리했다. 녹색은 관리자 소유 상태, 회색은 ID나 유효한 참조를 통해 관리자를 이용하는 관계다. 참조를 얻어도 관리 대상 내부 필드를 직접 변경할 수 없다. 공유 자원에 필요한 참조 수와 수명 관리 규약(DD-C18 등)은 개별 객체의 DD에서 정한다. 사용자 Heap은 L5 User Runtime의 프로세스별 독립 영역에서 관리되며 L2 Kernel Heap에 직접 접근하지 않는다.

#### 부팅·초기화 구조도

![부팅 및 초기화 구조도](uml/v0.4/13_boot_initialization_architecture.svg)

[부팅 및 초기화 구조도 원본 SVG](uml/v0.4/13_boot_initialization_architecture.svg)

BIOS → Stage 1 → Stage 2 → Kernel Entry가 일회성 부팅 경로다. Kernel Main(L3)은 필수 기반, Memory 및 보호, 실행 기반, 서비스 준비를 명시적으로 조정한다. 각 단계는 초기화 전제 조건의 대표적 구분이지 확정된 함수 호출 순서가 아니다. L4 syscall entry 주소를 L2 IDT 초기화에 제공하는 부팅 연결 설정은 런타임 역방향 호출을 의미하지 않는다. Bootloader/E820/EDD, 부팅 메모리 및 실패 계약은 [Bootloader DD](DD_BOOTLOADER_v0.4.md)에서 구체화했다. Kernel Main의 전체 초기화 순서는 해당 DD에서 구체화한다(DD-C17).

### 0.2 주요 용어와 문서 읽는 방법

처음 읽을 때는 [ToyOS 용어집](GLOSSARY_v0.4.md)을 함께 참고하면 된다. 이 문서는 약어의 원어와 한국어 뜻, 그리고 ToyOS에서 쓰이는 맥락을 정리했다. 아래는 구조도를 읽기 위한 핵심 용어다.

| 약어 | 원어 / 뜻 |
|---|---|
| HAL | Hardware Abstraction Layer — 하드웨어 추상화 계층 |
| API / ABI | Application Programming Interface / Application Binary Interface — 코드 호출 계약 / 바이너리 수준 호출 계약 |
| PCB / PID | Process Control Block / Process ID — 프로세스 제어 블록 / 식별 번호 |
| PD / PT / PTM | Page Directory / Page Table / Page Table Manager — 페이지 디렉터리 / 테이블 / 관리자 |
| IPC / SHM | Inter-Process Communication / Shared Memory — 프로세스 간 통신 / 공유 메모리 |
| IRQ / PIT | Interrupt Request / Programmable Interval Timer — 하드웨어 인터럽트 요청 / 주기적 타이머 |
| FS / FD | File System / File Descriptor — 파일 시스템 / 열린 파일과 콘솔의 프로세스별 식별자 |

기존 ToyOS는 하나의 커널에서 키보드 입력을 받아 화면에 출력하고 Shell 명령을 처리한다. v0.4의 핵심 변화는 **독립적인 주소 공간에서 여러 사용자 프로그램을 실행하고, 그런 프로그램들이 커널의 자원을 안전하게 이용하도록 만든다는 것**이다.

전체 동작은 두 경로로 구분된다.

- **사용자 요청:** User Program → System Call(L4) → Kernel Service(L3) → Kernel Core(L2) → HAL(L1). 예를 들어 사용자 프로그램이 파일을 읽을 때 사용한다.
- **하드웨어 사건:** PIT/키보드 IRQ 또는 CPU 예외 → Interrupt/Exception(L2). 프로그램의 요청과 무관하게 발생하며 스케줄링이나 입력 처리, 오류 대응으로 이어진다. 보라색 점선은 하드웨어 진입 및 부팅 제어 인계이며 상향 모듈 API가 아니다. 회색 점선은 자원 참조 또는 논리적 협력이다.

| 알고 싶은 내용 | 읽을 부분 |
|---|---|
| 왜 다섯 계층이며 각 계층은 무엇을 하는가? | §1 |
| 어떻게 부팅하고 메모리를 분리하는가? | §2 |
| 어떻게 여러 프로그램을 실행하고 동기화하는가? | §3 |
| 사용자 프로그램은 어떻게 커널을 사용하는가? | §4 |
| 디스크에 파일을 어떻게 저장하고 찾아오는가? | §5 |
| 프로세스끼리 어떻게 메시지와 메모리를 공유하는가? | §6 |
| 오류를 어떻게 처리하는가? | §7 |
| 어떻게 시험하는가? | [별도 Test Plan](TEST_PLAN_v0.4.md) |

각 절은 설계가 필요한 문제, 선택 이유, 동작 예시 및 구현 계약을 구분한다. 예시 주소와 아직 확정하지 않은 수치는 실제 구현 기본값 제안으로 표시한다.

## 1. 컴포넌트 및 의존성 (KD-10)

### 1.1 왜 모듈형 모놀리식이고, 왜 5계층인가?

파일 시스템, Paging, Scheduler가 하나의 보호된 커널 주소 공간에서 일반 함수 호출로 협력하는 모듈형 모놀리식 구조를 사용한다. Microkernel처럼 핵심 서비스를 독립 프로세스로 분리하면 서비스 간 IPC 자체가 먼저 필요해지고, 기존 C/NASM 커널 확장 부담이 커진다. 반면 모든 로직을 kernel.c에 넣으면 변경의 영향 범위가 넓어진다. 계층과 모듈별 API를 경계로 두면 기존 커널을 유지하면서 의존성을 통제할 수 있다.

여기서 계층 번호는 CPU 권한 단계인 Ring 번호가 아니다. L1~L4는 Ring 0의 역할 구분이고 L5는 Ring 3 사용자 실행 환경이다. L2의 Memory, Storage, IPC 등 기능 그룹은 별도의 계층이 아니라 관련 모듈의 집합이다.

### 1.2 각 계층이 맡는 책임

예를 들어 파일을 읽을 때 L3 File System Service는 파일 이름, 열려 있는 파일, 요청 범위, 실패 처리를 판단한다. L2는 논리 블록을 물리 블록으로 변환하고 디스크 블록을 관리하며, L1은 ATA의 I/O 포트로 전송한다. ATA를 변경한다고 파일 이름을 해석하는 부분까지 변경할 필요가 없는 구조다.

![Component diagram](uml/v0.4/02_component.svg)

| 계층 | 서브시스템 / 책임 | 공개 인터페이스 예시 |
|---|---|---|
| L5 User Space | User Shell, user binary, user runtime 및 wrappers | main(argc,argv), printf, malloc/free, syscall wrappers |
| L4 Syscall Interface | Entry/return, 번호 dispatch, user-facing ABI 및 결과 변환 | syscall_dispatch(frame), syscall_return |
| L3 Kernel Services | Kernel Main/Kernel Shell, Process Service/Loader/Reaper, Memory Access Service, FS/Console/IPC Service: 정책/수명 조정 | spawn/wait_pid/reap, copy_in/out, fs_open/read/write, console_read, msg/shm service |
| L2 Core / Memory | Paging Facade, PTM(Directory/PT/Pool/Metadata/락 소유), Heap Allocator | paging_init/as_create/as_destroy/map/unmap/remap/release_empty, kmalloc/kfree |
| L2 Core / Process | PCB Manager, Scheduler, Context Switch/Wait Queue, Timer | pcb_alloc, ready/block/wake, schedule, cond_resched, tick |
| L2 Core / Synchronization | Lock Manager(객체별 락 연산, 대기 큐 연결), Atomics는 HAL 사용 | lock_acquire/release, preempt_disable/enable |
| L2 Core / Storage | Block Manager(할당/Bitmap/cache/전송), B+ Tree(논리→물리), inode/dir 저수준 레코드 API | block_alloc/free/read/write, tree_search/insert/delete, inode/dir primitives |
| L2 Core / IPC | IPC Object Manager, Message Queue, SHM mapping | msg_* / shm_* primitive |
| L2 Core / Interrupt & Console | IDT/IRQ/Exception, PF/Double Fault, Keyboard Queue, Console 및 로그/패닉 | interrupts_init/enable, input_poll, console_* / panic |
| L1 HAL | CPU/CRx/GDT/TSS, IRQ/Atomic, PIC/PIT, Port I/O, VGA/Serial, ATA PIO | irq_save/restore, set_cr3, tss_set_esp0, ata_read/write, vga/serial |

### 1.3 의존성 규칙과 예외

인접 하위 계층의 공개 API만 사용하고 동일 계층은 비순환 의존성(DAG)을 지킨다. 다른 모듈의 내부 상태에 직접 접근하는 대신 Facade를 통한다.

| 허용하는 경로 | 왜 역방향 의존을 금지하는가 |
|---|---|
| L4 → L3 Memory Access/Process/FS/IPC Service | Syscall ABI를 L2 내부 구현과 분리하기 위해 |
| L3 FS Service → L2 FD/자원 조회 API | Process Service와 FS Service가 서로 호출하지 않도록 |
| Lock Manager → Scheduler → HAL Atomic/IRQ | 락을 기다리는 Scheduler가 다시 Lock Manager에 의존하는 교착 방지 |
| B+ Tree → Block Manager → ATA HAL | 블록/전송 계층은 파일이나 Tree의 의미를 몰라도 동작해야 함 |
| IPC Core → Paging / Lock Manager | 공유 메모리 매핑을 제공하는 Paging이 IPC 자체를 의존하지 않도록 |

부팅 composition(연결 설정)이 L4 entry 주소를 IDT 초기화에 전달한다. L2가 L4 런타임 API를 호출하는 것은 아니다. 하드웨어 진입 역시 CPU가 전달하는 경계다.

사용자 예외가 발생하면 L2는 fault record 및 terminated 상태를 남기고 Scheduler로 전환한다. 이후 L3 Reaper가 정상 실행 문맥에서 자원을 정리한다. L2에서 L3를 역호출하지 않는다. Panic/로그는 L2 Console/HAL을 사용하고 치명적 경로에서 Blocking Lock/Heap/FS에 의존하지 않는다.

### 1.4 구현 소스와 책임 분리

소스 배치 제안: `src/boot`, `src/l1_hal`, `src/l2_core/{memory,process,sync,storage,ipc,interrupt,console}`, `src/l3_services/{process,fs,ipc,console}`, `src/l4_syscall`, `user/`. 현재 flat 디렉터리는 구현 단계에서 빌드/의존성 검사와 함께 점진 변경. 역사적 ASM/이미지는 유지하되 현재 테스트 증거로 사용하지 않는다.

## 2. 배포, 부팅과 주소 배치 (CV-01/02/03/05)

![Deployment diagram](uml/v0.4/03_deployment.svg)

### 2.1 Bootloader — 커널이 커질 때 어떻게 적재하는가?

기존 Bootloader는 LBA64에서 80개 섹터(40KiB)의 커널을 0x10000에 적재한다. 현재 Makefile, Linker Script, DAP 세 곳에 같은 제한이 존재한다. 스케줄러·파일 시스템·IPC가 추가되면 이 상한을 초과할 수 있다. 단순히 읽는 섹터 수를 늘리면 BIOS 전송 한도 및 64KiB 경계, 다른 메모리 영역과의 충돌 문제가 생긴다.

**선택 이유(CV-01):** 고정 상한 확대와 Stage 2의 분할 읽기는 동적 크기 해석 Bootloader보다 단순하고 기존 이미지 포맷을 유지하면서 성장할 여유를 준다.

확정 목표는 raw kernel 상한 256KiB(512 sectors), 기존 적재 주소 0x10000/LBA64 유지, Stage 2의 64-sector 분할 읽기(블록당 총 최대 5회, reset 없음)다. LBA63은 검증용 헤더, BootInfo는 0x5000~0x5FFF, E820 20/24B 입력은 24B로 통일한다. 전체 적재 후 Real Mode에서 실제 raw binary 크기만 CRC32 검증하고 A20 확인, PM 진입으로 진행한다. 현 코드의 boot 32KiB + kernel 40KiB는 아직 변경되지 않았다. 상세 범위·wire layout·실패 계약은 [Bootloader DD](DD_BOOTLOADER_v0.4.md)에 정의한다.

![부팅 시퀀스](uml/v0.4/05_sequence_boot.svg)

| 단계 | 동작 | 이유 |
|---|---|---|
| 1 | BIOS → Stage 1 → Stage 2 | 첫 섹터 공간이 작으므로 확장된 로더 적재 |
| 2 | E820 검증, EDD 분할 읽기, CRC32 검증, A20 활성화 및 확인 | EBDA/BIOS 예약 영역을 피하고 1MiB 이상 메모리를 안전하게 사용 |
| 3 | GDT, protected mode, Kernel Entry | Stage 2가 SS/ESP 설정, Entry가 BSS zero 및 BootInfo 인계 |
| 4 | GDT/TSS 및 IDT/예외 gate | Paging/권한 전환 전에 예외 처리 기반 준비 |
| 5 | Paging 및 CR0.PG → kernel RO/WP | 프로세스 메모리의 격리 및 커널 보호 |
| 6 | Heap/Pool, IRQ/PIT, 초기 Kernel Shell | 불완전한 자원에 인터럽트가 접근하지 않도록 초기화 |
| 7 | FS mount → User Launcher | 디스크의 독립 사용자 프로그램 적재 및 실행 |

Ring 3 이전에 TSS(Task State Segment)의 ESP0/SS0와 DPL3(Descriptor Privilege Level 3) syscall gate를 준비하고 IF/IOPL/세그먼트 설정을 확인한다. Double Fault 전용 TSS + Task Gate + 비상 stack은 별도 진단 경로이며 일반 Hardware Task Switching 용도로 사용하지 않는다.

### 2.2 물리 메모리 배치 (기본값 제안; E820 및 linker로 검증)

**왜 정적 물리 영역을 선택했는가?** ToyOS는 사용자 프로세스 최대 8개, 프로세스당 1MiB로 제한한다. 동적 물리 프레임 할당기부터 만들지 않아도 전체 자원을 지원할 수 있고, Pool별 고갈과 회수가 명확해진다. Heap의 동적 블록 할당은 이미 확보한 RAM 안에서 이뤄지므로 동적 물리 프레임 할당과 별개의 기능이다.

32MiB RAM은 기준 환경이며 단순히 RAM 크기만 확인하는 것은 부족하다. E820이 알려 주는 실제 usable 구간을 검증하여 예약 영역이나 MMIO를 침범하지 않도록 해야 한다. 다음 주소는 제안된 배치다.

| 물리 범위 [start,end) | 용도/조건 |
|---|---|
| 0x5000–0x6000 | 독립 BootInfo 4KiB, Kernel 내부 복사 완료 후 회수 가능 |
| 0x6000–0x7C00 | Real Mode scratch/stack (세부 분리 Bootloader DD) |
| 0x7C00–0xFC00 | bootloader/stage2 및 LBA63 헤더(0xFA00), 잔존 GDT 실제 참조 페이지 보존 |
| 0x10000–0x50000 | raw kernel 상한 256KiB (확정 목표); .text/.rodata/.data 실제 끝은 linker 산정 |
| kernel file end–0x8B000 | .bss/기타 초기 정적 영역; guard 이전 종료 보장, 큰 배열은 상위 NOLOAD로 이동 |
| 0x8B000–0x8C000 | 초기 kernel stack guard 미매핑 |
| 0x8C000–0x90000 | 초기 kernel stack 16KiB |
| 0xB8000–0xB9000 | VGA text page, RAM이 아닌 MMIO 별도 허용 |
| 0x100000–0x200000 | PD/PT NOLOAD와 Metadata/PCB/정적 IPC 및 작은 관리 구조 예약; 실제 stride/끝 확인 |
| 0x200000–0x300000 | kernel heap 1MiB |
| 0x300000–0x400000 | 프로세스별 kernel stack 8 × (16KiB + guard 4KiB), idle/DF 비상 stack/guard 예약; 나머지 미사용 |
| 0x400000–0xC00000 | private user physical arenas 8 × 1MiB |
| 0xC00000–0xC40000 | Shared Memory Pool 256KiB, 64 × 4KiB |

이 배치에서 사용자 arena 8MiB와 1MiB 커널 Heap, 관리 Pool 등은 파일 이미지에 저장할 데이터가 아니라 런타임 RAM이다. 따라서 .paging, 대형 구조, heap/arena는 NOLOAD 또는 명시적 예약 영역으로 관리한다. BootInfo 0x5000~0x5FFF에는 BSS zero가 닿지 않으며, Kernel Main에서 static copy를 검증·완료한 뒤 원본 예약 해제가 가능하다.

필요한 페이지에만 identity mapping을 설정한다. ROM/EBDA/MMIO를 임의 RAM으로 취급하지 않는다. Guard는 모든 주소 공간의 해당 Kernel Stack에서 미매핑이며 supervisor alias로 우회 매핑하지 않는다. 초기 stack과 DF TSS/stack은 공통 Kernel mapping에 존재한다. DF TSS는 검증된 kernel directory의 CR3를 사용하며 일반 allocator/lock에 의존하지 않는다.

### 2.3 가상 주소 공간 — 동일한 주소가 왜 서로 다른 메모리를 가리키는가?

다중 사용자 프로그램을 별도로 실행하려면 각 프로세스가 자신의 페이지 매핑을 가져야 한다. 단일 Directory에 서로 다른 사용자 영역을 배치하면 프로세스 간 접근 격리가 어려워지고, 동일한 가상 주소를 사용하는 독립 프로그램을 적재하기 어렵다.

**선택 이유(KD-01):** private Page Directory는 프로세스마다 분리하지만 Kernel Page Table은 공유한다. 모든 프로세스에 동일한 커널 코드와 데이터가 필요하기 때문에 커널 Page Table을 중복 생성할 필요가 없다.

| 현재 실행 대상 | 예시 User VA | 예시 실제 PA |
|---|---|---|
| Process A (CR3=PD A) | 0x40000000 | 0x00400000 |
| Process B (CR3=PD B) | 0x40000000 | 0x00500000 |

Context Switch에서 CR3를 변경하면 프로그램이 사용하는 주소 값은 같아도 CPU가 참조하는 물리 메모리가 달라진다. 공유 메모리가 필요할 때만 같은 물리 프레임을 의도적으로 매핑한다.

#### Page Directory 및 Table 예산

non-PAE(Physical Address Extension 미사용) 4KiB page, PD/PT 각각 1024 entry×4B. VA[31:22]는 PDE(Page Directory Entry) index, [21:12]는 PTE(Page Table Entry) index, [11:0]는 offset이다.

| 자료구조 | 수량 | 용도 |
|---|---:|---|
| Page Directory Pool | 9 | 36KiB, 커널 1 + 사용자 최대 8(User Shell 포함) |
| Page Table Pool | 32 | 128KiB, 커널/사용자 공용 |
| 총합 | | 164KiB, Metadata와 Lock은 별도 |

Idle은 kernel PD를 쓴다. private VA 시작 제안 0x40000000부터 1MiB, shared window 0x40200000–0x40240000이며 같은 4MiB PDE 구간에 위치한다. 미사용/guard 페이지는 미매핑한다. private 1MiB와 shared window는 별도다.

16MiB 이하 선택적 Kernel identity mapping에 최대 4개 PT, 각 사용자 공간에 1개씩 최대 8개 PT를 사용하면 기본 예산은 12개, 여유는 20개다. 신규 Kernel PDE를 추가하면 다시 산정하며 실제 런타임 사용량은 검증한다. 고갈시 오류 반환, PD/PT는 별개 pool, NOLOAD/NOBITS는 적재 파일 길이에 포함하지 않는다.

#### 페이지 권한을 구분하는 이유

| 영역 | 권한 |
|---|---|
| Kernel code 및 rodata | Supervisor RO, CR0.WP 적용 |
| Kernel data/stack | Supervisor RW |
| Kernel identity aliases | Supervisor-only (적재/copy-in-out 목적) |
| User code | User RO |
| User data/heap/stack | User RW |
| Guard 및 미사용 | Not present |

User PDE/PTE 양쪽에서 U/S를 검사하고 동일 물리 프레임의 사용자 VA alias 권한은 개별 설정한다. 코드와 쓰기 가능한 데이터를 분리하면 잘못된 메모리 쓰기로 프로그램/커널이 손상되는 위험을 줄인다. 단 비 PAE i386에는 NX가 없으므로 데이터 실행 금지까지 보장하지 않는다.

### 2.4 Page Table Manager — 매핑의 소유권과 동시성

Paging Facade는 다른 모듈이 사용하는 공개 인터페이스이고, Page Table Manager(PTM)는 실제 PD/PT/Pool/Metadata 및 Lock의 소유자다. IPC나 Process Service가 PDE/PTE에 직접 쓰면 참조 수와 Pool 상태가 따로 변경될 수 있다. 이 때문에 책임을 분리하고 PTM에서 상태를 함께 갱신한다.

![메모리·프로세스 클래스 모델](uml/v0.4/04_class_memory_process.svg)

| Metadata | 설명 |
|---|---|
| used/reserved | Pool 슬롯 사용/예약 상태 |
| pde_index | 어느 PDE index에 연결되어 있는지 |
| present_count | PT 내부 Present PTE 개수 |
| owner_kind / address_space_id | KERNEL_SHARED/PRIVATE 및 소유 주소 공간 |
| directory_ref_count | 해당 PT를 참조하는 실제 Present PDE 수 |

예를 들어 공통 Kernel PT를 Directory 3개가 참조하고 100개 페이지가 매핑됐다면 directory_ref_count=3, present_count=100이다. private PT는 ref=1이고 shared PT는 kernel PD 및 모든 활성 PD 참조를 가진다. free 슬롯은 ref=0, present_count=0이어야 한다.

#### Lock의 범위를 나눈 이유

전역 락 하나로 처리하면 서로 다른 Table의 변경도 대기한다. 반대로 Table Lock만 이용하면 PDE 연결이나 신규 Pool 슬롯 예약을 안전하게 관리하기 어렵다. 따라서 다음 세 종류가 각기 다른 데이터의 일관성을 보호한다.

- Global Pool Lock(G) 1개: Pool 할당/회수, 공유 PDE 갱신.
- Directory별 Region Lock(R) 9×8개: 한 PD의 PDE 128개 단위 구간(Region=PDE/128).
- Table Lock(T) 32개: 개별 PT의 PTE 및 Metadata.

| 변경 종류 | 락 흐름 및 이유 |
|---|---|
| 일반 PTE 변경 | G→R→G 반환→T→R 반환→변경/동기화→T 반환. 대상 Table의 수명을 인계한 다음 관계없는 영역의 대기를 줄인다. |
| 구조 변경 | G→해당 PD R→T, 상태 공개/회수 완료까지 유지. PDE/Pool 관계를 함께 변경해야 한다. |
| 공유 Kernel PDE 변경 | G 아래 PD slot 순으로 관련 R→T, 완료 전 조기 반환하지 않음. 새로운 PD 생성과 kernel PDE 갱신이 겹쳐도 누락되지 않도록 한다. |

하위 락 보유 중 상위 락 재획득 금지, 반환 후 처음부터 재검증한다. PD 생성/제거 및 공유 PDE 갱신은 G에서 직렬화하고 같은 shared PT는 동일 Table Lock으로 수정한다.

공유 PDE 추가는 PT 초기화 → 모든 PD 갱신 → ref 동기화 순서, 실패 시 publication rollback. private PT 회수는 PDE 제거→필요 CR3 reload→free 순서, shared 회수는 모든 PD 참조 제거 후 가능하다. 비활성 PD는 다음 CR3 load에서 flush. 단일 CPU/PGE·global page 비사용 전제, shootdown 제외. 기존 유효 map 덮어쓰기 금지, 명시적 remap/empty release. IRQ/exception은 PTM Lock/복구 경로를 사용하지 않는다.

오류 enum은 OK, INVALID_ARG, POOL_EXHAUSTED, ALREADY_MAPPED, NOT_MAPPED, TABLE_NOT_EMPTY를 유지한다. ownership/permission/busy 추가 시 enum 확장. 실패는 기존 매핑과 Metadata를 보존한다.

## 3. 프로세스, Heap, 스케줄러 및 Lock (KD-02/03/04/06)

### 3.1 프로세스와 PCB — 실행 중단을 어떻게 기억하는가?

프로그램은 디스크에 저장된 코드이고, 프로세스는 그 프로그램이 실행되는 동안의 주소 공간, 레지스터 상태, 파일 및 IPC 자원을 포함한다. CPU는 한 개지만 여러 프로세스가 번갈아 실행되므로 CPU에서 내려온 프로세스의 정보가 필요하다. 그 정보를 저장하는 자료구조가 PCB다.

**선택 이유(KD-02):** 최대 8개로 제한된 상황에서는 정적 PCB Pool을 이용하면 할당에 필요한 메모리와 주소가 안정적이다. Free List로 빈 슬롯을 관리하되 PID는 슬롯 번호와 분리한다. 예를 들어 slot 2의 PID 11이 종료되고 slot 2에 PID 15를 생성해도 PID 11에 대한 참조로 새 프로세스를 조작하지 못해야 한다. PID(Process ID)는 순차 증가하며 rollover 시 live PID 및 종료 기록 충돌을 검사한다.

| PCB 정보 | 무엇에 쓰이는가 |
|---|---|
| PID, parent PID, state | 식별 및 생명주기 |
| base/effective priority, CPU/Ready 누적 tick, switch count | 실행 대상을 선택하고 스케줄링 상태 관측 |
| saved kernel ESP, PD, kernel stack 및 user arena 참조 | 중단했던 프로그램을 재개 |
| FD[16], IPC refs | 프로세스가 이용 중인 외부 자원 관리 |
| wait reason | 어떤 조건 때문에 BLOCKED인지 기록 |

최대 8개 사용자 프로세스에는 User Shell도 포함한다. Idle과 초기 Kernel Shell은 별도 kernel context다. User Shell 준비 이후 foreground 소유권을 넘기며 Kernel Shell과 입력 경쟁하지 않는다. PCB(Process Control Block)는 자원을 직접 모두 보유하기보다 각 관리자의 자원 ID/참조를 보관한다.

![프로세스 상태 전이](uml/v0.4/10_state_process.svg)

종료 시 자신의 Kernel Stack을 즉시 회수하면 아직 실행 중인 함수 반환 주소까지 사라지므로, 다음 순서로 처리한다.

1. 종료 요청 또는 사용자 fault로 PCB를 TERMINATED 상태로 변경하고 다시 Ready Queue에 들어가지 않도록 한다.
2. 다른 Kernel Stack/CR3로 Context Switch한다.
3. 정상 실행 문맥의 Reaper가 FD/IPC, private PT/arena, kernel stack, PCB를 회수한다.
4. 실행 자원과 별도로 최소 exit record를 남기고 종료 대기자를 깨운다. spawn 시 record를 사전 예약(기본값 제안 16개, 부족하면 오류), wait_pid가 소비한다. Background 작업은 nonblocking query로 회수한다. 부모 종료 시 남은 child/record는 reaper에 위임하여 stale 참조를 방지한다. 종료 코드/peek 규약은 구현 시 구체화한다.

이 방식(CV-04)은 Zombie PCB를 오래 유지하여 8개 슬롯이 고갈되는 문제를 피하면서도 foreground 종료 대기와 선택적인 Unix wait 확장을 지원한다.

### 3.2 CPU를 어떤 프로세스에 할당하는가?

우선순위가 높은 프로세스부터 실행하는 방식은 중요한 작업을 빠르게 처리한다. 하지만 항상 높은 우선순위가 존재한다면 낮은 우선순위 프로세스는 굶을 수 있고, 동일한 우선순위의 프로세스가 항상 CPU를 독점할 수도 있다. 이를 보완하기 위해 Priority Scheduling, RR, Aging을 결합했다.

| 항목 | 정책 및 선택 이유 |
|---|---|
| Ready Queue | Priority 0~7별 FIFO 8개. 동일 우선순위 RR을 tail/head 연산으로 구현하기 쉽고 전체 PCB 탐색보다 Queue 동작을 명확히 모델링할 수 있음 |
| PIT | 200Hz, 명목 5ms마다 tick; IRQ Dispatcher가 EOI 완료 후 switch 가능 |
| Time Quantum | 100ms = 20 tick, 동일 우선순위의 CPU 분배 |
| Aging | 개별 Ready 대기 300ms = 60 tick마다 우선순위 +1, 최대 7 |
| Idle | 실행할 프로세스가 없으면 IRQ enable + hlt, wakeup 경합 방지 |

**동작 예시:** P1과 P2의 우선순위가 5이고 P3의 우선순위가 3이면 Queue[5]에서 P1→P2가 RR로 실행된다. P3가 Ready 상태로 300ms 기다리면 유효 우선순위가 4로 올라가고, 추가 300ms 뒤 5로 올라가 Queue[5]에 합류할 수 있다. 해당 프로세스가 실행을 시작하면 aging boost는 초기화한다. 이것은 Ready 상태 대기 시간에 관한 예시이며 Blocked 시간은 Aging에 포함하지 않는다.

실제 유효 우선순위는 base+aging과 직접 Lock donation의 최댓값(0~7 clamp)이다. donation은 락 해제/대기 변경 시 재계산한다. 누적 Ready/CPU 시간 관측값은 다음 Aging을 계산하는 임시 카운터와 분리한다. Queue 이동 시 기존 Queue 제거/새 Queue tail 삽입을 일관되게 수행한다. Quantum 소진, 더 높은 우선순위 준비, yield/block이 resched 요청을 만든다. 단일 CPU/8개 기준으로 Ready 상태 Aging 확인은 tick에서 간단히 처리할 수 있다.

### 3.3 Context Switch — 실행 상태가 어떻게 복원되는가?

기존 IRQ 핸들러는 pushad/popad/iretd와 비슷한 저장·복원 경로를 사용했다. Software Context Switch(소프트웨어 문맥 교환)는 그 경로를 활용하여 다른 프로세스가 저장해 둔 프레임으로 복귀한다. 별도의 Hardware Task Switching을 사용하지 않아 스케줄러가 실행 정책을 직접 제어할 수 있다.

![Context Switch와 System Call 시퀀스](uml/v0.4/06_sequence_schedule_syscall.svg)

1. PIT IRQ 또는 syscall/명시적 blocking 진입으로 CPU가 Interrupt Frame을 만들고 stub이 일반/segment 레지스터, vector 및 error code를 정규화한다. CPL 변경 여부에 따라 old SS/ESP가 있는지 구분한다.
2. 실행 중인 프로세스 A의 kernel ESP를 PCB에 저장하고 상태/Queue를 변경한다.
3. Scheduler가 다음 READY 프로세스 B를 선택한다.
4. CR3 및 TSS.ESP0를 B의 주소 공간/프로세스별 Kernel Stack(16KiB+guard)으로 바꾼다. IRQ EOI는 필요한 switch 이전 완료한다.
5. B의 저장된 kernel ESP/frame을 복원해 iret한다. 처음 실행하는 프로그램은 이 규약에 맞는 synthetic user frame을 생성한다.

Kernel blocking 또는 cond_resched는 kernel frame/continuation 규약에 맞춰 중단한 커널 함수를 이어서 실행한다. user frame과 혼동하지 않는다. user 진입 시 IF/IOPL/segment 검증, CLD 사용. Scheduler는 Context Switch의 메커니즘을, Process Service는 프로세스 생성/종료 정책을 담당한다.

### 3.4 안전 지점 선점과 Blocking Lock

단일 CPU에서도 Kernel A가 syscall 중 중단되고 B가 같은 자료구조를 수정하면 불변조건이 깨질 수 있다. 반면 커널에서 전혀 선점하지 않으면 긴 작업 중 다른 프로세스의 응답이 늦다. 그래서 A+안의 안전 지점 기반 제한적 선점을 택했다.

- User Mode는 PIT 기반 선점 가능.
- Kernel Mode에서는 need_resched를 설정하고, cond_resched 또는 syscall return에서 preempt_count=0, IRQ depth=0, 락 없음 및 자료구조 일관성 조건을 검사해 전환한다.
- 예를 들어 긴 파일 연산은 ATA 전송과 관련 락 반환을 완료한 지점에서만 선점을 허용한다.
- IRQ를 끄는 것과 선점 비활성화는 다르다. 임시 IRQ off는 IF 보존 후 복원하고, preemption disable은 스케줄링만 제한한다.

Blocking Lock은 락을 획득하지 못한 프로세스를 Wait Queue에 등록하고 BLOCKED로 전환하여 CPU를 다른 프로그램에 양보한다. 락 해제 시 대기자를 깨운다. Spin/Hybrid Lock은 도입하지 않는다. pre-scheduler 시에는 IRQ-save/restore 기반 임시 동기화를 사용하며, 스케줄러 도입 후 Blocking Lock 완성. IRQ/예외/panic 및 blocking 금지 구간에서는 lock wait 금지.

**Lost wakeup(깨우기 누락) 방지:** 조건을 확인하고 Wait Queue에 등록하기 전에 락이 풀리면 영원히 대기할 수 있다. 따라서 등록·block과 wakeup을 Scheduler/HAL IRQ-save primitive 아래 원자적으로 연결하고 wake 후 조건을 재확인한다. Scheduler는 공통 Blocking Lock을 역으로 호출하지 않는다. 파일/IPC 객체 역시 같은 atomic handshake 규약을 사용한다.

**Priority Inheritance(우선순위 상속, CV-06):** 낮은 우선순위 L이 락을 잡고 높은 우선순위 H가 기다릴 때, 중간 우선순위 M이 L을 계속 밀어내면 H도 실행되지 못한다. L에게 H의 우선순위를 직접 빌려주면 락 해제를 위한 L의 실행이 가능해진다. owner가 여러 락을 보유하면 직접 donation 최댓값을 사용하고 release/대기자 변경 시 재계산한다. Aging을 초기화해도 donation은 해제 조건까지 유지된다. 연쇄 상속/일반 deadlock 검출은 제외하고 락 획득 순서와 짧은 보호 범위를 유지한다.

### 3.5 Heap Allocator — 물리 프레임 할당과 무엇이 다른가?

Paging은 가상 주소를 물리 페이지에 연결하지만, 20바이트의 자료구조마다 4KiB 페이지를 새로 할당하면 공간이 낭비된다. Heap은 이미 확보된 영역 안의 빈 블록을 작게 잘라 재사용할 수 있게 한다. 커널 1MiB Heap과 사용자 프로세스별 private arena 안의 Heap은 동일 Segregated Free List 알고리즘으로 관리하되 메모리 영역과 동기화는 별개다.

**선택 이유(KD-06)**: First Fit 단일 리스트는 간단하지만 작은 요청이 큰 빈 블록까지 탐색할 수 있다. 크기별 그룹을 이용하면 필요한 크기의 그룹부터 탐색할 수 있고, Buddy처럼 모든 할당을 2의 거듭제곱으로 반올림할 필요가 없다. 대신 split/coalesce 뒤 블록을 올바른 class로 이동 관리해야 한다.

예를 들어 96B 요청은 적절한 class부터 First Fit으로 탐색한다. 더 큰 빈 블록만 있다면 정렬/헤더를 포함해 분할하고 나머지를 해당 size class에 다시 넣는다. 해제 시 인접 빈 블록을 header/boundary tag(또는 동등한 정보)로 식별하고 병합한 후 재분류한다. 실제 크기는 16B alignment 및 header를 감안한다.

- 16B payload/header 정렬. 크기 class 예시 [32,64,128,256,512,1024,2048,4096,large]는 구현 기본값, 가변 크기 블록이다.
- 그룹 내부 First Fit, 부족하면 큰 class 탐색. 나머지가 최소 header+aligned payload보다 작으면 분할하지 않는다.
- 커널 Heap Global Lock 사용: 최대 프로세스 수를 감안해 그룹별 동시 병합의 복잡성을 피한다.
- User Heap은 사용자 라이브러리에서 알고리즘을 재사용하며 프로세스별 독립, 사용자 thread 제외이므로 별도 커널 락은 필요하지 않다.
- header/magic/size/bounds/free flag 검증, 잘못된/이중 해제, overflow 및 고갈은 오류/null 반환. 커널은 사용자 Heap metadata를 신뢰하지 않는다. 1MiB private arena를 넘어서는 heap 확장은 제외한다.

## 4. System Call, Loader 및 User Shell (KD-05, CV-07/08)

### 4.1 사용자 프로그램이 어떻게 커널에 요청하는가?

현재 Kernel Shell은 커널 함수 자체를 호출한다. 그러나 Ring 3 User Shell에서 ATA나 Paging API에 직접 접근하게 하면 권한 격리의 의미가 없어질 수 있다. System Call은 커널이 허용하는 번호와 인수로 요청을 전달하고 결과만 받는 관문이다.

**선택 이유:** int 0x80을 사용하면 기존 IDT/Interrupt Frame 처리 방식을 재사용할 수 있다. 복잡한 파일/IPC 호출에서는 여러 레지스터에 인수를 나누는 것보다 하나의 구조체 주소를 넘기는 편이 일관된 API를 제공한다. 단, 구조체 내부의 포인터도 사용자가 조작할 수 있어 검증이 필수다.

#### read 요청 예시

1. User Library wrapper가 FD, buffer VA, length를 인수 구조체에 넣는다.
2. EAX에 syscall 번호, EBX에 구조체 VA를 넣고 int 0x80으로 호출한다.
3. CPU가 DPL3 interrupt gate를 통해 Ring 0으로 전환하며 TSS.ESP0를 사용한다. Entry가 Interrupt Frame을 저장한다.
4. L4 Dispatcher가 번호/ABI를 해석하고 L3 Memory Access/FS Service를 호출한다. 구조체는 커널 버퍼로 copy-in 후 FD 및 범위를 검증한다.
5. 실제 파일 접근은 L3 FS Service와 L2 Block Manager/B+ Tree를 통한다. 파일 읽기 결과를 사용자 출력 버퍼에 검증 후 copy-out하고, 결과 또는 음수 오류를 EAX에 담아 iret한다.

공통 ABI 계약: int 0x80 DPL3 interrupt gate, EAX 번호/결과, EBX 구조체 주소(인수 없으면 0). C fixed-width 타입(32bit pointer/address), versioned struct size 및 byte bounds를 검증한다. 내부 enum은 공통 음수 syscall error로 변환, 성공값은 nonnegative 또는 명세값이다. sysno 및 구조체를 공통 사용자 API 헤더(uapi)에 정의하며 실제 번호와 바이너리 데이터 배치(wire layout)는 구현 시 리뷰한다.

L3 Memory Access Service가 Paging Facade(페이지 매핑 공개 인터페이스)로 전체 user page 범위/권한/overflow/length/읽기·쓰기 권한을 검사한다. 문자열/구조체는 bounded kernel buffer로 복사하고 blocking 전에 입력을 snapshot한다. Shared Memory에 있는 인수는 다른 프로세스가 바꿀 수 있으므로 검증한 커널 사본만 사용한다. 출력 copy-out 시 재검증한다. FD/PID/IPC ID 권한/유효성 검사, kernel pointer 노출 금지, IRQ/exception path에서는 user-copy lock wait 금지.

### 4.2 제공할 System Call

| 그룹 | 필수 ABI 기능 | 비고 |
|---|---|---|
| process | getpid, exit, yield, sleep, get_ticks, spawn, wait_pid(nonblocking/target), ps snapshot | 최소 spawn/종료 대기만 필수, Unix fork/wait 선택 |
| file/console | open, close, read, write, create(또는 open create flag), delete, mkdir, listdir(이름/종류/크기), console_clear | 기본 FD 접근과 User Shell에 필요한 최소 범위; 나머지 내부 FS 연산 유지 |
| IPC | msg_create/send/receive/destroy, shm_create/attach/detach/destroy | sized args, mode 및 object ID/user VA 결과 |

### 4.3 독립 바이너리 적재와 User Runtime

사용자 프로그램을 커널 빌드에 포함하면 다른 프로그램을 실행할 때마다 커널을 다시 링크해야 한다. 독립 바이너리를 디스크에서 읽고 적재하는 방식으로 이 문제를 해결한다. ELF Loader 전체는 개발 범위가 커지므로 최소 헤더를 사용해 필요한 정보만 명시한다.

제안하는 최소 헤더는 magic/version, entry offset, text/data file ranges, memory/BSS ranges, total size를 포함한다. 실제 wire format은 구현 전 확정한다. Loader는 길이/overflow/overlap/alignment와 1MiB 예산을 검증한 후 code/data를 page boundary에 맞춰 적재하고 BSS를 0으로 만든다. User Stack 16KiB와 제안 4KiB guard 역시 private 1MiB 안에 배치하고 남는 공간을 heap으로 사용한다. argc/argv와 초기 user frame을 준비하고 READY 상태로 공개한다. PID 공개는 READY commit 이후이며 파일 읽기 실패 시 미공개 PCB/arena/PD를 반환한다.

공통 Make/linker, user start shim(main→exit), syscall wrappers, malloc/free, 기초 printf, strlen/memcpy를 user runtime으로 제공한다. 임의 ELF 파싱은 제외한다.

### 4.4 Shell, foreground와 파일 디스크립터

사용자가 명령을 입력하는 Shell 자체도 하나의 Ring 3 프로세스로 실행한다. Kernel Shell은 초기 및 디버그용으로 유지하여 User Shell이 고장 났을 때 원인을 확인하기 쉽게 한다.

예를 들어 run test.bin을 입력하면 Shell이 spawn을 요청하고 자식 프로그램이 종료될 때까지 대기한다. 콘솔 입력은 foreground PID에 전달되며, 프로그램이 정상 종료하거나 사용자 fault가 나면 Shell로 입력 소유권이 반환된다. run test.bin &의 경우 Shell은 즉시 prompt로 복귀하며 종료 기록을 비동기적으로 회수한다.

FD table은 프로세스당 16개. 기본값으로 0/1/2를 콘솔 입출력/오류 출력에 예약하고 나머지를 파일에 사용한다. write/read는 FD에 따라 대상을 구분한다. read(0)는 foreground만 가능하며 background는 E_NOT_FOREGROUND를 받는다. L3 Console/Process Service가 소유권 복귀를 조정한다.

**명령 처리 흐름:** 입력 버퍼(256B, NUL 포함 기본값) → Tokenizer(quote/space) → Parser(최대 16 argv, 옵션, ;, &, &&, ||) → Executor(내부 명령 또는 spawn). 조건부 명령은 이전 exit status를 사용한다. Syntax 오류는 실행 전에 검출하며, 복합 background 조건 문법은 의미 모호성 방지를 위한 기본값으로 거절한다. 리다이렉션/history는 선택, Pipe/Job Control 제외. ls -l은 listdir metadata를 사용하며 절대/상대 경로(기본 cwd root, chdir 필요시 추가 검토)를 지원한다. Kernel Shell 기존 help/clear/version/echo 유지 및 prompt 구별.

## 5. 파일 시스템 (KD-07/08, CV-09)

### 5.1 파일 이름이 어떻게 물리 디스크의 데이터로 연결되는가?

파일 시스템은 이름, 파일 크기와 내용을 디스크 블록에 저장하는 방법을 정의한다. 사용자 프로그램은 파일 이름이나 FD로 접근하지만 ATA는 그 이름을 알지 못하고 섹터 번호만 읽거나 쓴다. 따라서 File System Service, Inode, B+ Tree, Block Manager, ATA를 분리했다.

**단순 Inode 구조를 선택한 이유:** 고정 파일 테이블에 이름과 데이터까지 전부 결합하면 디렉터리 구조와 파일 메타데이터가 뒤섞인다. Directory Entry가 이름→Inode 번호를 저장하고 Inode는 실제 파일 크기/종류/Tree Root를 저장하도록 구분하면 디렉터리 탐색과 데이터 블록 탐색의 책임이 명확하다. Block Group이나 링크·접근 권한의 완전한 구현은 이번 범위에서 제외하여 복잡성을 제한한다.

![Storage/IPC 클래스 모델](uml/v0.4/07_class_storage_ipc.svg)

예를 들어 /docs/test.txt의 오프셋 5000의 바이트를 읽는다면 다음과 같다.

| 단계 | 작업 | 결과 예시 |
|---|---|---|
| 1 | 루트 디렉터리에서 docs 검색 | docs의 Inode 번호 |
| 2 | docs에서 test.txt 검색 | 파일 Inode 3 |
| 3 | Inode 3에서 파일 크기와 root 확인 | B+ Tree root block |
| 4 | offset / 4096, offset % 4096 | 논리 블록 1, 블록 내부 offset 904 |
| 5 | B+ Tree에서 논리 블록 1 검색 | 예시 물리 블록 221 |
| 6 | Block Manager가 섹터 번호로 변환 | 시작 섹터 221 × 8 = 1768 |
| 7 | ATA HAL에서 8개 섹터 읽기 | 4KiB 블록에서 904 offset부터 데이터 추출 |

예시 블록 번호는 설명용이다. 실제 값은 Bitmap 할당 및 B+ Tree 매핑에 따라 달라진다. FD가 이미 열려 있다면 매 read마다 경로 탐색을 반복하지 않고 FD의 Inode 참조와 offset을 사용한다.

### 5.2 디스크 구조와 자원 관리

64MiB의 별도 FS image를 사용한다. 부팅 이미지와 다른 virtual ATA device를 지정/검사하여 파일 작업이 부팅 코드를 덮어쓰지 않도록 한다. 파일 시스템 블록 4KiB, 총 16384개; ATA sector 512B이므로 블록당 8개 섹터다.

| 디스크 논리 영역 | 역할 |
|---|---|
| Superblock | magic/version/block size/total blocks/inode count/root inode/bitmap·table 위치/dirty flag, mount 범위·중첩 검사 |
| Inode Bitmap | 64 bits(8B), 최소 1 block 예약, reserved semantics |
| Block Bitmap | 16384 bits(2048B), 최소 1 block 예약, metadata blocks 사용 표시 |
| Inode Table | 최대 64개, fixed record(제안 128B → 2 blocks), type/size/tree root/version, link/permission optional |
| Data/Tree Blocks | 나머지 4KiB 블록, Bitmap First Fit 할당 |

예시 배치(구현 기본값, wire endian LE): block0 superblock, block1 inode bitmap, block2 block bitmap, block3–4 inode table, block5–16383 data. 실제 stride/포맷 버전 일치 및 범위를 검증한다. Root는 64개 Inode에 포함. Directory Entry fixed record(제안 inode number/type/name length+31B 이름/NUL), duplicate 검사 및 부모 경로 탐색. 디렉터리도 inode/data block 사용; . 및 .. 는 경로 해석으로 처리 가능, 루트 상위 접근 금지. 열린 파일 삭제는 busy 기본값, 비어 있지 않은 디렉터리 삭제 거절. rename/move 선택.

### 5.3 왜 B+ Tree를 사용하며 무엇을 단순화했는가?

파일 데이터 블록이 디스크에 연속적으로 배치된다는 보장은 없다. 논리 블록 번호의 범위에서 물리 블록 위치를 찾는 인덱스가 필요하다. B+ Tree는 많은 블록 매핑을 정렬된 노드로 탐색할 수 있어 DB 프로젝트에서 배운 구조를 실제 파일 저장에 적용하기 좋은 방식이다. Direct block 배열만 쓴다면 큰 파일을 지원할 때 Inode 크기나 별도 인덱스를 변경해야 한다.

예를 들어 Leaf에 다음 매핑이 기록될 수 있다.

| Logical block | Physical block |
|---:|---:|
| 0 | 120 |
| 1 | 221 |
| 2 | 180 |

Inode가 Tree Root를 가리키며 내부 노드 separator는 오른쪽 child subtree의 최소 key, child pointer는 k+1개, Leaf key/value는 논리/data block, Leaf next pointer는 순차 조회/검증에 사용한다. 노드 크기 4KiB, header(type/key_count), fixed arrays; 실제 capacity는 wire size로 계산한다.

기본 연산은 아래와 같다.

- Search: root에서 separator를 따라 leaf 탐색.
- Insert/Split: 중복 map은 거부하거나 명시 갱신; 신규 node 할당/초기화 뒤 parent/root 공개. split 이후 모든 leaf 깊이 유지.
- Delete: key 삭제 후 부모 separator 갱신. 비어 있지 않은 저점유율 노드와 nonroot internal 1-child를 허용, 완전히 빈 subtree 제거 시 parent pointer 및 leaf next 갱신. Root가 1 child인 경우만 축소하여 깊이 유지, 마지막 leaf 제거 후 root NONE.
- 파일 전체 삭제는 Tree traversal로 블록 반환, duplicate/loop/out-of-range 검사.

**설계 trade-off(KD-08):** Redistribution/Merge를 생략하므로 빈 공간이 늘어날 수 있지만 복잡한 삭제 재균형과 여러 디스크 노드 갱신을 줄인다. 최소 점유율을 지키는 완전한 일반 B+ Tree가 아니라 그 조건을 완화한 변형이다. 검색 정합성, 정렬, leaf 깊이는 유지한다. 파일별 Lock 및 Block Manager 계약으로 수정/rollback을 보호하며 디스크 전체 원자성은 보장하지 않는다.

### 5.4 ATA, Cache와 동시 파일 접근

Polling PIO(Programmed I/O)는 CPU가 ATA 상태를 확인하며 I/O 포트로 직접 전송하는 방식이라 DMA/IRQ driver보다 구현이 간단하다. device·LBA range 및 status/BSY/DRQ/ERR/DF, timeout/flush 실패를 구분해야 한다. 다중 프로세스가 서로 다른 파일에 쓰더라도 같은 ATA 장치에 명령을 동시에 제출하지 않도록 전송 락으로 직렬화한다.

작은 Write-through Cache(쓰기 즉시 하위 장치에 반영; 기본값 제안 8 blocks, LRU/clock 정책은 추후 확정)는 반복되는 Tree/메타데이터 읽기를 줄이고 쓰기 지연 없이 디스크로 즉시 반영한다. Cache slot을 보호하고 디스크 실패 시 캐시 항목을 무효화한다. Write-back처럼 나중에 쓰는 방식은 이번 범위에서 제외한다.

**파일별 Lock을 쓰는 이유:** 파일 A와 B가 관련 없는 데이터를 다루면 전체 File System을 함께 잠글 필요가 없다. 반면 새 블록을 할당할 때는 공용 Bitmap 및 metadata 보호가 필요하다.

- 다중 파일/dir의 락은 inode 번호 오름차순 → metadata → block/cache → ATA 순, 역방향 금지. ATA는 최하위.
- file/dir lock은 파일 내용 및 Inode/이름 참조, 공용 metadata lock은 bitmap/할당/공개 상태를 보호.
- open-file offset/flags는 FD table/open-file 객체에서 관리, append는 inode lock 아래 EOF를 사용.
- 장치/CACHE/metadata는 필요한 구간만 직렬화하고 긴 파일 연산의 안전 지점은 전송 및 관련 락 반환 이후.
- 정상 실패 시 가능한 rollback 또는 명시적 partial byte count 반환, 성공 반환 시 디스크와 Cache 갱신 순서 일치.

![파일 IO 시퀀스](uml/v0.4/08_sequence_file.svg)

### 5.5 일관성과 재부팅 — Journaling 없이 무엇을 보장하는가?

파일 확장 중 Bitmap에서 블록을 확보하고 B+ Tree에 새 블록 포인터를 추가하는 도중 갑자기 전원이 꺼질 수 있다. 새로운 트리 노드의 기록을 마치기도 전에 부모 참조가 디스크에 저장되면 잘못된 블록을 따라갈 가능성이 있다. Write-through Cache도 여러 블록 변경을 하나의 원자적 작업으로 만들지는 못한다.

따라서 새 데이터·노드 초기화 및 bitmap 예약 후 참조를 공개하고, 삭제는 참조 제거/flush 뒤 bitmap을 free 처리한다. operation 동안 dirty flag 설정/필요 flush, 정상 완료 후 clean. I/O 실패는 가능한 rollback하고, 복구 실패/손상 시 RO 또는 mount 거부. 장치의 write flush 및 순서가 필요하다.

Mount 검사: magic/version/bounds, root reachable, dir/inode/block reference, Tree 정렬/separator/leaf 깊이/loop/중복 소유, Bitmap 대조. 전부 순회에 성공하고 확실히 미참조인 블록 누수만 회수한다. 모호한 소유권 충돌/읽을 수 없는 메타데이터는 임의 수정하지 않고 RO 또는 안전 정지. 전원 차단 원자성/데이터 복원을 보장하는 Journaling은 제외한다. FS format/mount는 별도 개발 이미지에 한정하며 기존 이미지를 자동 포맷하지 않는다.

## 6. IPC (KD-09, CV-10)

독립 프로세스가 서로 다른 Page Directory를 사용하는 이유는 상대 프로세스의 메모리를 직접 읽지 못하게 보호하기 위해서다. 그 대신 의도적으로 데이터를 주고받을 수 있는 두 가지 메커니즘을 제공한다.

| 방식 | 동작 | 사용 예 |
|---|---|---|
| Message Passing | 커널 Queue에 데이터를 복사하고 다른 프로세스에 전달 | 작은 제어 메시지, 작업 완료 통지 |
| Shared Memory | 여러 주소 공간에 동일한 물리 페이지 매핑 | 공동 데이터 버퍼, 반복적인 큰 데이터 접근 |

**IPC Object Manager를 선택한 이유:** PID 소유의 전용 Queue에 자원이 종속되면 생성자 종료 직후 다른 프로세스가 사용하는 공유 자원을 제거하기 쉽다. 독립적인 커널 객체로 관리하면 여러 프로세스가 같은 Queue/SHM을 사용하는 동안 객체 수명을 따로 관리할 수 있다. 범용 Handle 객체 시스템까지 확대하지 않고 이번 목표에 필요한 IPC 객체만 관리한다.

### 6.1 Message Queue — 메시지가 없으면 어떻게 기다리는가?

A가 B와 같은 Queue에 접근한다는 전제에서, B가 먼저 receive를 호출했으나 Queue가 비었다면 B는 Wait Queue에 등록되어 BLOCKED된다. A가 send하면 사용자 buffer 내용을 커널 사본에 복사해 Queue FIFO에 넣고 B를 깨운다. B는 READY가 되고 다시 실행될 때 Queue 조건을 확인하여 메시지를 꺼낸다.

Queue Pool 16개 × Queue당 메시지 16개 × 256B payload = 64KiB payload 및 길이/상태/대기 메타데이터. 최대 크기/Queue 상태를 검증하며, send/receive는 blocking 또는 nonblocking E_AGAIN 정책을 지원한다.

객체 ID는 slot+generation 기본값(재사용 stale 방지, wrap 충돌 검증). 전체 table 소유/참조 및 object별 Lock. Queue 변경과 대기 등록은 atomic, 상태 변경 전 입력 snapshot/copy-out 시 검사. create/acquire/destroy 및 호출/연결별 참조를 관리(정확한 wire/API 형태는 구현 시 명시). Destroy pending이면 신규 acquire/send/receive를 제한하고 삭제/프로세스 종료 시 관련 대기자를 깨워 오류를 알려 준다. 마지막 참조 이후 slot을 반환한다. 프로세스별 소유/사용 ID를 추적하고 owner/handle 검증을 한다. 별도 완전한 파일권한 모델은 대상이 아니다.

### 6.2 Shared Memory — 왜 여러 주소가 같은 RAM을 가리킬 수 있는가?

A와 B는 서로 다른 PD를 갖지만 각 Page Table이 물리 프레임 0xC00000을 가리키도록 설정할 수 있다.

| 프로세스 | 공유 VA (예시) | Physical address |
|---|---|---|
| A | 0x40200000 | 0xC00000 |
| B | 0x40201000 | 0xC00000 |

두 프로그램의 VA가 서로 달라도 쓰는 물리 페이지가 같으므로 A가 기록한 데이터를 B가 읽을 수 있다. 데이터가 복사되는 Message Passing과 달리 Page Table을 이용해 공유한다. 사용자 프로세스의 독립 arena와 별도의 shared window에 매핑한다.

SHM Pool 256KiB, 64×4KiB frame bitmap, zero-before-publish/reuse. Descriptor 정적 capacity 제안 16개. create는 size를 ceil(page)로 계산, noncontiguous physical slots 허용. attach는 프로세스 shared window에서 빈 영역에 U/S=1 RW 페이지를 매핑하고 실제 attachment 수에 ref count를 맞춘다. 부분 map 실패 시 rollback.

**수명 관리(CV-10):** A(생성자)와 B가 attach한 객체에서 A가 destroy를 호출하면 삭제 요청만 기록하고 신규 attach를 거절한다. 이후 A가 detach해도 B는 기존 메모리를 사용할 수 있다. 마지막 B가 detach하여 ref=0이며 destroy pending일 때 unmap/CR3 동기화 완료 후 물리 프레임 회수, zero-on-reuse. 소유 프로세스 종료 시 destroy-request + 자신의 detach를 수행하되 다른 프로세스의 매핑은 유지한다.

커널은 객체 및 mapping의 동시성만 보호한다. 공유 데이터 자체를 동시에 수정하면 사용자 프로그램의 protocol/message signaling이 필요하다. 별도 사용자 mutex API는 필수 아님. ID/VA/size 검증, SHM object lock→Paging Facade, PTM은 IPC를 역호출하지 않는다.

![IPC 시퀀스](uml/v0.4/09_sequence_ipc.svg)

## 7. 오류·보호 및 공통 인터페이스

### 7.1 어디까지 복구하고 어디서 정지해야 하는가?

운영체제의 오류를 모두 동일하게 처리하면 작은 실수에도 전체 시스템이 멈추거나, 반대로 커널 메모리가 손상됐는데 계속 실행하여 상태를 악화시킬 수 있다. 오류 범위에 따라 정책을 분리한다.

| 오류 | 처리 | 이유 |
|---|---|---|
| 잘못된 사용자 인수, FD, 객체 ID 또는 자원 고갈 | enum/음수 syscall error 반환 | 관리 가능한 오류이므로 시스템을 멈출 필요 없음 |
| 사용자 프로그램의 보호 위반/예외 | CPL3 진단→mark terminate→switch→정상 context에서 reap | 해당 프로그램만 종료, 다른 프로그램 보호 |
| 커널 Page Fault 또는 불변조건 파괴 | CPL0 kernel_panic | 손상된 커널은 계속 사용할 수 없음 |
| Kernel Stack 고갈로 일반 예외 경로도 실패 | Double Fault 전용 TSS/Task Gate/비상 Stack 진단 후 정지 | 기존 Stack에 프레임을 더 쌓을 수 없을 수 있음 |
| 파일 시스템 심각한 손상 | RO 또는 안전 mount 거부 | 판단 불가능한 데이터 손상을 자동 수정하지 않음 |

Page Fault 진단은 CR2, error code, EIP 및 fault CPL을 기록한다. user-copy는 사전 검사/정상 errno 반환 경로이며, kernel fault를 사용자 fault로 잘못 분류하지 않는다. DF 비상 TSS는 일반 context switching에 쓰지 않는다. Stack guard/DF 진입은 QEMU에서 별도 시험한다.

### 7.2 공통 로깅과 오류 규약

kernel_panic(reason, frame)은 IRQ disable 후 안전한 최소 VGA/Serial 출력 및 halt를 수행한다. DEBUG/INFO/WARN/ERROR level과 모듈 tag를 붙여 어느 서브시스템의 문제인지 확인하기 쉽도록 한다. 로그는 bounded formatting을 적용하고 IRQ/panic에서 blocking/heap/FS를 호출하지 않는다.

모듈별 enum, 사용자 입력/권한 검증, segment/IDT DPL/Ring0 I/O 권한, 락 획득 순서, IRQ blocking 금지, stale 참조 금지 및 cleanup 순서는 선택적인 설명이 아니라 공개 인터페이스 계약이다.

### 7.3 내부 설계 시나리오 (SRS Use Case와 구분)

다음은 사용자 목표 자체가 아니라 OS 내부의 기술 메커니즘이다. SRS의 기능 요구사항은 그대로 유지한다. AD에서는 설계 메커니즘을 설명하고, 검증 추적은 Test Plan에서 관리한다.

| 내부 시나리오 | 설계의 목적 | 관련 설계 절 |
|---|---|---|
| IS-01: Page mapping / release | 프로세스 또는 IPC 요청에 필요한 매핑 생성 및 안전한 회수 | §2.3~2.4 |
| IS-02: Syscall entry / protection fault | 검증된 사용자 요청 전달 및 권한 위반 처리 | §4.1, §7.1 |
| IS-03: Heap allocate / free | 사전 확보된 영역 내 작은 블록의 재사용 및 고갈 처리 | §3.5 |
| IS-04: Context Switch / Lock wait | 실행 문맥 저장, 대기 및 Wakeup, 안전 지점 선점 | §3.2~3.4 |
| IS-05: B+ Tree / Block IO | 파일 논리 블록의 물리 주소 탐색 및 metadata 일관성 | §5 |

검증 시나리오 및 테스트 식별자는 [Test Plan의 내부 설계 시나리오 추적표](TEST_PLAN_v0.4.md#3-내부-설계-시나리오-추적)로 분리한다.

## 8. UML 인덱스

- [통합 아키텍처 구조도](uml/v0.4/11_integrated_architecture.svg): 전체 계층, 컴포넌트와 주요 요청/이벤트/협력 관계
- [자원 소유권](uml/v0.4/12_resource_ownership.svg): 관리자와 내부 상태, 유효한 참조 및 회수 관계
- [부팅 및 초기화](uml/v0.4/13_boot_initialization_architecture.svg): 일회성 제어 인계, 전달 데이터, 초기화 의존 관계
- [간략 Architecture Overview](uml/v0.4/00_architecture_overview.svg): 시스템·계층·하드웨어 경계의 개요
- [Use case](uml/v0.4/01_use_case.svg), [Component](uml/v0.4/02_component.svg), [Deployment](uml/v0.4/03_deployment.svg)
- [Class — Memory/Process](uml/v0.4/04_class_memory_process.svg), [Class — Storage/IPC](uml/v0.4/07_class_storage_ipc.svg)
- [Sequence — Boot](uml/v0.4/05_sequence_boot.svg), [Sequence — Scheduling/Syscall](uml/v0.4/06_sequence_schedule_syscall.svg), [Sequence — File IO](uml/v0.4/08_sequence_file.svg), [Sequence — IPC](uml/v0.4/09_sequence_ipc.svg)
- [State machine — Process](uml/v0.4/10_state_process.svg)

## 9. C&C 추적

[SRS FR/NFR 및 UC](SRS_v0.4.md)에서 기능/완전성 정의; 이 AD §2~7이 설계 책임을 연결. [결정 이력](DECISIONS_v0.4.md)에 KD/SD/CV 및 superseded 항목 명시. 신규 기본값은 최종 수치와 별도 표시했다. CV-03 권한 보호의 설계 계약은 §2.3, 시험 항목은 별도 Test Plan에서 관리한다. PT 예산은 특정 제안 배치를 기준으로 계산했으며 런타임 실제 사용 검증이 필요. CV-06 단순 상속은 연쇄 blocking 해결을 보장하지 않는다. CV-09 crash atomicity는 제외. 문서 내 그래프 및 표는 목표 설계이며 기존 코드와 구별한다.

## 10. 검증 문서와의 연결

AD는 시스템 구조, 구현 계약, 모듈 책임과 설계 시나리오를 정의한다. 시험 계획(기대 결과, 방식, 단계별 완료 기준)은 [Test Plan v0.4](TEST_PLAN_v0.4.md)에서 관리한다. 설계 설명 중의 권한 검사, 불변조건, 실패 처리 등은 제품의 동작을 정의하므로 이 문서에 남긴다. 실제 실행 결과는 검증 기록과 구분한다.
