# ToyOS 설계 결정 및 변경 추적 v0.4 (2026-12-23)

[SRS](SRS_v0.4.md) · [AD](AD_v0.4.md) · 기존 [v0.3](ToyOS_설계서_v0.3.md)

오늘 대화의 사용자가 선택/수정한 결정을 통합했다. 기존 v0.3의 결정은 충돌하지 않는 범위에서 유지한다. 대화로 확정된 정책과 구현 기본값(제안)을 구별한다. 원문 전체를 복제하지 않고 설계에 영향을 주는 결과를 문서화한다.

## 신규 요구사항 결정

| 영역 | 결정 | 근거/요구사항 |
|---|---|---|
| 사용자 메모리 | 정적 지정 물리 영역, 8개 프로세스×1MiB, eager paging; dynamic frame 선택 | FR-10 |
| Scheduler | PIT 필수, 선점형 priority+RR+aging(B+), 기본/유효 priority·CPU/ready 시간·switch count(PID/status) 필수; 응답/반환/이력 선택 | FR-14/16 |
| User loader/syscall | 독립 binary 적재, write/exit/getpid/yield/sleep/get_ticks 필수; fork/wait 선택; 최소 spawn/종료 대기 및 파일/IPC 호출은 CV-07로 추가 | FR-12/17/23 |
| 파일 시스템 | 실제 virtual disk, 기본 ATA read/write; 계층 디렉터리, create/open/close/read/write/delete/seek/append/stat, links/permission/truncate/rename/move 선택; 단순 B+ Tree logical→physical, 파일별 lock + 공용 metadata lock | FR-18~22 |
| 사용자 파일 접근 | B: 기본 open/close/read/write, 프로세스별 FD, 포인터 검증. User Shell 최소 추가 호출 CV-07 | FR-23 |
| 장애 복구 | B: 가능한 rollback, metadata 순서/재부팅 검사; Journaling 제외; CV-09에서 제한 복구 명확화 | FR-22 |
| Heap | C: kernel+user dynamic heap, 정적 arena 내 할당 | FR-11 |
| IPC | C: Message Passing+Shared Memory, blocking/wakeup, pipe 제외 | FR-24/25 |
| Shell | B+ 의도: kernel debug shell 유지+Ring3 shell; 외부 실행, 인수/옵션/quote, foreground/background, 순차 명령 처리. SD-35 조건부 실행 확정. 리다이렉션/히스토리 선택, pipe/job control 제외 | FR-26/27 |
| 관측 | A: 스케줄러 관측만, 전체 resource/profile 제외 | FR-16 |
| 오류 | B: 공통 panic/log, user fault isolation, resource cleanup; dump/autorecovery 제외 | FR-28 |
| 시험 | B: unit/integration/regression/stress 기본, 주요 기능 직접 테스트 병행 | FR-30 |
| 사용자 환경 | B: 공통 Make/linker와 경량 library, flat binary+최소 헤더(SD-17), ELF/SDK 제외 | FR-29 |
| 플랫폼 | B: E820 및 정적 배치 검증, single CPU QEMU, 실제 HW/SMP 제외 | FR-01/09 |

## 핵심 의사결정 KD

| ID | 선택/결과 | AD |
|---|---|---|
| KD-01 | B: 프로세스별 PD, 공통 Kernel PT | §2.3/2.4 |
| KD-01-1 | A: PD Pool 9개 | §2.3 |
| KD-01-2 | A: 기존 공용 PT Pool 32개 | §2.3 |
| KD-01-3 | B: metadata owner/ref count 추가 | §2.4 |
| KD-01-4 | B: Directory별 Region Lock + Pool Global + Table Lock | §2.4 |
| KD-01-5 | B: 신규 kernel PDE를 모든 PD에 반영 | §2.4 |
| KD-02 | B: PCB Pool/Free List/독립 PID | §3 |
| KD-03 | B/B: priority별 FIFO + interrupt frame software switch | §3 |
| KD-04 | A+: 안전 지점 제한적 kernel preemption, explicit blocking | §3 |
| KD-05 | B: software interrupt + 인수 구조체 | §4 |
| KD-06 | B: Segregated Free List | §3 |
| KD-07 | B: Inode + Dir Entry + bitmap | §5 |
| KD-08 | B: delete 지원, 빈 노드 제거, root 축소, redistribution/merge 생략 | §5.3 |
| KD-09 | B: 커널 독립 IPC Object Manager | §6 |
| KD-10 | B: 기존 5계층 + subsystem group, 인접 공개 API/DAG | §1 |

## 세부 결정 SD (사용자 수정 수치 우선)

| ID | 선택 | 확정 값/정책 |
|---|:---:|---|
| SD-01 | B | Kernel Heap 1MiB |
| SD-02 | B | 동일 사용자 VA 시작 |
| SD-03 | C | Heap 16B 정렬 |
| SD-04 | A | class 내부 First Fit |
| SD-05 | A | Kernel Heap Global Lock |
| SD-06 | B | User Stack 16KiB |
| SD-07 | B | 우선순위 8단계 |
| SD-08 | B 수정 | PIT 200Hz (nominal 5ms) |
| SD-09 | C | Quantum 100ms=20 ticks |
| SD-10 | B 수정 | Aging 300ms=60 ticks |
| SD-11 | B | PID 순차 증가, 충돌 검사 |
| SD-12 | B | 최소 종료 정보 보존 |
| SD-13 | B | Idle Context+hlt |
| SD-14 | A | int 0x80 |
| SD-15 | A | EAX 번호/결과, EBX 구조체 주소 |
| SD-16 | B | copy-in/out kernel buffer |
| SD-17 | B | 최소 헤더 포함 Binary |
| SD-18 | B | process당 FD 16개 |
| SD-19 | B 수정 | FS 64MiB (64mb를 기존 MiB 단위로 해석) |
| SD-20 | C | 4KiB block |
| SD-21 | A | 64 inode |
| SD-22 | A | 이름 31B |
| SD-23 | B | B+ Tree 1 node=4KiB block |
| SD-24 | A | Block Bitmap First Fit |
| SD-25 | B | 소규모 Write-through Cache |
| SD-26 | A | Polling PIO |
| SD-27 | B | boot image / FS image 분리 |
| SD-28 | B | Message Queue 16개 |
| SD-29 | B | 메시지 최대 256B |
| SD-30 | B | Queue당 16개 |
| SD-31 | B | Blocking send 및 nonblocking 오류 |
| SD-32 | B | SHM Pool 256KiB |
| SD-33 | B | Shell buffer 256B |
| SD-34 | B | Shell 인수 16개 |
| SD-35 | B | &&, || 지원 |
| SD-36 | B | VGA/Serial 로그 |
| SD-37 | B | Heap header/double-free 검증 |
| SD-38 | B | make test |
| SD-39 | B | GitHub Actions build+주요 unit |

SD-28~39는 사용자가 추천안 일괄 채택. 200Hz/300ms/64MiB는 원 선택지 수치를 대체한다.

## C&C 최종 결정

| ID | 선택 | 해결 방향 |
|---|:---:|---|
| CV-01 | B | 고정 커널 적재 상한 확대와 BIOS 분할 읽기; 256KiB 상한·64-sector chunk는 12/24 이후 확정 (Bootloader DD) |
| CV-02 | B | 32MiB 기준 정적 배치, E820 검증 |
| CV-03 | C | kernel code/rodata 및 user code 권한 구분, CR0.WP, NX 비지원 명시 |
| CV-04 | B | off-stack 실행 자원 회수 및 종료 기록 분리 |
| CV-05 | B | Guard 및 Double Fault 전용 비상 Stack/TSS |
| CV-06 | B | 공통 Blocking Lock+단순 priority inheritance, 기존 결정 유지, 연쇄 상속 제외 |
| CV-07 | B | User Shell/IPC 실행을 위한 최소 syscall 확장 |
| CV-08 | B | foreground console 입력 소유, 종료 시 Shell 복귀 |
| CV-09 | B | 제한 일관성 복구; 심각한 손상 RO 또는 안전 거부 |
| CV-10 | B | SHM destroy request+참조 0 이후 물리 frame 회수 |

## v0.3 통합 결정 대조

| v0.3 | 처리 | 최신 설계 |
|---|---|---|
| A-01 | 유지/확장 | 5계층, 인접 공개 API, 동일 계층 DAG + 기능 그룹(KD-10) |
| A-02 | 유지/확장 | PTM 소유, Paging facade, Lock Manager 공통 연산; PD/owner/ref 확장 |
| A-03 | 유지 | HAL CPU/Atomic/IRQ, Scheduler→HAL |
| A-04 | 확장 | 공통 Exception Dispatcher, 초기 일반 예외 Stack + DF 비상 TSS/Stack |
| M-01 | 확장 | 1MiB NOLOAD, PT32 유지, PD9 및 static arenas/E820 |
| M-02 | 대체 | 3필드 한정 및 단일 주소 공간 → owner/address space/ref count 포함 |
| M-03 | 확장 | 초기 RW 유지 후 kernel+user code RO/CR0.WP |
| M-04 | 확장 | initial 16KiB+4KiB guard 유지, process kernel stacks 및 user stack/DF; user fault 종료 |
| M-05 | 대체/유지 | 기존 80섹터는 현재 구현, 목표 확대·분할 적재; BSS zero/NOLOAD 유지 |
| M-06 | 유지 | map duplicate 거절, explicit remap/release |
| S-01 | 대체 | Global1 + Region8 per PD(9×8) + Table32 |
| S-02 | 유지/확장 | 초기 임시 동기화 후 Blocking, no IRQ blocking, 안전 지점 + direct donation |
| S-03 | 유지 | PDE index /128 |
| S-04 | 확장 | CR3 reload, 비활성 PD는 다음 load, PGE off, shared propagation |
| I-01 | 유지 | enum 기반 error; syscall 공통 음수 오류 별도 |
| I-02 | 확장 | Kernel Main/boot composition 초기화, 새 서비스 순서 추가 |

다른 컴포넌트의 구현 세부 기본값(구체 주소, heap size-class, inode record stride, cache 8 blocks, SHM object descriptor 16, exit record 16, syscall numbering/wire fields)은 AD에 표시함. 신규 사용자 선택으로 오인하지 않으며 코드 작성 전 해당 모듈에서 검증/확정한다. 현재 계획 문서의 검토/시각화는 수행했지만 kernel 구현/부팅 검증은 별도 작업이다.

## 공통 상세 설계 규약 (2026-12-24)

[DD v0.4 §7](DD_v0.4.md#7-설계-결정-추적-및-정합성-검토)에 DD-C01~C24의 결정 상태와 근거를 정리했다. 공통 규약 21개는 확정했고, 객체 상태 전이(C18), C/NASM 세부 호출 규약(C23), System Call 번호·wire layout(C24)은 기존 AD의 결정을 유지하면서 개별 컴포넌트 DD에서 구체화한다. SRS 및 AD의 기존 승인 사항은 변경하지 않았다.

## Bootloader 상세 설계 결정 (2026-12-24~26)

[Bootloader DD](DD_BOOTLOADER_v0.4.md) 참조. 당시 대화의 6개 핵심 결정 및 추가 10개 선택은 중복 항목을 재결정하지 않고 아래 실제 선택/정책으로 추적한다. 현재 40KiB 구현과 확정된 256KiB 목표를 분리한다.

| 기존 항목 | 선택/확정 내용 |
|---|---|
| BL-01 | B: 고정 주소 통합 BootInfo |
| BL-02 | A: 64섹터(32KiB) 분할 EDD 읽기; 최대 512섹터, LBA64/0x10000 유지 |
| BL-03 | B: E820 원본 순서/데이터 보존, 다중 연속 Usable 범위와 reserved 중첩 검증 |
| BL-04-1 | A: BootInfo 독립 4KiB [0x5000,0x6000) |
| BL-04-2 | B: Makefile 공통 상수 단일 관리 |
| BL-06-1 | B: 단순화 12B header + 128×24B, Magic/Version/Count/Drive |
| BL-05-3 | B: Stage2 SS/ESP/A20/GDT/PM/IF; Entry DS/ES/FS/GS/EBP/DF/BSS, 중복 제거 |
| BL-07-1 | B: 블록당 총 최대 5회 읽기 시도, BIOS reset 없음 |
| BL-07-2 | C: CRC32; 12/26 최종 결정은 전체 적재 완료 후 실제 raw binary 한 번 검증(헤더/padding/BSS 제외), 적재 중 증분 계산 방안 대체 |

| 12/26 일괄 선택 번호 | 확정 결과 |
|---|---|
| 1-B | Fast A20 + 활성화 검증, 실패 중단 |
| 2-A | GDT 빌드 검증만, 임시 GDT Kernel 교체 후 참조 종료 |
| 3-B | E820/BootInfo Kernel 내부 복사, 원본 예약 해제 가능 |
| 4-B (A에서 수정) | BIOS 20B/24B 입력 지원, 24B 내부 구조 유지 |
| 5-B | 실패 원인별 오류 코드 |
| 6-B | 주요 단계 + 오류 VGA 출력 |
| 7-B | 기능별 함수 분리 |
| 8-B | 기본 4B 내부 정렬, wire/하드웨어 조건 우선 |
| 9-B | 헤더를 마지막 boot 예약 섹터(LBA63)에 배치, kernel LBA64 유지 |
| 10-A | Real Mode에서 전체 raw CRC32 검증한 뒤 PM 전환 |

기존 6개 핵심 항목과 위 일괄 선택의 정책 모두 확정. 구체 Magic/오류 번호/scratch 후보 주소/함수 이름은 DD의 구현 기본값이며, 실제 build/boot 검증에서 충돌 발생 시 변경을 기록한다. 구현 및 테스트는 별도 작업.


## HAL 상세 설계 주요 결정 (2026-12-29)

[HAL DD](DD_HAL_v0.4.md) 참조. HAL-DD-01 B, 02 B, 03 B, 04 E, 05-1 C, 05-2 B, 06 B 확정. 기능별 헤더 통합, NASM 기계적 연산/C 조합 로직, L2 Descriptor 소유권, HAL IRQ token과 L2 선점/IRQ 상태 분리, PIC cascade 및 IRQ 보호 HAL 내부화, PIT 목표 주파수 API, Serial bounded polling. M01~M08도 B/B/A/A/B/A/B/A로 확정: IF-only token, PIC enum, spurious 검사, PIT mode 2 및 내림, COM1 115200 8N1, 100000 polling, VGA 호출자 검증. 구현/시험은 미완료. 기존 인터페이스 후보는 실제 이행 전까지 유지한다.


### HAL 구현 이행 전략 (2026-12-29)

- B안 확정: 기존 로직 재사용 및 선택적 리팩토링. 승인된 SRS/DD와 일치하는 기존 구현은 보존하고, 충돌하는 타입·ABI·소유권·하드웨어 제어 경로만 이행한다. Port I/O/VGA/atomic의 기존 기능 유지, CPU/PIC 선택적 변경, PIT/Serial 신규 구현. 상세 재사용 범위 및 TODO-03 하위 작업은 [HAL DD §9.1.1](DD_HAL_v0.4.md)에 기록한다. 기존 승인된 HAL-DD 및 M01~M08 결정은 변경하지 않는다.


## Interrupt / Exception 상세 설계 (2026-12-31)

[Interrupt DD](DD_INTERRUPT_v0.4.md)에서 IE-01~08 확정: 1.B 공통 Frame+user tail; 2.A/B 절충 단계적 gate 등록(예외 안전 gate, PIC catch gate, IRQ0/1만 실제 연결, syscall 후속); 3.B 고정 handler table; 4.B 미등록 실제 IRQ mask/log/EOI; 5.B 제한 중첩; 6.B 64-bit tick high-low-high; 7.B 전체 유효 레지스터 진단/최근 fault 1개; 8.B 독립 Panic 최소 출력. IRQ1 내 IRQ0만 허용하고 EOI 완료 및 depth=0 전 Scheduler 전환 금지. 세부 구현 기본값은 해당 DD에, 시험 목표는 [Interrupt / Exception 검증 항목](TEST_INTERRUPT_v0.4.md)에 기록. 기존 KD/SD/CV/HAL 결정 불변, 구현·시험 미실행.
