# ToyOS 아키텍처 및 설계 명세서 (AD) v0.4

2026-12-23 | 32-bit x86, BIOS/QEMU, C/NASM | [SRS v0.4](SRS_v0.4.md) · [결정 이력](DECISIONS_v0.4.md) · [UML 목록](uml/v0.4/README.md)

이 문서는 목표 아키텍처와 구현 계약이다. KD/SD/CV로 승인된 정책은 규범이며, 아래 **기본값/제안**으로 표시한 구체 주소·ABI 번호·구조체 배치 등은 구현 검증에 따라 조정할 수 있다. 수치 변경이 기존 합의의 범위를 바꾸면 별도 리뷰한다. v0.3 코드/시험은 그대로 보존; 이 커밋은 문서만 갱신한다.

## 1. 컴포넌트 및 의존성 (KD-10)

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

의존성은 인접 하위 공개 API만, 동일 계층은 DAG, 기능 그룹은 추가 계층이 아니다. 초기화 composition/assembly hardware entry는 런타임 상향 API 호출이 아닌 명시적 경계: 부팅 composition이 L4 entry 주소를 IDT 초기화에 전달하고 L2는 L4를 호출하지 않는다. L4는 L2에 직접 접근하지 않고 L3 Memory Access/Process/FS/IPC Service를 경유한다. L3 FS Service는 동일 계층 Process Service를 역호출하지 않고 FD/자원 조회는 L2 공개 API를 사용. Lock Manager → Scheduler, Scheduler → HAL Atomic/IRQ; 역방향 의존 금지. B+ Tree → Block Manager → ATA HAL; Block Manager는 Tree/FS를 호출하지 않는다. IPC Core → Paging/Lock Manager; Paging은 IPC를 호출하지 않는다. 예외 경로는 L2에서 fault record/terminated 상태를 남기고 Scheduler로 전환; L3 Reaper가 정상 실행 문맥에서 회수한다. 로그는 L2 Console/HAL을 사용하며 panic 경로에서 Blocking Lock/Heap/FS를 호출하지 않는다.

소스 배치 제안: `src/boot`, `src/l1_hal`, `src/l2_core/{memory,process,sync,storage,ipc,interrupt,console}`, `src/l3_services/{process,fs,ipc,console}`, `src/l4_syscall`, `user/`. 현재 flat 디렉터리는 구현 단계에서 빌드/의존성 검사와 함께 점진 변경. 역사적 ASM/이미지는 유지하되 현재 테스트 증거로 사용하지 않는다.

## 2. 배포, 부팅과 주소 배치 (CV-01/02/03/05)

![Deployment diagram](uml/v0.4/03_deployment.svg)

### 2.1 Boot contract

현재 main은 boot 32KiB + kernel 40KiB(80 sectors, LBA64)이며 Makefile/Linker/DAP 세 군데에 제한 존재. 새 목표는 고정 상한 확대 및 Stage 2 BIOS EDD 분할 읽기. **구현 기본값 제안:** raw kernel 상한 256KiB (512 sectors), 기존 0x10000 물리 적재 주소/LBA64 유지, 64KiB DMA 경계 및 BIOS EDD 전송 범위 이내로 읽기(예: 64 sectors씩). 부트 1단계가 2단계를 적재하고, 2단계가 E820 수집/검증 및 커널 적재를 수행. 각 read 실패 검출, 실제 산출물 상한 초과 시 build 실패; kernel end/guard 불변조건을 linker ASSERT로 확인. 실제 EBDA/BIOS 예약, E820 실패/겹침, A20 확인 필요. 256KiB는 승인된 B안의 구현 기본값이지 기존에 사용자가 승인한 수치가 아니다. 현재 코드는 이 새 상한을 아직 구현하지 않는다.

부팅 순서: BIOS→stage1→stage2(E820/EDD/A20)→GDT→protected mode→entry(BSS zero)→GDT/TSS/IDT/예외 gate→paging/CR0.PG→kernel RO/WP→Heap/Pool→IRQ/PIT→커널 Shell/서비스 준비→FS mount→user launcher. 초기 Ring 0 Stack 유지. 사용자 프로그램 시작 이전에 TSS ESP0/SS0와 DPL3 syscall gate 준비. Double Fault(i386) 전용 TSS + Task Gate + 비상 stack, 별도 진단 경로; 일반 task switching 용도로 쓰지 않는다. 사용자 mode 진입 이전 IF/IOPL 및 세그먼트 설정 검증.

![Boot sequence](uml/v0.4/05_sequence_boot.svg)

### 2.2 물리 메모리 배치 (기본값 제안; E820 및 linker로 검증)

| 물리 범위 [start,end) | 용도/조건 |
|---|---|
| 0x7C00–0xFC00 | 기존 bootloader/stage2 및 잔존 GDT, 실제 참조 페이지 보존 |
| 0x10000–0x50000 | raw kernel 상한 256KiB (새 목표); .text/.rodata/.data 실제 끝은 linker 산정 |
| kernel file end–0x8B000 | .bss/기타 초기 정적 영역; guard 이전 종료 보장, 큰 배열은 상위 NOLOAD로 이동 |
| 0x8B000–0x8C000 | 초기 kernel stack guard 미매핑 |
| 0x8C000–0x90000 | 초기 kernel stack 16KiB |
| 0xB8000–0xB9000 | VGA text page, RAM이 아닌 MMIO 별도 허용 |
| 0x100000–0x200000 | PD/PT NOLOAD와 Metadata/PCB/정적 IPC 및 작은 관리 구조 예약; 실제 stride/끝 확인 |
| 0x200000–0x300000 | kernel heap 1MiB |
| 0x300000–0x400000 | 프로세스별 kernel stack 8 × (16KiB + guard 4KiB), idle/DF 비상 stack/guard 예약; 나머지 미사용 |
| 0x400000–0xC00000 | private user physical arenas 8 × 1MiB |
| 0xC00000–0xC40000 | Shared Memory Pool 256KiB, 64 × 4KiB |

기준 32MiB QEMU RAM; 위 배치는 16MiB 미만 예약 공간을 포함하되 필요한 페이지만 identity map. E820에서 usable type 및 전체 영역 교차검증; ROM/EBDA/MMIO 임의 RAM으로 취급 금지. boot memory map buffer는 다른 객체와 겹치지 않고 BSS zero 전에 보존(주소는 stage2 실측/링커로 확정). .paging/대형 구조/heap/arenas는 NOLOAD 또는 명시 영역; 파일 길이와 RAM 점유 혼동 금지. Guard는 모든 주소 공간의 해당 kernel stack 영역에서 미매핑; supervisor alias를 통해 해당 guard를 우회 매핑하지 않는다. 초기 stack 및 DF TSS/stack은 모든 주소 공간의 공통 Kernel mapping에 존재한다. DF TSS의 CR3는 검증된 kernel directory를 사용; 비상 환경은 일반 allocator/lock을 사용하지 않는다.

### 2.3 가상 배치 및 Table 예산

- non-PAE 4KiB page, PD/PT 각각 1024 entry×4B; VA[31:22]/[21:12]/[11:0]. PD pool 9×4KiB + PT pool 32×4KiB = 164KiB (락/metadata 별도). 커널 PD 1, 사용자 PD 최대 8(사용자 Shell 포함), Idle은 kernel PD 사용. private VA 시작 **제안** 0x40000000, private 1MiB, shared window 0x40200000–0x40240000. 두 window 같은 4MiB PDE 구간에 있으며 guard/미사용 페이지 미매핑.
- Kernel identity aliases: 사용자 backing frames 포함 필요한 영역은 supervisor-only로만 접근(적재/copy-in-out). 동일 물리 프레임의 사용자 VA alias 권한은 개별 설정. 커널 코드/rodata RO, data/stack RW, CR0.WP 적용; 사용자 코드 RO, user data/heap/stack RW, U/S는 PDE/PTE 모두 검사. 비 PAE i386에 NX 없음, 실행 금지를 보장하지 않음. 공유 영역은 별도 mapping, private 1MiB 밖.
- 4개 이하 kernel identity PT(0~16MiB 필요한 페이지) + 각 프로세스 1개 private/shared-window PT(8개) = 최대 12개 기본 예산, 20개 여유. 커널 PDE 추가 시 예산 다시 산정; map은 32개 고갈을 정상 오류로 처리. 테스트로 범위/점유 확인. PD와 PT는 별도 pool. NOBITS를 읽기 길이에 포함하지 않는다.

### 2.4 PTM 불변조건과 lock

Metadata: used/reserved 상태, pde_index, present_count, owner_kind(KERNEL_SHARED 또는 PRIVATE)/address_space_id, directory_ref_count(실제 Present PDE 수). private ref=1, 공유 커널 PT는 kernel PD 및 모든 활성 PD가 ref. free는 ref=0, present_count=0; 공유 PT 수정은 동일 Table Lock 사용. PD 생성/공유 PDE 갱신/PD 제거는 Global Pool Lock에서 직렬화하여 신규 PD가 변경을 누락하지 않게 한다. 공유 PDE 추가 public 전 PT 초기화→모든 PD 갱신→ref 동기화, 실패 시 publication rollback. 사용자 PT 반환은 PDE 제거/필요 CR3 reload 후 free; shared 회수는 모든 PD 참조 제거 후에만 가능. 비활성 PD는 다음 CR3 load로 flush. 단일 CPU, PGE/global pages 미사용, shootdown 없음.

Global Pool Lock (1) → Directory별 Region Lock (9×8; Region=PDE/128) → Table Lock (32). 일반 변경 G→R→G 반환→T→R 반환→수정/동기화→T 반환. 구조 변경 G→해당 PD R→T, 모두 보유 후 공개/회수. 여러 PD의 공유 PDE 변경은 G 아래 PD slot 순(동일 레벨 락 순서 결정), 관련 R→T; 조기 반환하지 않는다. 하위 락 보유 중 상위 락 재획득 금지, 반환 후 재시도/검증. 기존 유효 map을 덮어쓰지 않음, 명시적 remap 및 empty release. enum OK/INVALID_ARG/POOL_EXHAUSTED/ALREADY_MAPPED/NOT_MAPPED/TABLE_NOT_EMPTY, ownership/permission/busy 추가 필요 시 enum 확장. IRQ/exception path에서 lock 취득/복구 작업 금지.

![Memory/process class diagram](uml/v0.4/04_class_memory_process.svg)

## 3. 프로세스, Heap, 스케줄러 및 Lock (KD-02/03/04/06)

PCB Pool 정적 8개, Free List, 독립 monotonic PID(rollover 충돌 검사: live+종료 기록). User Shell도 8개에 포함, Idle 및 초기 Kernel Shell은 별도 kernel contexts; User Shell 준비 후 foreground 소유권 전환, Kernel Shell은 초기/명시 디버그 경로, 동시에 키 입력 경쟁하지 않음. 각 PCB: PID/parent, state, base/effective priority, CPU/Ready 누적 tick, switch count, saved kernel ESP, PD/stack/arena refs, FD[16], IPC refs, wait reason. NEW→READY→RUNNING↔READY/BLOCKED→TERMINATED. 자식 완료 정보는 실행 자원과 분리된 bounded record(기본값 제안 16개, spawn 시 예약, 고갈 반환, wait_pid 소비; background reap는 nonblocking query). 프로세스 종료/fault: mark terminal→switch off stack/CR3→reaper가 FD/IPC, user/private PT, stack/arena, PCB 회수→exit record 공개/깨움. 부모 종료 시 남은 child/record는 reaper에 위임, live 참조 방지. 종료 코드/peek 규약 구체화 필요.

Scheduler: ready FIFO 8개 (0~7, 7 최고; 동일 우선순위 tail 삽입), 200Hz 명목 5ms, 20 ticks/quantum, Ready 대기 60 ticks마다 aging +1 상한 7. eager aging check 단일 CPU/8개. CPU 실행 시작 시 aging boost 리셋; effective=max(기본+aging, direct lock donation) 범위 clamp, donation은 락 해제/대기 변경 때 재계산. 큐 이동은 기존/새 priority 및 FIFO 순서 일관성 유지. 기본 aging과 누적 ready 통계 별도; quantum 소진/높은 우선순위 ready/명시 yield/block에서 resched. 사용자 모드는 선점 가능; 커널 모드는 need_resched 설정, 안전 지점(cond_resched: preempt_count=0, IRQ depth=0, 락/불완전 상태 없음) 또는 syscall return에서 스케줄. Blocking은 명시적 전환, 큐 등록과 block/wake를 IRQ-save로 원자화하여 lost wakeup 방지. Scheduler는 공통 Blocking Lock을 사용하지 않고 HAL IRQ/atomic과 자신의 큐 상태만 사용. Idle은 `hlt` + IRQ enable로 wakeup 경합 방지. PIT EOI는 IRQ dispatcher 책임이며 Context Switch 전에 완료.

Software Context Switch: 정규화된 Interrupt Frame에 일반 레지스터/segment/CPU push(frame/error/vector) 보존. IRQ/syscall 진입 시 CPL에 따라 old SS/ESP 유무 구분. 프로세스별 Kernel Stack 16KiB+guard, saved ESP와 CR3, TSS.ESP0 갱신 후 대상 frame을 복원·iret; 새 프로세스는 synthetic user frame 생성. 커널 blocking/cond_resched는 같은 복원 규약에 맞춘 kernel frame/continuation을 사용하며 user frame과 혼동하지 않는다. 사용자 진입 시 IF/IOPL/segment 검증, CLD 사용. 일시적 IRQ off와 preemption disable 구분; blocking 금지 구간에서는 lock wait 호출 금지.

![Scheduling and syscall sequence](uml/v0.4/06_sequence_schedule_syscall.svg)

Lock Manager: 단순 Priority Inheritance(직접 waiter→owner donation, 락 release/waiter 변화 시 재계산), multi-lock owner는 보유 락들의 donation 최댓값. 연쇄 상속/일반 deadlock 검출은 제외; lock order와 잠금 범위 제한으로 위험 감소. Scheduler의 wait queue/irq-save primitive를 이용하며 역방향 호출 금지. 초기 pre-scheduler는 IRQ save/restore 기반 임시 동기화; 전환 후 Blocking Lock. IRQ/예외 및 panic path는 대기하지 않음. Spin/Hybrid Lock 미도입. 파일/IPC 등은 필요한 객체 락 아래 scheduler block/wake의 atomic handshake를 사용; 상태 변경 직후 반환하며 wakeup은 lock contract 확인. 안전 지점에서는 비일관 상태/락 보유 금지.

Heap: kernel 1MiB global lock, user heap per arena(user library에서 동일 allocator 알고리즘 재사용, 별도 커널 락 불필요; 사용자 thread 제외). 16B payload/header alignment, size class 범위 기본값 제안 [32,64,128,256,512,1024,2048,4096,large] (가변 block), class 내 First Fit, 큰 class 검색, split 최소 header+aligned payload 이상, boundary tag 또는 equivalent 인접 블록 확인 후 coalesce 및 re-bin. Header/magic/size/bounds/free flag 검증; 잘못된/이중 해제 감지, allocation overflow 및 고갈 return error/null. 사용자 metadata 신뢰하지 않음. Heap grows beyond private arena는 제외.

## 4. Syscall / loader / User Shell (KD-05, CV-07/08)

ABI: int 0x80 DPL3 interrupt gate, EAX 번호/결과, EBX 사용자 인수 구조체 address(인수 없는 호출은 0), C fixed-width 타입(32bit pointer/address), versioned struct size 및 개별 byte bounds 확인. 내부 enum→공통 negative syscall error, 성공 nonnegative 또는 명세한 값. syscall 번호(기본값 제안)와 구조체는 아래 기능별 그룹으로 동일 `uapi` header에 고정하고 user wrapper/kernel dispatch에서 공유. 숫자·wire layout 구현 시 review. User-copy는 L3 Memory Access Service가 L2 Paging facade 기반으로 user mapped/allowed page 전체 검사(end overflow, length max, read vs write), 문자열/struct를 bounded kernel buffer에 복사. 출력은 재검증 후 copy-out; blocking 전에 입력 snapshot, shared memory에 있는 인수는 사용자 변경 가능하므로 커널 사본만 사용. FD/PID/IPC ID 유효성/권한 확인, kernel pointer 노출 금지. IRQ/exception path에서 user-copy lock wait 금지.

| 그룹 | 필수 ABI 기능 | 비고 |
|---|---|---|
| process | getpid, exit, yield, sleep, get_ticks, spawn, wait_pid(nonblocking/target), ps snapshot | 최소 spawn/종료 대기만 필수, Unix fork/wait는 선택 |
| file/console | open, close, read, write, create(또는 open create flag), delete, mkdir, listdir(이름/종류/크기), console_clear | 기존 FD 연산 + User Shell에 필요한 최소 범위; 나머지 내부 FS 연산 유지 |
| IPC | msg_create/send/receive/destroy, shm_create/attach/detach/destroy | sized args, mode, object ID / user VA 반환 |

FD table 16개, 0/1/2 콘솔(in/out/error) 예약 기본값, 나머지 파일. `write`는 fd 구분, `read(0)`는 foreground 소유자만; background는 오류(E_NOT_FOREGROUND)로 반환; console ownership 및 Shell 복귀는 L3 Console/Process 조정. Shell은 spawn 후 foreground 대기, background 즉시 prompt 및 비동기 exit record reap; 프로세스 fault도 소유권 복귀. `ls -l`은 listdir metadata, 경로 절대/상대(기본 cwd root; chdir은 필요 시 추가 검토). Kernel Shell 기존 help/clear/version/echo 유지. User Shell B+ tokenization/parser/executor, 256B buffer(종결 NUL 포함 기본값), 16 argv, quote/space/option, `;`, `&`, `&&`, `||`; 조건은 앞 명령 exit status 기반. Background 복합 조건 문법은 기본값으로 거절하여 의미 모호성 제거. 리다이렉션/history 선택, pipe/job control 제외. Tokenizer는 구문 오류를 실행 전에 보고. Kernel Shell과 User Shell 머리말 구분 가능.

Binary: flat payload + 자체 fixed header(제안 magic/version, entry offset, text/data file ranges, memory/BSS ranges, total size; loader validate overflow/overlap/alignment/1MiB budget). 별도 code/data page boundary로 권한 부여, BSS zero, argc/argv/user stack(16KiB+제안 4KiB guard는 1MiB 안), 나머지를 heap; 사용자 프로그램 start shim main→exit. `malloc/free` user runtime, `printf` 최소 포맷/문자열, `strlen/memcpy`, 공통 Make/linker. 임의 ELF 파싱 제외. 파일을 읽는 중 오류는 미공개 PCB/arena/PD 반환, pid 공개는 READY commit 이후.

## 5. 파일 시스템 (KD-07/08, CV-09)

![Storage/IPC class diagram](uml/v0.4/07_class_storage_ipc.svg)

별도 64MiB FS image (16384 × 4KiB block, ATA 512B sectors, 8 sectors/block). QEMU boot image와 다른 device로 명시 및 검사; raw boot image에 FS 쓰기 금지. ATA Polling PIO, status/DRQ/BSY/ERR/DF timeout, device/LBA bounds, write flush 완료 확인 및 실패 분류. Block Manager write-through cache (기본값 제안 8 blocks; cache slot lock, 정책 단순 LRU/clock 결정 가능), write 실패 시 무효화, disk writeback deferred 금지. ATA 전송 lock 최하위; 명령 완료/오류 상태가 확정될 때까지 다른 ATA 명령 금지. 긴 파일 연산의 안전 지점은 전송과 관련 락 반환 이후.

### 5.1 On-disk schema (구체 stride·magic은 구현 기본값, wire endian LE)

| 논리 영역 | 설계 |
|---|---|
| Superblock | magic/version/block size/total blocks/inode count/root inode/bitmap+table 위치/dirty flag; mount 시 범위 및 상호 비중첩 확인 |
| Inode Bitmap | 64 bits(8B), 최소 1 block 예약, reserved semantics 명시 |
| Block Bitmap | 16384 bits(2048B), 최소 1 block 예약, reserved metadata blocks는 used |
| Inode Table | 최대 64, fixed record(제안 128B → 2 blocks), type/size/tree_root/used version, link/permission optional |
| Data/Tree blocks | 나머지 (실제 시작 block은 superblock), 4KiB, block allocator next available First Fit |

예시 layout: block0 Superblock, block1 inode bitmap, block2 block bitmap, block3–4 inode table, data block5~16383. 실제 포맷 버전과 stride 일치 검증. Root inode reserved, 64에 root 포함. Directory Entry fixed record (제안 inode number/type/name length + 31B 이름/NUL), duplicate check/parent 경로 탐색, 디렉터리도 inode/data block 사용. . 및 .. 는 경로 해석으로 제공 가능; 루트 상위 접근 금지. 삭제는 open 참조가 있는 파일이면 busy(단순 기본값); nonempty directory 삭제 거부. file별 lock, 공용 metadata lock은 bitmap/할당/이름 publication 보호; 다중 파일/dir lock은 inode number 오름차순→metadata→block/cache→ATA, 역방향 금지. 교차 디렉터리 rename/move는 선택 범위. open file offset/flags는 FD table/open file 객체에서 관리, append는 inode lock 아래 EOF 기준. 서로 다른 파일 연산은 inode별 락으로 분리, metadata/cache/ATA 경합은 별도 직렬화. 정상 실패 시 rollback 또는 명시적 partial byte count; 성공 반환 후 데이터 cache와 디스크 순서 일치.

### 5.2 B+ Tree

key=파일 논리 block index, leaf value=실제 disk block index (data block), internal separator는 오른쪽 child subtree의 최소 key, child pointers k+1, node header(type/key_count), fixed arrays/4KiB block, root block 또는 NONE, leaf next pointer(순차 탐색/검증). capacity는 실제 wire size로 산정. search/insert/split: 삽입 중 중복 map 거절 또는 명시 갱신, 신규 node 할당/초기화 뒤 부모/root 공개; split은 모든 리프 동일 깊이 유지. delete: leaf key 제거 및 parent separator 갱신, nonempty underfull node 허용(1 key 미만 internal은 1 child를 가지더라도 루트가 아니면 바로 축소하지 않음), 완전히 빈 subtree 제거/부모 pointer 정리, leaf siblings 연결 갱신, root 1 child일 때만 축소, 마지막 leaf 제거 시 root NONE. Redistribute/merge/최소 점유율 제외. 파일 전체 삭제 시 traversal로 반환, duplicate/loop/out-of-range 검사. 수정 경로/rollback을 파일별 락과 block allocator 계약으로 보호; 단일 operation이 실제 디스크 전체에서 atomic하다는 보장 없음.

### 5.3 일관성 / Mount

새 데이터·노드 초기화 및 bitmap 예약 후 reference publication, 삭제는 reference 제거/flush 이후 bitmap free. operation 동안 dirty flag 설정/필요 flush, 정상 완료 후 clean; 단계별 I/O 실패는 가능한 rollback하고, rollback 실패/손상은 RO 또는 mount 거부. mount 검사: magic/version/bounds, root reachable, dir/inode/block references, B+ Tree 정렬/separators/리프 깊이/loop/중복 소유 검사, bitmap 대조. 확실히 미참조이며 전체 traverse 성공한 leak만 제한적으로 회수, 모호한 duplicate ownership 또는 unreadable metadata는 임의 수정 금지, RO 또는 안전 중지; 데이터 복원/전원 차단 원자성 보장 없음. Cache Write-through라도 장치 flush 및 순서가 필요. FS format/mount 초기화는 개발용 별도 이미지에 한정, 기존 이미지 자동 포맷 금지.

![File IO sequence](uml/v0.4/08_sequence_file.svg)

## 6. IPC (KD-09, CV-10)

IPC object ID는 slot과 generation(재사용 stale 방지, generation wrap collision 검증)을 조합하는 기본값, 전체 table의 소유/참조 및 object별 lock. Queue Pool 16 × (16 × 256B payload) = 64KiB payload + 길이/상태/대기 메타데이터. FIFO, length bounded, create/acquire/destroy, blocking send/receive 또는 E_AGAIN 반환, 삭제/프로세스 종료 시 대기 해제 및 오류, wake 후 조건 재검사. 큐 변경과 대기 등록 atomic, 사용자 copy는 object 상태 변경에 앞선 snapshot 및 반환 시 검증. 참조는 호출/연결 단위(정확한 wire/API 형태는 구현 시 명시)로 관리; destroy pending은 신규 acquire/send/receive 제한, 마지막 ref 이후 slot release. user process별 소유/사용 ID tracking; 별도 파일권한 시스템은 범위 제외하되 적절한 owner/handle 검증 필수.

SHM pool 256KiB, 64×4KiB frames, bitmap, zero-before-publish/reuse; object descriptor 정적 capacity 기본값 제안 16개. create는 크기 ceil(page), noncontiguous physical slots 허용. attach 시 프로세스의 shared VA window에 free pages 매핑(U/S=1 RW, private arena 별개), 동일 PA를 여러 PD로 연결. 실패 시 부분 map rollback. attach count는 실제 매핑 수와 일치, destroy 요청 후 신규 attach 거절, 기존 attach 유효, detach/unmap 후 CR3 sync, ref=0이고 destroy pending일 때 free+zero-on-reuse. 프로세스 종료 시 detach 및 owner destroy-request, 기존 타 프로세스 매핑은 유지. 공유 데이터의 동시 수정은 사용자 프로토콜/message signaling으로 동기화; 커널은 mapping/객체 생명주기 동기화만 보장, 별도 사용자 mutex API는 필수 아님. ID/VA/크기 확인 및 object lock 질서, SHM lock→Paging facade; PTM은 IPC 호출 금지.

![IPC sequence](uml/v0.4/09_sequence_ipc.svg)

## 7. 오류·보호 및 공통 인터페이스

`kernel_panic(reason, frame)`는 IRQ disable, 안전한 VGA/Serial minimal output, halt. DEBUG/INFO/WARN/ERROR level, module tag; 로그는 안전한 bounded formatting, panic/IRQ context에서 blocking/heap 금지. PF는 CR2, error, EIP, fault CPL을 기록; CPL3→mark terminate→switch→reap(보호 위반), CPL0→panic. user-copy 오류는 사전 검사/정상 errno로 처리; 예외 발생 시 kernel fault를 사용자 fault로 잘못 분류하지 않음. Double Fault TSS/stack은 최소 진단/정지(복구 없음), stack guard 테스트는 에뮬레이터에서 별도 실시. Segment/IDT gate DPL 및 ring0 I/O 권한 확인. lock rank, no blocking IRQ, no stale references, cleanup order는 인터페이스 계약에 포함.

## 8. UML 인덱스

- [Use case](uml/v0.4/01_use_case.svg), [Component](uml/v0.4/02_component.svg), [Deployment](uml/v0.4/03_deployment.svg)
- [Class — Memory/Process](uml/v0.4/04_class_memory_process.svg), [Class — Storage/IPC](uml/v0.4/07_class_storage_ipc.svg)
- [Sequence — Boot](uml/v0.4/05_sequence_boot.svg), [Sequence — Scheduling/Syscall](uml/v0.4/06_sequence_schedule_syscall.svg), [Sequence — File IO](uml/v0.4/08_sequence_file.svg), [Sequence — IPC](uml/v0.4/09_sequence_ipc.svg)
- [State machine — Process](uml/v0.4/10_state_process.svg)

## 9. C&C 추적

[SRS FR/NFR 및 UC](SRS_v0.4.md)에서 기능/완전성 정의; 이 AD §2~7이 설계 책임을 연결. [결정 이력](DECISIONS_v0.4.md)에 KD/SD/CV 및 superseded 항목 명시. 신규 기본값은 최종 수치와 별도 표시했다. CV-03 PT 예산은 특정 제안 배치를 기준으로 계산했으며 런타임 실제 사용 검증이 필요. CV-06 단순 상속은 연쇄 blocking 해결을 보장하지 않는다. CV-09 crash atomicity는 제외. 문서 내 그래프 및 표는 목표 설계이며 기존 코드와 구별한다.

## 10. 구현 순서 및 검증

| 단계 | 구현 | 완료 조건 |
|---|---|---|
| 0 | WSL/remote 최신본 대조, 기존 회귀, boot EDD/E820 계약 확장 | TC-01/02/03/14, 기존 기능 유지 |
| 1 | 예외, PD/PT/metadata/lock 준비, paging 및 보호, DF | TC-03~13/15, 단일 주소 공간→다중 주소 공간 단계별 |
| 2 | Heap/PCB/loader/PIT/scheduler/context/Blocking Lock | TC-16~19, 초기 테스트 binary (FS 전 임시 테스트 payload; 제품 목표는 disk binary) |
| 3 | Syscall 및 사용자 runtime, ATA, FS/B+ Tree, 캐시/복구 | TC-20~25, disk 프로그램 적재 |
| 4 | Ring3 Shell, IPC, foreground, 로그/통합 | TC-26~30, 정상/오류/동시성 회귀 |
| 5 | 선택 기능은 core 전부 통과 후 | 별도 요구사항/테스트 승인 |

검증 계획 (계획 상태; 기존 v0.3 Test ID 유지). **직접**은 QEMU에서 개발자가 별도로 확인할 후보. 실제 결과/명령/빌드 commit 기록은 tests 결과 문서에 남긴다.

| Test | 대상 / 기대 결과 | 방식 |
|---|---|---|
| TC-01 | rebuild/BIOS→Kernel Shell, 적재 실패 안전 정지 | 자동 + 직접 |
| TC-02 | 키보드/큐 63 effective slots, shell/help/clear/echo/version/unknown/scroll | 자동 + 직접 |
| TC-03 | linker/readelf/nm, PD/PT alignment, memory/guard/gap/NOLOAD/image contract | 자동 |
| TC-04 | A20, PG, CR3, shell/IRQ 정상 | QEMU 직접 |
| TC-05 | map duplicate/remap 및 present_count/ref | unit + QEMU |
| TC-06 | 32 PT/9 PD 소진 및 추가 요청 거절, 상태 보존 | 자동 |
| TC-07 | invalid/alignment/not_mapped, no partial update | 자동 |
| TC-08 | nonempty release 거절, empty cleanup | 자동 |
| TC-09 | PF/guard/DF panic 경로, CR2/error/frame | QEMU 직접 |
| TC-10 | Ring3 supervisor/RO 및 타 private 접근 차단 | QEMU 자동/직접 |
| TC-11 | 락 순서, IRQ no blocking, IF 복원 및 error unwind | unit + QEMU |
| TC-12 | include/call layer DAG, boot composition 예외 감사 | CI/자동 |
| TC-13 | multi-PD map/reuse, kernel PDE propagate/ref, CR3 flush | QEMU 자동 |
| TC-14 | 32MiB 정상 E820, 부족/예약/겹침 거절, boot/FS 이미지 분리 | 자동 + QEMU |
| TC-15 | Ring3 entry, TSS esp0, address isolation, user fault만 종료 | QEMU 직접 |
| TC-16 | 8 PCB/9번째 실패, loader malformed, exit/reap/record/ID, stack·argv | 자동 + QEMU |
| TC-17 | heap 16B, size classes, split/merge, overflow/double-free/alloc fail | host unit + QEMU |
| TC-18 | PIT tick, 8 queues/RR20/aging60, ps 관측 | QEMU 직접 + 자동 |
| TC-19 | resched safe point, lost wakeup, donation/restore, irq depth, idle | QEMU 동시성 |
| TC-20 | syscall bad pointer/nested fields/length/overflow, output copy, invalid fd/sysno | unit + QEMU |
| TC-21 | 4KiB↔8 sectors, ATA timeout/bounds 오류, distinct disk safety | mock/자동 + 직접 |
| TC-22 | FS create/open/read/write/delete/seek/append/stat, directory, capacity/full, FD | unit + QEMU 직접 |
| TC-23 | B+ tree split/search/delete/empty subtree/root shrink/relink, no merge, node validation | host unit + QEMU |
| TC-24 | concurrent same/different file, metadata/cache/ATA lock order | QEMU 기본 stress |
| TC-25 | reboot persistence, cache flush/error, dirty mount/leak vs ambiguous corrupt | test image + QEMU 직접 |
| TC-26 | tokenizer quotes/args/semicolon/conditions/foreground/background/input ownership | unit + QEMU 직접 |
| TC-27 | queue full/empty/block/wakeup/destroy/generation/error, exit cleanup | QEMU 동시성 |
| TC-28 | shared PA aliases, ref/destroy pending/final detach, pool full/rollback | QEMU 직접 + 자동 |
| TC-29 | log levels/serial/panic and nonblocking emergency path | QEMU 자동 |
| TC-30 | make test, CI build/unit, regression; 결과 log + commit/hash 보존 | 자동 + 사용자 선택 직접 시험 |

결과 문서에는 PASS/FAIL/NOT RUN을 구분한다. 현 커밋은 문서/다이어그램만 변경하므로 OS 신규 기능 시험을 통과했다고 보고하지 않는다.
