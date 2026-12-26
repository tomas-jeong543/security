# ToyOS v0.4 — Bootloader / Kernel Entry 상세 설계

2026-12-26 · 설계 확정, 구현 및 QEMU 검증 전 · [공통 DD](DD_v0.4.md) · [AD](AD_v0.4.md) · [SRS](SRS_v0.4.md) · [결정 이력](DECISIONS_v0.4.md)

## 0. 이 문서를 처음 읽는 개발자를 위한 안내

### 0.1 먼저 이해해야 할 문제

BIOS는 OS 전체를 실행해 주지 않는다. **부팅 디스크의 첫 512바이트를 RAM에 적재하고 실행을 시작할 뿐**이다. 따라서 ToyOS가 커널을 실행하려면 스스로 디스크에서 커널을 읽고, 사용 가능한 RAM을 확인하고, 손상 여부를 검사하고, CPU를 32비트 실행 환경으로 전환해야 한다.

이 시작 과정을 Bootloader가 담당한다. 512바이트인 첫 섹터 안에 모든 기능을 넣기는 어렵기 때문에, 작은 **Stage 1(초기 로더)**이 더 큰 **Stage 2(커널 로더)**를 적재하는 두 단계 구조를 사용한다. 이후 **Kernel Entry(C 커널 실행 준비 코드)**를 거쳐 **Kernel Main(운영체제 초기화의 시작)**으로 실행을 넘긴다.

| 읽는 순서 | 여기서 얻을 수 있는 정보 |
|---|---|
| §1~2 및 [Component Diagram](uml/v0.4/14_boot_components.svg) | 누가 무엇을 담당하고 어떤 기능에 의존하는지 |
| §3 및 [메모리 배치도](uml/v0.4/16_boot_memory.svg) | 디스크에 저장되는 정보와 RAM에 적재되는 주소의 차이 |
| §4 및 [자료구조도](uml/v0.4/17_boot_data.svg) | Bootloader와 BIOS/Kernel이 어떤 데이터 형식으로 통신하는지 |
| §5 및 [Sequence](uml/v0.4/05_sequence_boot.svg) / [Activity](uml/v0.4/15_boot_activity.svg) | 실제 시간 순서, 성공 조건, 재시도 및 실패 시 처리 |
| §6~8 | 코드 작성 시 지켜야 할 세부 함수 계약·오류 규약·상위 요구사항 연결 |

### 0.2 핵심 용어 (먼저 이름과 역할을 연결)

| 용어 | 처음 보는 개발자가 알아야 할 의미 |
|---|---|
| BIOS (Basic Input/Output System) | PC 펌웨어. CPU가 부팅할 때 초기 환경을 만들고 디스크 읽기 등 서비스를 제공한다. |
| Real Mode / Protected Mode | 초기 BIOS 호환 실행 방식 / x86의 보호된 실행 방식. ToyOS의 32비트 C 커널은 후자에서 실행된다. |
| EDD (Enhanced Disk Drive), INT 13h | BIOS 디스크 접근 서비스의 확장 규약. 이 프로젝트에서는 AH=41h로 지원 여부를 확인하고 AH=42h로 LBA 기반 읽기를 수행한다. INT는 BIOS 서비스를 호출하는 CPU 명령이다. |
| LBA (Logical Block Address) / DAP (Disk Address Packet) | 디스크 섹터의 순서 번호 / BIOS 읽기 요청을 담은 16바이트 구조체. LBA는 RAM 주소가 아니다. |
| E820, INT 15h | BIOS의 시스템 메모리 맵 조회 기능. 각 물리 주소 영역의 시작·길이·타입을 반환한다. 메모리를 직접 할당해 주는 기능은 아니다. |
| BootInfo | Stage 2가 E820 결과와 부팅 디스크 정보 등을 저장하여 Kernel에 전달하는 공통 자료구조. |
| Kernel Header / CRC32 | 빌드 시 만든 커널의 실제 길이와 오류 검출값 / 실제 적재 데이터가 그 검증값과 일치하는지 확인하는 연산. |
| A20 / GDT (Global Descriptor Table) | 물리 주소의 20번 비트를 사용할 수 있게 하는 제어 / 32비트 실행 환경의 코드·데이터 세그먼트 속성 표. |
| BSS / NOLOAD | 초기값 없이 0으로 시작해야 하는 정적 변수 영역 / 파일에 적재할 데이터 없이 런타임 RAM으로 확보하는 링커 영역. |
| Guard / IDT / TSS | 커널 스택 경계 보호용 페이지 / 인터럽트·예외 처리 진입점 표 / 권한 전환 등에 필요한 CPU 상태 정보 구조체. |
| ABI (Application Binary Interface) | C와 Assembly 사이에서 자료구조 크기·정렬·함수 인수·레지스터 보존을 일치시키는 계약. |
| Commit Point | 단계가 성공한 뒤 결과를 사용 가능한 상태로 넘기는 경계. 예: 디스크 읽기 성공 후에만 다음 블록 주소로 이동. |

다른 약어는 [프로젝트 용어집](GLOSSARY_v0.4.md)을 참고한다. 그림에서는 용어의 기능을 먼저 쓰고 BIOS 명령 번호는 부가 정보로 표기한다.

## 1. 목적과 범위

BIOS에서 32-bit x86 커널까지 제어권을 안전하게 전달한다. Bootloader는 런타임 5계층 밖의 일회성 시작 경로이며 FS/Heap/Lock Manager/IPC에 의존하지 않는다. 기존 QEMU 단일 CPU·32MiB 기준 RAM, BIOS EDD, 별도 64MiB FS 디스크 정책을 유지한다. 실제 물리 장치/CHS/UEFI/ELF 로더/암호학적 인증은 범위 밖이다. CRC32는 우발적 손상 검출이지 악의적 변조 방어가 아니다.

**현 구현과 목표를 구별한다.** main의 현재 boot12.asm/Makefile/linker.ld는 32KiB boot + 40KiB kernel(80 sectors)을 사용한다. 본 DD는 승인된 목표 32KiB + 256KiB(512 sectors)를 정의한다. 구현, 빌드 및 부팅 시험은 이 문서 변경으로 수행되지 않는다. 세부 명칭·Magic·오류 번호·scratch 주소 등 별도 선택하지 않은 값은 구현 계약 기본값이며 검증 시 변경 추적한다.

## 2. 책임 및 의존 관계

### 2.1 전체 실행 경로

먼저 BIOS → Stage 1 → Stage 2 → Kernel Entry → Kernel Main의 순서로 실행한다. Stage 1은 커널을 직접 읽지 않는다. Stage 2가 커널을 읽고 **실행해도 안전한지 확인한 뒤** 제어권을 넘긴다. Kernel Entry는 C 코드 실행에 필요한 마지막 준비를 한다.

![Bootloader 구성요소 및 의존 관계](uml/v0.4/14_boot_components.svg)

**그림 읽는 법:** 상단에서 실행 순서를 먼저 따라간다. 좌측 중단은 BIOS가 제공하는 외부 서비스와 요청하는 컴포넌트를, 우측 중단은 Stage 2의 내부 기능 분리를 보여준다. 마지막 행은 BootInfo의 작성·전달·복사 관계다. 동일 컴포넌트가 여러 패널에 보이는 것은 별도 인스턴스가 아니라 설명 관점이 달라서다.

| 기호 | 의미 | 예시 |
|---|---|---|
| 보라색 실선 화살표 | 실행 제어권 전달(jump 또는 call). 화살촉 방향의 실행을 시작한다. | Stage 1 → Stage 2 |
| 파란색 점선 화살표 (열린 화살촉) | 호출자 → 의존하는 서비스/보조 함수. 일반적인 루틴 호출 관계이지 다음 실행 단계가 아니다. | Stage 2 디스크 읽기 → BIOS 디스크 서비스 |
| 초록색 점선 화살표 (채워진 화살촉) | 데이터 작성·참조·복사 방향. 함수 호출을 의미하지 않는다. | E820 수집 → BootInfo, Kernel Main에서 복사 |
| 빨간색 실선 화살표 | 필수 검증 실패 시 공통 중단 경로. 다음 부팅 단계로 진행하지 않는다. | Stage 2 → boot_fail |

### 2.2 컴포넌트별 책임

| 컴포넌트 | 책임/소유 | 금지·후조건 |
|---|---|---|
| BIOS | 첫 섹터 적재(0x7C00), DL 전달, EDD/E820 서비스 | Protected Mode 진입 이후 BIOS 서비스 호출 금지 |
| Stage 1 | 초기 Real Mode 환경, DL 보존, EDD 지원 확인, Stage 2 총 63섹터 적재 | 510B 이내 코드+데이터, 0xAA55 시그니처; 커널 자체 읽기 제거 |
| Stage 2 | BootInfo 작성, 필수 주소 검증, 헤더 검사, 커널 분할 읽기, 전체 CRC32, A20 검증, GDT/PM/SS/ESP/IF 설정 | 검증 실패 시 Kernel Entry 호출 금지; BIOS 호출은 PM 진입 전까지만 |
| Kernel Entry | DS/ES/FS/GS, EBP, DF 초기화, BSS zero, BootInfo 인계, C kernel_main 호출 | SS/ESP, A20/GDT/PM 중복 초기화 금지; IF=0 유지 |
| Kernel Main (L3) | BootInfo 재검증 및 커널 내부 복사, 런타임 정적 영역 검증, 커널 GDT/TSS/IDT 및 후속 초기화 조정 | Bootloader GDT 교체 및 참조 종료 전 회수 금지; IRQ/PG/Ring3 활성화 조건은 AD 준수 |

### 2.3 기능을 나눈 이유

Stage 2가 모든 로직을 한 함수에서 처리하면 디스크 실패, 메모리 범위 오류, CRC 불일치를 구분하기 어렵다. 따라서 각 기능이 맡은 검사만 수행하고, Stage 2 조정자가 다음 단계로 넘어갈 수 있는지 판단하도록 구성한다.

기능 분리는 B안: E820, EDD, image/CRC, A20, diagnostics, entry 각각의 책임을 보조 함수/모듈로 나누되 Stage 1 크기 한도 때문에 공통 소스 매크로/짧은 루틴 재사용을 허용한다. 실질 실행 경로 중복(커널 읽기, SS/ESP 설정)은 제거한다.

## 3. 빌드·이미지·물리 메모리 배치

### 3.1 디스크 이미지 (512B sector, [start,end) 표기)

**디스크 위치와 RAM 주소는 다르다.** LBA는 디스크상의 512바이트 섹터 번호이고, 물리 주소는 데이터를 RAM에 놓을 위치다. 예를 들어 LBA 64를 0x10000에 적재한다는 것은 디스크의 64번째 섹터에서 읽은 바이트를 RAM 0x10000부터 쓰는 것이다. 숫자가 같을 필요가 없다. [start,end)는 끝 주소를 포함하지 않으므로 크기는 end−start다.

커널의 최대 예약 크기는 256KiB로 고정하지만 실제 바이너리가 그만큼 크다는 뜻은 아니다. 빌드 시 부족한 부분을 0으로 채워 이미지를 구성한다. 헤더는 마지막 Bootloader 섹터에 별도로 두어 기존 커널 시작 LBA 64와 실행 주소 0x10000을 유지한다.

| LBA | 바이트 | 역할 |
|---|---:|---|
| 0 | 512 | Stage 1, 마지막 2B 55 AA |
| 1–62 | 31,744 | Stage 2 코드/데이터/임시 GDT, 62 sectors 상한 |
| 63 | 512 | 검증용 Kernel Header 전용 섹터, 남는 바이트 0 |
| 64–575 | 262,144 | 커널 raw binary + 0 패딩, 고정 512섹터 |

총 576섹터=294,912B=288KiB. Stage 1은 LBA1~63을 한 번의 63-sector 전송(재시도 가능)으로 0x7E00~0xFC00에 적재하므로 헤더도 함께 적재된다. LBA63의 물리 주소는 0xFA00이고 Stage 2의 실행/데이터 범위는 [0x7E00,0xFA00)이다. 별도 파일시스템 디스크와 혼동 금지. 기존 CV-01 고정 적재 모델을 유지하여 512섹터 전체를 읽되 CRC는 헤더에 기록된 실제 raw 길이만 대상으로 한다.

**빌드와 부팅은 서로 다른 시점이다.** 개발자 컴퓨터에서 Makefile이 커널을 링크하고 CRC32와 실제 길이를 기록한 헤더를 생성한다. QEMU 부팅 시에는 Stage 2가 그 헤더를 RAM에서 읽어 검증한다.

Makefile은 sector size, boot sectors, kernel max sectors, chunk sectors, load/BootInfo/stack 주소를 하나의 원천으로 관리한다. NASM 상수 include, C용 공개 ABI 상수, linker의 -defsym 또는 생성 include를 동일 원천에서 생성한다. `kernel.elf` → objcopy `kernel.bin` → 길이/CRC 헤더 생성 → 패딩 → Stage 1/2 조립 + header 결합 → `os12.img`. 의존성은 상수·헤더 변경 시 해당 산출물 재생성 보장. 빌드 검사: boot signature, 각 영역 크기 및 LBA/주소 산술, 0 < actual_size ≤ 262144, entry offset 0, file_end-start·실제 파일 크기 일치, linker ASSERT `__kernel_end <= __guard_start`; `.paging` 등 NOLOAD는 raw 길이/CRC에 포함하지 않는다. 실패하면 새 이미지 공개하지 않는다.

### 3.2 물리 메모리 (목표, E820 검사 필수)

![디스크 이미지와 물리 메모리 배치](uml/v0.4/16_boot_memory.svg)

그림 왼쪽에서 섹터 단위로 저장되는 이미지, 오른쪽에서 실제 RAM 주소를 확인할 수 있다. BootInfo는 디스크에서 읽는 데이터가 아니라 Stage 2가 새로 생성하는 RAM 자료구조다. 초기 스택은 하향 성장하고 Guard Page는 Paging이 활성화된 후 접근을 차단한다. 현재의 예약 자체가 실제 차단을 보장하지는 않는다.

| 물리 범위 [start,end) | 소유와 수명 |
|---|---|
| 0x0000–0x0500 | IVT/BDA; BIOS 데이터 보존 |
| 0x5000–0x6000 | 독립 BootInfo 4KiB; BSS zero 무관; Kernel이 안전한 내부 복사 후 참조 종료, 이후 회수 가능 |
| 0x6000–0x6004 | A20 검사 scratch 후보(1B 사용), 기존 값 복원; 아래 stack과 분리 |
| 0x6004–0x7C00 | 초기 Real Mode stack 예약(SS=0, SP=0x7C00, 하향 성장), 경계 초과 금지 |
| 0x7C00–0x7E00 | Stage 1 / boot signature |
| 0x7E00–0xFA00 | Stage 2 / 임시 GDT, 커널 GDT 전환 후 참조 0 확인 |
| 0xFA00–0xFC00 | Kernel Header, 검증 완료 후 더 이상 사용하지 않음 |
| 0x10000–0x50000 | 고정 256KiB raw/padding 적재; BSS와 겹치는 패딩은 이후 BSS zero로 초기화 |
| actual file end–0x8B000 | 초기 `.bss`/정적 영역; linker가 실제 끝 확정, load 예약과 중복 표현 가능하나 다른 살아 있는 자원과 중첩 금지 |
| 0x8B000–0x8C000 | guard 예약(실제 미매핑은 Paging 단계) |
| 0x8C000–0x90000 | 16KiB initial Kernel Stack top=0x90000 |
| 0xB8000–0xB9000 | VGA MMIO; usable RAM 검사 대상 아님 |
| 0x100000 이상 | 기존 AD의 PD/PT, pool, heap, process arena와 SHM 배치 유지. A20 high scratch 후보 0x106000은 아직 초기화되지 않은 RAM 내부 1B를 잠시 사용하고 반드시 복원 |

**영역 사용 원칙.** Stage 1은 아직 E820을 얻지 못했으므로 기존 저주소 bootstrap의 사용을 전제로 하며 BIOS 관례/EBDA 경계 및 저주소 범위를 Stage 2에서 재검증한다. Stage 2는 E820으로 BootInfo/실사용 stack/loader/header, kernel 시작~guard 끝 및 초기 stack 등 부팅에 필요한 범위와 A20 scratch가 usable인지 검증한다. 넓은 초기 정적 예약의 연속 usable 요구는 안전한 보수적 기본값이며 BSS 끝은 linker가 보장한다. 

**커널 초기화와 회수.** Kernel은 이후 전체 AD 예약 영역(32MiB 환경)과 실제 linker symbol 범위를 검증하고 부족/중첩 시 정지한다. low BIOS reserved/EBDA/ROM은 임의 RAM으로 취급하지 않는다. 주소·크기 비교는 overflow를 검사한 반개구간으로 수행한다. BootInfo를 복사한 뒤에도 해당 영역의 재사용은 별도 Memory Manager의 명시적 예약 해제 이후만 허용(자동 allocator 반환 아님).

## 4. 자료구조와 ABI

![Bootloader의 자료구조 및 데이터 관계](uml/v0.4/17_boot_data.svg)

다음 네 가지 구조는 역할이 서로 다르다. **BootInfo**는 Stage 2가 커널에 넘길 메모리 정보이고, **E820 Entry**는 그 안의 메모리 영역 한 건이다. **Kernel Header**는 빌드 도구가 작성하고 Stage 2가 검증하는 이미지 정보이며, **DAP**는 Bootloader가 BIOS에 디스크 읽기를 요청할 때 사용하는 인수 묶음이다.

이 자료구조들은 그대로 C와 Assembly의 경계를 넘으므로 컴파일러가 배치한 임의 패딩에 의존할 수 없다. 예를 들어 BootInfo offset +12는 시작 주소 0x5000에 12바이트를 더한 곳이라는 의미다.

모든 wire 숫자는 little-endian 고정 폭 정수. 내부 데이터 기본 4B 정렬(B안), 필수 하드웨어 정렬 및 아래 wire offset이 우선이다. C `sizeof`/`offsetof`, NASM offset assertions로 일치 확인. BootInfo와 E820의 64-bit 필드 정렬/ABI는 일반 C padding 추론에 의존하지 않는다.

### 4.1 BootInfo V1 (주소 0x5000, 예약 4096B, 실제 구조 3084B)

BootInfo를 독립 영역에 둔 이유는 Kernel Binary를 적재하거나 BSS를 초기화할 때 메모리 맵이 사라지지 않도록 하기 위해서다. Magic은 구조를 식별하는 고정 값(전체 무결성을 보장하지 않음), Version은 자료구조 버전 확인, Entry Count는 실제 기록된 엔트리 수다. 최대 128개를 예약하지만 실제 수집이 6개라면 앞의 6개만 사용한다.

| Offset | 크기 | 필드 | 계약 |
|---:|---:|---|---|
| 0 | 4 | magic | ASCII `TBIF` (기본값), 완성 후 기록 |
| 4 | 2 | version | 1 |
| 6 | 2 | entry_count | 1..128 |
| 8 | 1 | boot_drive | BIOS DL 원본 |
| 9 | 3 | reserved | 0 |
| 12 | 3072 | entries[128] | 각 24B, BIOS 순서 유지 |

**생명주기 및 소유권.** 나머지 1,012 B 예약 공간은 0이며 ABI에 포함하지 않는다.

1. Stage 2가 원본을 초기화하고 E820 결과를 작성한다. 수집 완료 시 Magic을 기록하므로 불완전한 데이터는 정상 BootInfo로 인계하지 않는다.
2. Kernel Entry는 부팅 정보 영역과 겹치지 않게 BSS를 0으로 초기화하고 포인터를 전달한다. 인계 후 원본은 읽기 전용 데이터로 취급한다.
3. Kernel Main이 검증하고 BSS 초기화가 끝난 정적 커널 소유 객체로 복사한다. 복사 성공 및 원본 참조 종료 전에는 원본을 해제하지 않는다.
4. 이후 메모리 관리자가 명시적으로 예약을 해제할 수 있다. 복사했다고 자동으로 allocator에 반환되는 것은 아니다.

20B E820 반환에는 없는 Attributes만 기본값으로 합성하고, BIOS 원본의 나머지 내용과 순서는 유지한다. 필수 검사 중 하나라도 실패하면 Kernel Entry로 진입하지 않는다.

### 4.2 E820 Entry (24B)

메모리 맵의 한 항목은 특정 물리 영역의 시작 주소, 길이 및 유형을 설명한다. 예를 들어 base=0x100000, length=0x200000, type=1이면 [0x100000,0x300000) 2 MiB가 가용 RAM이라는 뜻이다. BIOS는 20 B 기본 형식 또는 24 B 확장 형식을 반환할 수 있지만, ToyOS는 24 B 배열로 통일한다.

| Offset | 크기 | 필드 |
|---:|---:|---|
| 0 | 8 | base |
| 8 | 8 | length |
| 16 | 4 | type |
| 20 | 4 | attributes |

BIOS에 ECX=24 요청. ECX=20,24 모두 유효. 각 요청 전 attributes=1 초기화, 20B 반환 시 1(기본 enabled)로 합성, 24B이면 반환값 보존. 원본 순서·base/length/type 유지, 병합/정렬은 검증용 논리 연산에만 사용. 길이 0, 24B의 bit0=0인 항목은 가용 범위 판단에서 제외. Unknown/non-usable type은 예약 취급. base+length overflow는 오류. 최대 128개, 추가 entry가 필요하면 조용히 절삭하지 않고 중단한다 (완전한 map 없이 reserved 여부를 확정할 수 없음).

### 4.3 Kernel Header (LBA63, 0xFA00, 512B)

실제 커널 크기를 100 KiB라고 가정하면, 디스크에는 256 KiB 예약 공간(100 KiB raw + 156 KiB 패딩)이 있어도 CRC32 계산 범위는 실제 100 KiB뿐이다. 이를 알기 위해 실제 길이와 빌드 당시 CRC32를 헤더에 저장한다. 헤더와 BootInfo는 생성 시점과 역할이 전혀 다르다.

| Offset | 크기 | 필드 |
|---:|---:|---|
| 0 | 4 | magic: ASCII `TKRN` (기본값) |
| 4 | 4 | raw_size: 1..262144 bytes |
| 8 | 4 | crc32: CRC-32/ISO-HDLC, raw_size bytes 대상 |
| 12 | 500 | 0 padding |

별도 설정 파일/동적 포맷 파싱/가변 entry address 없음. header/padding/BSS/NOLOAD는 CRC 대상 아님. CRC의 신뢰성은 빌드된 header와 이미지의 우발적 불일치 검사에 한정.

### 4.4 DAP (16B, 4B aligned)

DAP는 BIOS 디스크 읽기에 전달하는 함수 인수 묶음과 비슷하다. 예를 들어 Stage 1은 시작 LBA=1, count=63, segment=0, offset=0x7E00을 작성한다. BIOS가 요청 성공 여부를 반환하고, Bootloader가 결과를 확인해야 다음 단계로 진행한다.

| Offset | 크기 | 필드 |
|---:|---:|---|
| 0 | 1 | size=0x10 |
| 1 | 1 | reserved=0 |
| 2 | 2 | sector_count |
| 4 | 2 | destination offset |
| 6 | 2 | destination segment |
| 8 | 8 | starting LBA |

각 시도마다 DAP 전체를 동일 요청으로 복원(BIOS가 count를 바꿀 수 있음). DS:SI로 전달, DL boot drive 재설정. 반환 CF/AH 및 해당 BIOS의 전송 완료 계약을 확인; 부분 완료는 성공으로 publish하지 않음.

## 5. 알고리즘과 제어권 인계

이 절은 전체 부팅 과정에서 **무엇을 먼저 해야 하고, 실패하면 왜 다음으로 넘어가면 안 되는지**를 규정한다.

![부팅 Sequence Diagram](uml/v0.4/05_sequence_boot.svg)

Sequence Diagram은 왼쪽부터 BIOS·Stage 1·Stage 2·Kernel Entry·Kernel Main의 개별 실행 주체를 배치했다. 세로 시간축을 따라 읽고 파란색 요청과 회색 응답을 짝지어 본다. 보라색 화살표는 다음 단계로 실행을 넘기는 관계다. 정상 경로만 표현하므로 실패와 반복의 전체 형태는 아래 Activity Diagram에서 확인한다.

![부팅 Activity Diagram](uml/v0.4/15_boot_activity.svg)

Activity Diagram의 중앙은 진행 순서, 마름모는 검사 성공 여부, 왼쪽은 디스크 읽기 재시도, 오른쪽은 공통 오류 중단이다. 디스크 읽기 외의 필수 검증은 실패 시 다음 단계로 진행하지 않는다.

### 5.1 Stage 1

**왜 필요한가?** BIOS가 첫 섹터만 적재하므로 Stage 1은 Stage 2와 헤더를 RAM에 올리고 제어권을 넘기는 최소 로더다. 커널 검증이나 32비트 전환은 Stage 2의 책임이다.

**실제 순서:**

1. BIOS entry의 CS:IP 표현을 정규화(0:7C00), CLI로 SS:SP 설정, DS/ES=0, CLD; BIOS 서비스에 필요한 Real Mode IRQ 상태 복구. DL 저장.
2. AH=41h/BX=55AAh로 EDD 지원 확인(CF clear, BX=AA55h, CX bit0).
3. LBA1 count63, segment 0 offset 0x7E00으로 읽는다. 이는 0x10000 경계를 넘지 않음. 총 5회 시도, reset 없음. 성공 후 Stage 2 entry(0:7E00)로 jump, DL 유지/복원. 실패 시 최소 VGA 원인 코드 표시 후 CLI/HLT loop. 510B 내 수용 여부는 빌드 검증 대상이다.

### 5.2 Stage 2: E820 수집과 범위 검증

**왜 필요한가?** 32 MiB RAM 설정이 있다고 모든 주소가 가용 RAM이라는 뜻은 아니다. BIOS 예약 영역이나 하드웨어 영역을 침범하지 않도록 메모리 맵을 수집하고, 사용할 모든 부팅 필수 범위가 실제로 사용할 수 있는 위치인지 검사한다.

**수집 과정:** BIOS가 한 번 호출될 때 하나의 Entry와 다음 호출에 사용할 EBX 값을 반환한다. EBX는 배열 인덱스가 아니므로 반환값을 그대로 사용한다.

1. BootInfo 4KiB 초기화; DL 보존, `EBX=0`으로 첫 E820 요청.
2. 매번 EAX=E820h, EDX=534D4150h, ECX=24, ES:DI=다음 entry 주소, attributes 초기값 1. 반환 CF, EAX=SMAP, ECX=20/24 검사; EBX를 다음 요청에 그대로 전달한다. 첫 CF set은 실패; 이전 정상 descriptor 뒤 CF set으로 종료하는 BIOS 계약은 정상 종료로 취급 가능, CF set이면 기타 반환 레지스터 무시. EBX=0이면 해당 descriptor 포함 후 완료. 128개 채울 경우 다음 continuation 유무 검사(필요 시 BootInfo의 사용하지 않는 예약 tail에 임시 24B scratch를 써 종료 확인, extra valid entry는 overflow); invalid progress/반복 토큰의 무한 루프는 제한된 호출 횟수로 차단. 빈 map 불허.
3. 모든 Entry의 주소 합산 초과(overflow), 확장 속성 및 타입을 검사한다. 필요한 범위가 가용 RAM으로 완전히 덮이는지 검증한다. 원본 배열을 정렬·병합하거나 변경하지 않는다. E820 20/24B 입력 호환과 예약 영역 중첩 검증은 서로 독립된 검사다.
4. BootInfo header 채움(완성 후 Magic publish). 부팅 예약, 실제 EBDA/BIOS 영역, 임시 stack, kernel/guard/initial stack 및 A20 scratch 검사 후 header 검사로 진행. BIOS E820 map만으로 펌웨어의 모든 영역을 신뢰하지 않고 알려진 예약 구간도 배제한다.

**범위 검증 알고리즘 (개념):**

- 입력: BIOS 메모리 맵, 필요한 물리 주소 범위 [start,end).
- 활성화된 비가용 Entry가 필요한 범위와 겹치면 즉시 실패. 길이와 끝 주소 계산에서 overflow도 검사한다.
- cursor를 start로 초기화한다. cursor를 포함하는 활성 Usable Entry들의 최대 끝 주소까지 전진한다. 더 전진할 수 없다면 빈 영역(hole)이므로 실패한다.
- cursor가 end 이상에 도달하면 성공한다. 서로 맞닿거나 겹치는 여러 Usable Entry의 합집합도 허용한다.

**범위 검증 예시:** [100,500)을 사용하려고 하고, Usable 영역이 [0,200), [200,350), [350,600)이라면 cursor는 100→200→350→600으로 전진하므로 성공한다. 중간에 빈 구간이나 활성 예약 영역이 포함되면 실패이다. 이 판단을 위해 원본 배열을 합쳐서 수정할 필요는 없다.

### 5.3 EDD 분할 적재

**왜 나누어 읽는가?** 커널 전체 256 KiB를 하나의 대용량 BIOS 읽기 요청으로 보내지 않고, 64 섹터(32 KiB)씩 읽는다. 전송 제약과 64 KiB 주소 경계 조건을 지킬 수 있고 실패한 블록만 재시도할 수 있다.

| 블록 | 시작 LBA | RAM 목적지 | 남은 읽기 섹터(성공 후) |
|---|---:|---|---:|
| 최초 | 64 | 0x10000 | 448 |
| 두 번째 | 128 | 0x18000 | 384 |
| 마지막 | 512 | 0x48000 | 0 |

**반복 규약:**

1. 초기 상태는 시작 LBA=64, 물리 주소(PA)=0x10000, 남은 섹터=512다. 각 블록의 count는 64, 남은 섹터 수, 현재 64 KiB 물리 경계까지 가능한 섹터 수 중 최솟값이다. 현재 배치에서는 항상 64가 된다.
2. 요청 전에 주소 overflow, 64 KiB 경계, 이미지/예약 영역 밖 접근을 검사한다. 목적지의 Real Mode 주소는 `segment=PA>>4, offset=PA&0xF`로 구성한다(16-bit segment 표현 가능 범위).
3. DAP를 작성하고 INT 13h AH=42h를 호출한다. 실패하면 동일 LBA/PA/count로 최초 시도 포함 최대 5회 시도하고 reset은 하지 않는다. 매 시도마다 레지스터/DAP를 복원하며 부분 읽기도 실패로 취급한다.
4. 성공한 뒤에만 `LBA += count; PA += count*512; remaining -= count`를 실행한다. 이것이 현재 블록의 Commit Point다.
5. 마지막 LBA는 575이고 최종 주소는 0x50000(미포함), 총 8블록이다. CRC32 검증 전에는 실행 가능한 커널이라고 간주하지 않는다.

### 5.4 CRC32 (Real Mode, 적재 완료 후 1회)

**검증 단계의 목적:** 성공적으로 읽었다는 BIOS 반환값만으로 데이터 내용이 빌드 당시와 같음을 알 수는 없으므로, 빌드 시 기록한 CRC32와 적재 후 계산한 CRC32를 비교한다. 실제 raw 길이가 100 KiB라면 256 KiB 예약 공간 중 처음 100 KiB만 읽는다.

Real Mode 주소는 segment × 16 + offset으로 표현한다. 데이터가 64 KiB Offset 범위를 넘으면 새로운 세그먼트 창을 이용하지만 CRC 누적값은 초기화하지 않는다. 이는 적재 도중 계산하는 것이 아니라 전체 적재 후 한 번의 검증을 수행한다는 기존 결정에 부합한다.

**구현 계약:**

- 계산식: CRC-32/ISO-HDLC, 반사형 다항식 0xEDB88320, 초기값 0xFFFFFFFF, 최종 XOR 0xFFFFFFFF. 빌드와 부팅 계산식은 동일해야 한다(표준 검사 문자열 ASCII `123456789`의 결과=0xCBF43926).
- 데이터 접근: 0x10000부터 raw_size(최대 256 KiB)까지 순회한다. 16-bit Offset이 넘치지 않도록 segment:offset을 32 KiB 또는 64 KiB 미만 창마다 재설정하며, 남은 길이와 CRC 누적값은 32-bit로 유지한다.
- 알고리즘: bitwise 구현을 사용한다(테이블 불필요). 모든 raw 바이트에 단 하나의 CRC 누적값을 사용한다. **적재와 동시에 계산하는 방식이 아니라**, 적재가 전부 완료된 뒤 한 번 순회한다.
- 종료: raw_size에서 정확히 멈추며 패딩/BSS/헤더를 제외한다. DS 등 원래 레지스터를 복원하고 Header.crc32와 비교한다. 불일치 시 오류 후 정지; 추가 재적재 없음.

### 5.5 A20 → Protected Mode → Kernel Entry

#### 5.5.1 A20 활성화 확인

A20 주소선이 꺼져 있으면 주소의 20번 비트가 무시되어, 예를 들어 0x6000과 0x106000이 같은 물리 위치를 참조할 수 있다. 따라서 단순히 제어 포트를 변경한 뒤 성공으로 가정하지 않는다.

두 검사 주소의 원래 값을 보존한 다음 low=0x00, high=0xFF처럼 다른 값을 기록한다. 낮은 주소의 값이 유지되면 독립이고, 변했다면 주소가 중첩된 것으로 판단한다. 성공·실패 모두 원래 값을 복원한다. 주소는 앞서 E820/예약 범위 검사를 통과해야 한다.

**구현 계약:**

Fast A20 port 0x92의 bit1 set, bit0 clear(reset 방지), 기존 나머지 bit 보존. 검증은 저주소 scratch와 +1MiB의 안전한 두 주소의 alias 여부를 서로 다른 패턴으로 검사한다(예: 서로 다른 byte 기록 후 low가 바뀌었는지 확인). 두 원래 값을 먼저 보존, alias/비alias 어느 결과에서도 원본을 복원, IRQ 차단 및 segment 레지스터 복원. 검증 주소가 usable이고 아직 살아 있는 데이터/stack/GDT/BootInfo가 아님을 E820/레이아웃으로 보장. 실패 또는 검증 불가 시 중단; 대체 활성화 방법 없음(B안).

#### 5.5.2 32비트 실행 환경 전환

GDT는 기존 flat 32-bit ring0 null/code/data, selector 0x08/0x10 유지. 빌드 시 descriptor 크기, limit, base, selector, 이미지 내 위치 확인(A안); 별도 런타임 SGDT 검사 추가하지 않는다. CLI → LGDT → CR0.PE=1(PG는 0) → far jump(code selector) → SS=0x10, ESP=0x90000 → jump 0x10000. PM 진입 이후 BIOS 호출 금지. DS/ES/FS/GS 초기화는 Kernel Entry 담당이므로 해당 시점까지 일반 데이터 참조를 하지 않음. PM에서 IDT 없음에 따른 초기 예외 위험은 Kernel의 최소 IDT 설치 전까지 짧은 검증된 straight-line 경로로 제한한다; GDT 및 코드 검증을 생략하지 않는다.

**책임 경계:** Stage 2는 GDT 전환, 보호 모드, 커널 스택까지만 책임진다. 커널 코드 실행을 시작할 때까지 일반 데이터 레지스터를 사용한 접근은 하지 않는다. 이후 Kernel Entry가 데이터 세그먼트와 BSS를 준비한다. 임시 GDT는 Kernel GDT로 교체되고 더 이상 참조되지 않을 때까지 유지해야 한다.

#### 5.5.3 Kernel Entry와 Kernel Main

C kernel_main을 호출하려면 데이터 세그먼트, 스택 호출 규약 및 0으로 초기화되어야 하는 C 정적 변수들이 올바른 상태여야 한다. Stage 2가 이미 준비한 SS/ESP를 다시 설정하지 않고, 남은 초기화와 BootInfo 포인터 전달만 수행한다.

Kernel Entry: DS/ES/FS/GS=0x10; EBP=ESP; CLD; `[__bss_start,__bss_end)` byte-wise zero (NOLOAD paging 등 별도 영역은 소유 초기화 단계에서 zero), BootInfo 물리 주소 0x5000을 `kernel_main(const BootInfo *)`에 cdecl 32-bit argument로 전달(현 kernel_main(void)에서 향후 signature 변경, caller stack cleanup). Kernel Main 반환은 비정상으로 간주, halt. IF=0 유지 및 ESP 4B alignment(현 Makefile ABI), 상태 변경/초기화 책임 중복 없음. Entry는 no-return, kernel GDT 전환까지 임시 descriptor 메모리 유효.

## 6. 함수/인터페이스 계약

앞 절은 사람이 이해할 수 있는 전체 실행 순서이고, 이 절은 각 함수를 구현할 때 구체적으로 무엇을 입력받으며 무엇을 보장해야 하는지를 정리한 계약이다. 예를 들어 edd_read_block은 블록 읽기에 성공하기 전 다른 LBA나 목적지로 변경하지 않고, validate_range는 단지 메모리 사용 가능 여부를 판단하며 메모리를 직접 할당하지 않는다. 함수의 상세 명세를 확인할 때는 §5의 단계와 함께 읽으면 된다.

함수 이름과 호출 ABI는 설계 명칭이며 기존 코드에 존재한다고 주장하지 않는다. Real Mode 내부 `call/ret` helper는 CF=0 success, CF=1 failure, AL=BootError(실패) 또는 명시한 결과를 사용; BIOS wrapper에서 clobber를 차단하며 stack 균형과 DS/ES 복원(의도적 상태 변경 함수는 예외). 출력은 검증 전 외부 공개하지 않고 부팅 과정 중 실패 데이터는 버린 후 정지. 비동기 호출/재진입/Lock 없음; IRQ 상태는 BIOS 필요 범위에서만 허용, PM 전 CLI. 정상 결과의 보존 레지스터는 구현 ABI에서 BX/BP/SI/DI 및 segment 저장/복원(결과·BIOS continuation 등 명시적 출력은 예외), EAX/ECX/EDX scratch. 32-bit 연산 helper는 전체 레지스터 폭을 고려. Stage 1은 510B 한도 때문에 local register convention 사용 가능하나 경계 DL/stack/CS:IP 계약 유지.

| 함수/단계 | 입력 → 출력 | 전제 조건 및 실패/후조건 |
|---|---|---|
| stage1_start | BIOS DL → Stage 2 jump | 초기 stack/segments, EDD 지원; stage2 read 성공 전 jump 금지 |
| edd_check | DL → status | Real Mode; EDD signature/support 검사, 미지원 오류 |
| edd_read_block | DL, LBA, PA, count → status | DAP 유효/범위 검사; 최대 5회, 성공 전 다음 주소 갱신 금지 |
| collect_e820 | BootInfo entries ptr/capacity → count/status | zeroed scratch, BIOS real mode; raw order, normalized 24B; 실패 map 미공개 |
| validate_range | map, start, length → status | 64-bit overflow 검사 및 union coverage/reserved overlap; 읽기 전 검증 |
| validate_header | 0xFA00 → size/expected_crc/status | Magic, actual size/maximum 검사, 패딩 제외 |
| load_kernel | boot drive, load constants → status | range/header valid; block retry 후 complete, 외부 없음 |
| crc32_kernel | load base, raw_size → CRC | 모든 block read 완료, 32-bit accumulator, 16-bit window 관리, DS 복원 |
| verify_kernel | calculated CRC, header CRC → status | 일치해야 PM 진행 |
| enable_a20_checked | verified scratch locations → status | scratch 데이터 복원, alias 검사 성공 또는 halt |
| enter_protected_mode | validated image/map, GDT, stack constants → no return | CLI, LGDT, PE, far jump, SS/ESP, kernel jump |
| kernel_entry | PM+IF0+SS/ESP, BootInfo fixed PA → kernel_main | BSS zero, segment/DF/EBP 설정, pointer cdecl 전달 |
| bootinfo_import (Kernel Main) | const BootInfo* → kernel-owned copy/status | magic/version/count 검증, static copy; 성공 commit 전 원본 보존 |
| boot_fail | BootError → no return | VGA 진단, CLI/HLT loop; heap/BIOS after PM/lock 불사용 |

## 7. 오류·진단 및 생명주기 (DD-C09/C12/C18/C19)

선택 B: 실패 원인별 코드, 주요 단계 및 실패 VGA 출력. Serial 추가 없음. Stage1은 최소 표시, Stage2는 `S2`, `MAP`, `LOAD`, `CRC`, `A20`, `PM` 등 짧은 진행 표시; PM 전 마지막 표시는 전환 예정임을 뜻한다. 출력 문자열은 예시, 코드 enum 값은 기본 계약이며 문서와 구현 동기화.

| BootError 기본값 | 실패 | 대응 |
|---|---|---|
| 0x01 EDD_UNSUPPORTED | EDD 미지원 | halt |
| 0x02 STAGE2_READ | stage2 5회 실패 | halt |
| 0x03 E820_INVALID | map/SMAP/size/진전 실패 | halt |
| 0x04 E820_OVERFLOW | 엔트리/주소 overflow | halt |
| 0x05 MEMORY_RANGE | usable 부족/reserved overlap | halt |
| 0x06 HEADER_INVALID | magic/size 범위 실패 | halt |
| 0x07 KERNEL_READ | kernel block 5회 실패 | halt |
| 0x08 KERNEL_CRC | CRC 불일치 | halt |
| 0x09 A20_FAILED | alias 또는 검사 불가 | halt |
| 0x0A BOOTINFO_INVALID | kernel import 실패 | 안전한 kernel 진단/halt |

**공통 실패 처리의 목적:** 읽기나 검증이 완료되지 않은 커널을 실행하는 것이 가장 위험하므로, 필수 조건에 실패하면 안전하게 정지한다. 아직 Heap이나 Lock 등이 만들어지지 않았으므로 VGA에 최소한의 원인만 출력하고 그 기능들에 의존하지 않는다.

모든 실패 공통: 실패한 block/CRC 등은 불완전 상태로 남되 실행되지 않음. 반복 호출은 read retry 제외 없음. CLI+HLT loop, 호출자 반환 없음. GDT build validation 실패는 빌드 거부(런타임 오류 코드 요구 없음). 상태 전이: BIOS → Stage1Loaded/Stage2Loaded → MapValidated → ImageLoaded → ImageVerified → A20Verified → PMReady → KernelEntry → KernelOwnedBootInfo. 단계 이전에는 후속 상태를 사용하지 않는다. 실패는 absorbing Halt. BootInfo publish와 Kernel copy commit은 별도; GDT 전환 후 참조가 없어지고 Kernel 메모리 정책이 허용할 때만 이전 loader 메모리 회수 가능. CLI만으로 일반 동시성 계약을 대체하지 않으며 이 경로는 단일 CPU boot 전용이다.

## 8. 추적성과 구현 준비

| 상위 계약 | DD 대응 |
|---|---|
| FR-01 / UC-02, CV-01 | §3, §5, §7 — EDD, CRC, A20, 정상/실패 인계 |
| FR-09, CV-02/03/05 | §3.2, §4, §5.2 — E820, stack/guard/NOLOAD, reserved 검증 |
| FR-28, NFR-04/07 | §6–7 — fail-stop, 진단, 명시적 초기화 |
| NFR-05, KD-10, DD-C17/21/22 | §2, §5–6 — 5계층 외 boot boundary, 소유/의존성 |
| DD-C18/19/23 | §4, §6–7 — 상태·수명·C/NASM wire 및 entry ABI의 boot 범위 상세화 |
| TC-01/14 및 TC-03 (Test Plan) | 이미지 검사, 정상/실패 부팅, E820 범위/형식, linker 정합성; 시험은 별도 단계 |

아래 [부팅 및 커널 초기화 구조도](uml/v0.4/13_boot_initialization_architecture.svg)는 Bootloader가 보장하는 상태와 그 이후 Kernel Main이 조정하는 큰 초기화 단계의 관계를 나타낸다. Kernel Main의 각 함수별 정확한 초기화 순서는 이후 상세 설계에서 다룬다.

![부팅 및 커널 초기화 구조](uml/v0.4/13_boot_initialization_architecture.svg)

상위 계획의 다른 컴포넌트 ABI/정적 풀 크기/초기화 순서는 변경하지 않는다. 구현 전 검증 항목: 510B Stage1 budget, Stage2≤31KiB, 20/24B 반환 및 경계 케이스, 64KiB 경계/DAP retry, CRC vector/실제 크기, A20 scratch 안전성, BSS/BootInfo 겹침, GDT/entry cdecl stack, QEMU 정상 및 손상 이미지 정지. 테스트 케이스/결과는 Test Plan과 실행 기록에 둔다. 전체 DD 완료 후 TODO skeleton을 준비하며 사용자가 직접 구현할 최소 30% 학습 범위를 보존한다. 이 DD에서는 구현 코드, 테스트 실행 결과, TODO 비율 달성을 주장하지 않는다.
