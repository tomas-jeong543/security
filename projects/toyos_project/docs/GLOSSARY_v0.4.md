# ToyOS v0.4 용어집

[요구사항(SRS)](SRS_v0.4.md) · [아키텍처·설계(AD)](AD_v0.4.md) · [테스트 계획](TEST_PLAN_v0.4.md) · [통합 구조도](uml/v0.4/11_integrated_architecture.svg)

이 문서는 AD를 처음 읽는 개발자가 약어와 운영체제 개념을 찾아볼 수 있도록 정리한 참고 자료다. 정의 뒤에 ToyOS에서 어떤 의미로 사용되는지를 함께 설명한다. 용어 설명은 새로운 구현 요구사항을 추가하지 않는다. 정확한 수치, 소유권, 실행 순서 및 오류 규약은 SRS/AD를 우선한다.

## 1. 문서와 아키텍처

| 용어 | 원어 / 뜻 | ToyOS에서의 의미 |
|---|---|---|
| SRS | Software Requirements Specification, 소프트웨어 요구사항 명세서 | 무엇을 제공하고 어떤 조건을 만족해야 하는지 정의한다. |
| AD | Architecture & Design, 아키텍처 및 설계 명세서 | 구조, 책임, 협력 관계와 구현 계약을 설명한다. |
| FR / NFR | Functional Requirement / Non-Functional Requirement | 기능 요구사항 / 성능·안전·유지보수성 등 품질 요구사항. |
| UC / IS / DS | Use Case / Internal design scenario / Development scenario | 외부 Actor의 목표 / 내부 설계 동작 / 개발·검증 작업. |
| TC | Test Case, 테스트 케이스 | 요구사항을 확인하기 위한 시험 식별자. 상세 계획은 Test Plan에서 관리한다. |
| KD / SD / CV | 핵심 설계 결정 / 세부 설계 결정 / 최종 정합성 검토 결정 | 이 프로젝트의 결정 이력 식별자. [결정 이력](DECISIONS_v0.4.md)을 참조한다. |
| C&C | Consistency & Completeness, 정합성·완전성 검토 | 서로 충돌하는 결정과 누락된 요구사항을 점검하는 활동. |
| UML | Unified Modeling Language, 통합 모델링 언어 | 클래스·컴포넌트·시퀀스 등 설계 모델을 표현하는 표기법. |
| API / ABI | Application Programming Interface / Application Binary Interface | API는 코드 수준 호출 계약, ABI는 바이너리 수준의 레지스터·인수·반환 규약. ToyOS는 EAX/EBX와 int 0x80을 사용한다. |
| HAL | Hardware Abstraction Layer, 하드웨어 추상화 계층 | L1. CPU 제어, I/O 포트, ATA, VGA 등의 하드웨어 접근을 캡슐화한다. |
| L1~L5 | Layer 1~5, 논리적 계층 | HAL → Core → Services → Syscall → User Space. CPU의 권한 Ring 번호와 다른 개념이다. |
| Monolithic kernel / modular | 모놀리식 커널 / 모듈화 | 주요 커널 기능이 같은 커널 주소 공간에서 실행되되 모듈 책임과 공개 API는 분리한다. |
| Facade | 외부에 단순한 공개 인터페이스를 제공하는 패턴 | Paging Facade는 다른 모듈이 PTM의 내부 PTE/Pool을 직접 수정하지 못하게 한다. |
| DAG | Directed Acyclic Graph, 방향성 비순환 그래프 | 동일 계층의 모듈 의존성에 순환이 없어야 한다. |
| Composition | 초기 객체/함수 연결 및 조립 | 부팅 시 IDT에 syscall entry 주소를 연결한다. 런타임 상향 API 호출과 다르다. |
| Metadata / stride / wire layout | 메타데이터 / 레코드 간격 / 고정 바이너리 표현 | 객체 상태를 설명하는 정보 / 반복 레코드 사이의 바이트 거리 / 메모리·디스크·ABI에 옮겨지는 필드의 위치와 크기. |
| Invariant | 불변조건 | 모든 공개 연산의 전후에 유지해야 하는 자료구조 조건. 예: PT의 present_count와 실제 유효 PTE 수 일치. |
| Ownership / reference | 소유권 / 참조 | 한 관리자가 실제 자원 상태를 변경하고, 다른 모듈은 ID나 참조를 통해 사용한다. |
| Rollback | 작업 취소 및 복원 | 실패했을 때 이미 수행한 부분 변경을 되돌린다. 디스크 crash atomicity와 동일하지 않다. |

## 2. 부팅, 실행 환경 및 CPU

| 용어 | 원어 / 뜻 | ToyOS에서의 의미 |
|---|---|---|
| BIOS | Basic Input/Output System | 부팅 디스크의 첫 섹터를 읽고 Bootloader에 제어를 전달한다. |
| EDD / DAP | Enhanced Disk Drive services / Disk Address Packet | BIOS 확장 디스크 읽기 기능과 요청 구조체. 커널 이미지를 분할 적재할 때 사용한다. |
| LBA | Logical Block Address, 논리 블록 주소 | 디스크 섹터 위치를 번호로 지정한다. 예: LBA64는 64번 섹터. |
| E820 | BIOS INT 15h, EAX=E820h 메모리 맵 인터페이스 | RAM 중 사용 가능한 영역과 예약 영역을 확인한다. 단순 총 RAM 용량과 구별한다. |
| A20 | Address line 20 | 활성화해야 1MiB 이상의 주소에 접근할 때 낮은 주소로 되감기는 현상을 방지할 수 있다. |
| EBDA / ROM | Extended BIOS Data Area / Read-Only Memory | BIOS 데이터 또는 펌웨어 영역. 일반 할당 RAM으로 사용하면 안 된다. |
| DMA | Direct Memory Access, 직접 메모리 접근 | 장치가 CPU의 매 바이트 복사 없이 메모리를 전송하는 방식. ATA의 DMA 방식은 이번 범위가 아니다. |
| GDT | Global Descriptor Table | 보호 모드의 코드·데이터 세그먼트 및 TSS descriptor를 정의하는 테이블. |
| TSS / ESP0 / SS0 | Task State Segment / Ring 0 스택 포인터·세그먼트 | 사용자 코드에서 커널로 진입할 때 CPU가 사용할 커널 스택을 지정한다. 별도 TSS는 Double Fault 비상 경로에도 사용한다. |
| IDT | Interrupt Descriptor Table | CPU 예외·하드웨어 인터럽트·소프트웨어 인터럽트의 진입 주소와 권한을 정의한다. |
| Ring / CPL / DPL | CPU 권한 단계 / Current Privilege Level / Descriptor Privilege Level | Ring 0은 커널, Ring 3은 사용자 모드. CPL은 현재 권한, DPL은 descriptor의 접근 권한 수준이다. |
| IOPL / IF | I/O Privilege Level / Interrupt Flag | I/O 명령 권한 수준과 마스킹 가능한 인터럽트 허용 여부. IOPL=3을 사용자에게 허용하지 않는다. |
| EAX / EBX | 32비트 x86 범용 레지스터 | syscall 번호·결과 / 사용자 인수 구조체 주소를 전달한다. |
| ESP / EIP / EFLAGS | Extended Stack Pointer / Instruction Pointer / Flags | 스택 위치 / 다음 실행 명령 위치 / CPU 상태 및 제어 플래그. |
| CLD / IRET | Clear Direction Flag / Interrupt Return | 문자열 명령의 방향 플래그 초기화 / 인터럽트 프레임을 복원하면서 원래 문맥으로 복귀. |
| QEMU / WSL | 시스템 에뮬레이터 / Windows Subsystem for Linux | 가상 x86 실행 환경 / 로컬 Linux 개발 환경. 둘은 같은 프로그램이 아니다. |
| ELF / flat binary | Executable and Linkable Format / 단순 바이너리 | 커널의 링크 결과(ELF)와 디스크에 적재할 단순 바이트열. 사용자 바이너리는 별도 최소 헤더를 사용하며 ELF loader는 제외한다. |
| .text / .rodata / .data / .bss | 실행 코드 / 읽기 전용 데이터 / 초기화 데이터 / 0 초기화 영역 | Linker Script로 배치하며 BSS는 실행 전에 0으로 만든다. |
| NOLOAD / NOBITS | 로더가 파일에서 읽어 올 필요가 없는 영역 / 파일에 실제 바이트를 갖지 않는 ELF section 타입 | RAM에 공간을 예약하지만 거대한 Pool을 부팅 이미지 길이에 포함시키지 않기 위한 관련 개념. 실제 section 속성은 linker/readelf로 검증한다. |
| ASSERT | 링커 등의 검증 조건 | 이미지 크기 또는 영역 중첩이 설계 계약을 어기면 빌드를 실패시킨다. |

## 3. 메모리와 주소 변환

| 용어 | 원어 / 뜻 | ToyOS에서의 의미 |
|---|---|---|
| VA / PA | Virtual Address / Physical Address | 프로그램이 사용하는 가상 주소 / 실제 물리 메모리 주소. |
| Paging / Identity mapping / Alias | 페이지 기반 주소 변환 / VA=PA 매핑 / 동일 PA에 대한 다른 VA | 필요한 커널 영역만 identity map하고 사용자별 VA와 SHM을 별도로 연결한다. |
| PD / PDE | Page Directory / Page Directory Entry | 2단계 non-PAE 페이징의 상위 테이블 / 하위 PT를 가리키는 항목. |
| PT / PTE | Page Table / Page Table Entry | 각 페이지의 물리 프레임과 권한을 나타내는 하위 테이블 / 그 항목. |
| PTM | Page Table Manager | PD/PT Pool, Metadata, 락을 소유하고 매핑과 회수를 관리하는 핵심 모듈. |
| Pool / Arena | 미리 확보한 객체 슬롯 집합 / 확보된 연속 메모리 영역 | PD 9개·PT 32개 Pool과 사용자별 1MiB Arena 등. |
| G / R / T | Global Pool Lock / Region Lock / Table Lock | PTM의 락 단계: Pool 전역, PD의 PDE 구간, 개별 PT. AD의 G→R→T는 락 획득 순서이다. |
| Free List / Bitmap | 빈 슬롯 연결 목록 / 사용 여부 비트 배열 | 빈 PCB 등을 찾아 재사용하고 디스크·공유 프레임의 할당 상태를 기록한다. |
| Frame / Page | 물리 페이지 단위 / 가상 주소 공간 페이지 단위 | 일반적으로 4KiB. PTE가 가상 Page를 실제 Frame에 매핑한다. |
| PAE / NX | Physical Address Extension / No-Execute bit | 확장 주소 변환 방식 / 실행 금지 속성. 목표 non-PAE i386에서는 NX를 지원하지 않는다. |
| CR0.PG / CR0.WP | 페이징 활성화 비트 / Supervisor 쓰기 보호 비트 | 주소 변환 활성화 / 커널이 RO 페이지를 임의로 수정하지 못하도록 보호. |
| CR2 / CR3 | Control Register 2 / 3 | Page Fault가 발생한 선형 주소 / 활성 Page Directory의 물리 주소. |
| TLB / INVLPG | Translation Lookaside Buffer / Invalidate Page instruction | 주소 변환 결과 캐시 / 특정 주소의 변환 항목 무효화. CR3 재적재도 관련 변환을 갱신한다. |
| PGE / shootdown | Page Global Enable / 다른 CPU의 TLB 무효화 조정 | 전역 페이지 기능 / 다중 CPU의 캐시 일관성 조정. 이번 단일 CPU 설계에서는 PGE/global page 및 SMP shootdown을 제외한다. |
| U/S · R/W · Present | User/Supervisor · Read/Write · 유효 비트 | PDE와 PTE 양쪽에서 접근 가능 여부를 결정하는 페이지 권한과 유효성. RO는 읽기 전용, RW는 읽기·쓰기. |
| Guard page | 접근 불가 보호 페이지 | 스택 경계 이탈을 Page Fault로 감지하기 위해 매핑하지 않는 페이지. |
| MMIO | Memory-Mapped I/O | 장치 레지스터·메모리가 주소 공간에 노출되는 방식. VGA text 영역은 일반 RAM 할당 대상이 아니다. |
| PF / DF | Page Fault / Double Fault | 매핑·보호 위반 예외 / 예외 처리 중 특정 오류 조합으로 발생하는 예외. DF는 비상 TSS/Stack으로 진단 후 정지한다. |
| Heap / allocator | 동적 할당 영역 / 할당기 | 사전 확보한 RAM 안에서 가변 크기 블록을 재사용한다. 동적 물리 프레임 할당과 별개다. |
| Segregated Free List / First Fit | 크기별 빈 블록 목록 / 처음 맞는 빈 블록 선택 | ToyOS Heap 탐색 방식. |
| split / coalesce / boundary tag | 분할 / 인접 빈 블록 병합 / 경계 메타데이터 | 작은 할당을 만족시키고 반환된 공간의 단편화를 완화한다. |

## 4. 프로세스, 스케줄링 및 동시성

| 용어 | 원어 / 뜻 | ToyOS에서의 의미 |
|---|---|---|
| PCB / PID | Process Control Block / Process ID | 실행 상태와 자원 참조를 담는 프로세스 제어 블록 / 프로세스 식별 번호. PCB 슬롯 번호와 PID는 분리한다. |
| FD | File Descriptor, 파일 디스크립터 | 프로세스가 열린 파일 또는 콘솔을 가리키는 정수 핸들. 프로세스별 최대 16개. |
| Context / context switch | 실행 문맥 / 문맥 교환 | 레지스터, 스택, 주소 공간 등을 저장·복원하여 실행할 프로세스를 바꾼다. |
| Interrupt frame | 인터럽트/예외 진입 시 CPU 및 stub이 저장한 실행 상태 | 저장된 Kernel ESP에서 복원하여 재개한다. 사용자/커널 진입 프레임의 차이를 구분한다. |
| Kernel Stack / user stack | 커널 스택 / 사용자 스택 | 커널 함수·인터럽트 처리 / 사용자 함수 호출의 스택. 서로 다른 권한과 용도를 갖는다. |
| READY / RUNNING / BLOCKED | 실행 가능 / 실행 중 / 사건·자원 대기 | BLOCKED는 조건이 만족되어 깨워진 뒤 READY로 이동한다. |
| Scheduler / dispatch | 스케줄러 / 실행 대상 배정 | 다음 프로세스를 고르고 문맥 교환을 수행한다. |
| FIFO / RR | First In First Out / Round Robin | 먼저 들어온 순서 / 같은 우선순위 프로세스에 CPU를 시간 단위로 순환 배분. |
| PIT / PIC | Programmable Interval Timer / Programmable Interrupt Controller | 주기적 타이머 인터럽트 / 하드웨어 IRQ 전달·마스킹 제어. |
| IRQ / EOI | Interrupt Request / End Of Interrupt | 하드웨어 인터럽트 요청 / PIC에 처리 완료를 알리는 신호. |
| tick / quantum / aging | 타이머 한 주기 / 배정 실행 시간 / 대기 우선순위 보정 | PIT 200Hz(명목 5ms), RR 20 tick=100ms, Aging 60 tick=300ms. |
| Base / effective priority | 기본 우선순위 / 실제 적용 우선순위 | Aging 및 직접 우선순위 상속을 반영해 스케줄링에 사용한다. |
| preemption / safe point | 선점 / 안전 지점 | CPU 사용권을 강제 전환하는 것 / 커널 상태가 일관되고 관련 조건을 만족해 전환 가능한 지점. |
| need_resched / preempt_count / IRQ depth | 스케줄 재요청 표시 / 선점 금지 중첩 횟수 / 인터럽트 실행 깊이 | 안전 지점의 전환 가능 여부를 판단하는 내부 정보. |
| Lock / atomic / IRQ-save | 락 / 원자적 연산 / 인터럽트 상태 보존 후 제한 | 공유 상태 보호 / 중간에 관찰되지 않는 연산 / IF를 보존하면서 짧은 임계구간 처리. |
| Blocking Lock / Wait Queue | 대기형 락 / 대기 큐 | 락을 얻을 수 없으면 CPU를 양보하고 조건이 바뀔 때까지 기다린다. |
| lost wakeup / priority inheritance | 대기 등록 경쟁으로 깨우기 누락 / 우선순위 상속 | 대기와 wakeup을 원자적으로 연결하고 높은 우선순위 대기자의 우선순위를 락 소유자에게 직접 전달한다. |
| spawn / reap / exit record | 새 프로그램 실행 / 종료 자원 회수 / 종료 결과 기록 | 종료 후 다른 스택에서 실행 자원을 회수하고 작은 종료 기록을 별도로 남긴다. |
| idle / hlt | 실행 대상 없음 상태 / CPU 정지 대기 명령 | 실행 가능한 프로세스가 없을 때 인터럽트를 기다린다. |
| rollover / stale reference / generation | 번호 범위 순환 / 이전 자원에 대한 낡은 참조 / 재사용 세대 번호 | PID·객체 ID를 재사용할 때 새 객체를 예전 객체로 잘못 인식하지 않도록 한다. |

## 5. System Call, 파일 시스템 및 IPC

| 용어 | 원어 / 뜻 | ToyOS에서의 의미 |
|---|---|---|
| syscall / wrapper / dispatcher | 시스템 호출 / 호출을 감싸는 함수 / 번호별 요청 분기 | User Runtime이 int 0x80으로 커널 서비스를 요청하고 ABI에 맞는 결과를 받는다. |
| uapi / errno / enum | User API 헤더 / 오류 코드 / 열거형 | 사용자·커널이 공유하는 호출 규약과 표준화된 오류 반환. |
| copy-in / copy-out | 사용자→커널 복사 / 커널→사용자 복사 | 주소·길이·권한을 확인하고 사용자 입력을 커널 사본으로 다룬다. |
| argc / argv / NUL | argument count / argument vector / 값이 0인 문자 | 인수 개수/문자열 배열/문자열 종료 문자. |
| foreground / background | 전경 / 배경 실행 | 전경 프로세스는 콘솔 입력을 소유하고 Shell이 종료를 대기할 수 있다. 배경 실행은 Shell이 계속 명령을 받도록 한다. |
| cwd / chdir / tokenizer / parser | Current Working Directory / change directory / 토큰 분리기 / 구문 분석기 | Shell의 현재 경로·이동과 입력 문자열을 해석하는 단계. |
| FS / ATA / PIO | File System / AT Attachment / Programmed I/O | 파일 저장 체계 / 디스크 연결·명령 인터페이스 / CPU가 I/O 포트를 직접 전송하는 방식. |
| BSY / DRQ / ERR / DF | Busy / Data Request / Error / Device Fault | ATA 상태 비트. 여기서 DF는 장치 오류이며 CPU Double Fault와 다른 의미이다. |
| Sector / Block / LBA | 디스크 섹터 / 파일 시스템 블록 / 논리 섹터 주소 | 이 설계에서 섹터 512B, 블록 4KiB=8섹터. |
| mount / format / RO | 파일 시스템 연결 / 디스크 초기화 / Read-Only | 디스크 형식을 검사해 사용 가능하게 하거나 초기화한다. 심각한 손상은 읽기 전용으로 제한하거나 연결을 거절한다. |
| Superblock / inode / directory entry | FS 전체 정보 / 파일·디렉터리 메타데이터 / 이름→inode 연결 | 이름 탐색과 실제 데이터 블록 탐색을 분리한다. |
| B+ Tree / separator / leaf / root | 트리 기반 인덱스 / 탐색 기준 키 / 말단 노드 / 루트 노드 | 논리 파일 블록→실제 디스크 블록을 탐색한다. 삭제 시 단순화된 저점유율 정책을 사용한다. |
| Cache / write-through / flush | 캐시 / 쓰기 즉시 하위 저장 장치 반영 / 저장 완료 요구 | 데이터와 메타데이터를 캐시하되 쓰기 순서 및 장치 완료를 검사한다. |
| LRU / Clock | Least Recently Used / 순환 참조비트 기반 교체 | 소규모 캐시의 교체 정책 후보. 아직 확정하지 않았다. |
| EOF / LE | End Of File / Little Endian | 파일 끝 위치 / 낮은 바이트를 먼저 사용하는 데이터 표현. |
| Journaling / crash atomicity / dirty | 변경 기록 기반 복구 / 중단에도 작업 단위 원자성 / 미완료 변경 표시 | 이번 범위는 journaling이 없는 제한 복구이며 전원 차단 시 완전 원자성을 보장하지 않는다. |
| IPC / SHM | Inter-Process Communication / Shared Memory | 프로세스 간 통신 / 여러 주소 공간에 같은 물리 프레임을 매핑하여 데이터 공유. |
| Message Queue / nonblocking | 메시지 큐 / 대기하지 않는 방식 | FIFO 메시지 교환; 큐 상태에 따라 대기하거나 E_AGAIN 등으로 실패를 반환한다. |
| ref count / destroy pending | 참조 수 / 삭제 요청 상태 | 새 연결을 금지하고 최종 참조 제거가 이뤄진 뒤 자원을 반환한다. |

## 6. 개발과 검증

| 용어 | 원어 / 뜻 | ToyOS에서의 의미 |
|---|---|---|
| C / NASM / GCC / ld / Make | C 언어 / Netwide Assembler / GNU Compiler Collection / 링커 / 빌드 자동화 도구 | 커널 컴파일·어셈블·링킹·이미지 생성에 사용한다. |
| CI / TDD | Continuous Integration / Test-Driven Development | 코드 변경 시 자동 빌드·검증 / 실패하는 테스트부터 작성해 구현하는 개발 방식. |
| Unit / integration / regression / smoke test | 단위 / 통합 / 회귀 / 기본 동작 검사 | 모듈 단독 기능 / 모듈 간 협력 / 이전 기능 보존 / 핵심 실행 가능 여부. |
| QMP / TCG | QEMU Machine Protocol / Tiny Code Generator | QEMU 제어 인터페이스 / 소프트웨어 CPU 에뮬레이션 방식. 현재 boot smoke가 headless QEMU의 VGA 메모리 확인에 활용한다. |
| VGA / Serial | Video Graphics Array / 직렬 통신 | 콘솔과 진단 출력 장치. |
| PASS / FAIL / NOT RUN | 통과 / 실패 / 미실행 | 실제 테스트 결과를 기록하는 상태. 목표 설계의 테스트 목록은 실행 결과가 아니다. |
| KiB / MiB / Hz / ms | 2^10 bytes / 2^20 bytes / 초당 횟수 / 밀리초 | 메모리·디스크 크기 및 시간의 단위. |
