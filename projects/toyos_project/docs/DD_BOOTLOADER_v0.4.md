# ToyOS v0.4 — Bootloader / Kernel Entry 상세 설계

2026-12-26 · 설계 확정, 구현 및 QEMU 검증 전 · [공통 DD](DD_v0.4.md) · [AD](AD_v0.4.md) · [SRS](SRS_v0.4.md) · [결정 이력](DECISIONS_v0.4.md)

## 1. 목적과 범위

BIOS에서 32-bit x86 커널까지 제어권을 안전하게 전달한다. Bootloader는 런타임 5계층 밖의 일회성 시작 경로이며 FS/Heap/Lock Manager/IPC에 의존하지 않는다. 기존 QEMU 단일 CPU·32MiB 기준 RAM, BIOS EDD, 별도 64MiB FS 디스크 정책을 유지한다. 실제 물리 장치/CHS/UEFI/ELF 로더/암호학적 인증은 범위 밖이다. CRC32는 우발적 손상 검출이지 악의적 변조 방어가 아니다.

**현 구현과 목표를 구별한다.** main의 현재 boot12.asm/Makefile/linker.ld는 32KiB boot + 40KiB kernel(80 sectors)을 사용한다. 본 DD는 승인된 목표 32KiB + 256KiB(512 sectors)를 정의한다. 구현, 빌드 및 부팅 시험은 이 문서 변경으로 수행되지 않는다. 세부 명칭·Magic·오류 번호·scratch 주소 등 별도 선택하지 않은 값은 구현 계약 기본값이며 검증 시 변경 추적한다.

## 2. 책임 및 의존 관계

![Boot components](uml/v0.4/14_boot_components.svg)

| 컴포넌트 | 책임/소유 | 금지·후조건 |
|---|---|---|
| BIOS | 첫 섹터 적재(0x7C00), DL 전달, EDD/E820 서비스 | Stage 2 이후 커널 서비스로 사용하지 않음 |
| Stage 1 | 초기 Real Mode 환경, DL 보존, EDD 지원 확인, Stage 2 총 63섹터 적재 | 510B 이내 코드+데이터, 0xAA55 시그니처; 커널 자체 읽기 제거 |
| Stage 2 | BootInfo 작성, 필수 주소 검증, 헤더 검사, 커널 분할 읽기, 전체 CRC32, A20 검증, GDT/PM/SS/ESP/IF 설정 | 검증 실패 시 Kernel Entry 호출 금지; BIOS 호출은 PM 진입 전까지만 |
| Kernel Entry | DS/ES/FS/GS, EBP, DF 초기화, BSS zero, BootInfo 인계, C kernel_main 호출 | SS/ESP, A20/GDT/PM 중복 초기화 금지; IF=0 유지 |
| Kernel Main (L3) | BootInfo 재검증 및 커널 내부 복사, 런타임 정적 영역 검증, 커널 GDT/TSS/IDT 및 후속 초기화 조정 | Bootloader GDT 교체 및 참조 종료 전 회수 금지; IRQ/PG/Ring3 활성화 조건은 AD 준수 |

기능 분리는 B안: E820, EDD, image/CRC, A20, diagnostics, entry 각각의 책임을 보조 함수/모듈로 나누되 Stage 1 크기 한도 때문에 공통 소스 매크로/짧은 루틴 재사용을 허용한다. 실질 실행 경로 중복(커널 읽기, SS/ESP 설정)은 제거한다.

## 3. 빌드·이미지·물리 메모리 배치

### 3.1 디스크 이미지 (512B sector, [start,end) 표기)

| LBA | 바이트 | 역할 |
|---|---:|---|
| 0 | 512 | Stage 1, 마지막 2B 55 AA |
| 1–62 | 31,744 | Stage 2 코드/데이터/임시 GDT, 62 sectors 상한 |
| 63 | 512 | 검증용 Kernel Header 전용 섹터, 남는 바이트 0 |
| 64–575 | 262,144 | 커널 raw binary + 0 패딩, 고정 512섹터 |

총 576섹터=294,912B=288KiB. Stage 1은 LBA1~63을 한 번의 63-sector 전송(재시도 가능)으로 0x7E00~0xFC00에 적재하므로 헤더도 함께 적재된다. LBA63의 물리 주소는 0xFA00이고 Stage 2의 실행/데이터 범위는 [0x7E00,0xFA00)이다. 별도 파일시스템 디스크와 혼동 금지. 기존 CV-01 고정 적재 모델을 유지하여 512섹터 전체를 읽되 CRC는 헤더에 기록된 실제 raw 길이만 대상으로 한다.

Makefile은 sector size, boot sectors, kernel max sectors, chunk sectors, load/BootInfo/stack 주소를 하나의 원천으로 관리한다. NASM 상수 include, C용 공개 ABI 상수, linker의 -defsym 또는 생성 include를 동일 원천에서 생성한다. `kernel.elf` → objcopy `kernel.bin` → 길이/CRC 헤더 생성 → 패딩 → Stage 1/2 조립 + header 결합 → `os12.img`. 의존성은 상수·헤더 변경 시 해당 산출물 재생성 보장. 빌드 검사: boot signature, 각 영역 크기 및 LBA/주소 산술, 0 < actual_size ≤ 262144, entry offset 0, file_end-start·실제 파일 크기 일치, linker ASSERT `__kernel_end <= __guard_start`; `.paging` 등 NOLOAD는 raw 길이/CRC에 포함하지 않는다. 실패하면 새 이미지 공개하지 않는다.

### 3.2 물리 메모리 (목표, E820 검사 필수)

![Boot memory and image](uml/v0.4/16_boot_memory.svg)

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

Stage 1은 아직 E820을 얻지 못했으므로 기존 저주소 bootstrap의 사용을 전제로 하며 BIOS 관례/EBDA 경계 및 저주소 범위를 Stage 2에서 재검증한다. Stage 2는 E820으로 BootInfo/실사용 stack/loader/header, kernel 시작~guard 끝 및 초기 stack 등 부팅에 필요한 범위와 A20 scratch가 usable인지 검증한다. 넓은 초기 정적 예약의 연속 usable 요구는 안전한 보수적 기본값이며 BSS 끝은 linker가 보장한다. Kernel은 이후 전체 AD 예약 영역(32MiB 환경)과 실제 linker symbol 범위를 검증하고 부족/중첩 시 정지한다. low BIOS reserved/EBDA/ROM은 임의 RAM으로 취급하지 않는다. 주소·크기 비교는 overflow를 검사한 반개구간으로 수행한다. BootInfo를 복사한 뒤에도 해당 영역의 재사용은 별도 Memory Manager의 명시적 예약 해제 이후만 허용(자동 allocator 반환 아님).

## 4. 자료구조와 ABI

![Boot data layouts](uml/v0.4/17_boot_data.svg)

모든 wire 숫자는 little-endian 고정 폭 정수. 내부 데이터 기본 4B 정렬(B안), 필수 하드웨어 정렬 및 아래 wire offset이 우선이다. C `sizeof`/`offsetof`, NASM offset assertions로 일치 확인. BootInfo와 E820의 64-bit 필드 정렬/ABI는 일반 C padding 추론에 의존하지 않는다.

### 4.1 BootInfo V1 (주소 0x5000, 예약 4096B, 실제 구조 3084B)

| Offset | 크기 | 필드 | 계약 |
|---:|---:|---|---|
| 0 | 4 | magic | ASCII `TBIF` (기본값), 완성 후 기록 |
| 4 | 2 | version | 1 |
| 6 | 2 | entry_count | 1..128 |
| 8 | 1 | boot_drive | BIOS DL 원본 |
| 9 | 3 | reserved | 0 |
| 12 | 3072 | entries[128] | 각 24B, BIOS 순서 유지 |

나머지 1012B 예약 공간은 0, ABI에 포함하지 않음. Stage 2 작성 후 읽기 전용 계약, Kernel Entry BSS zero를 통과하고 Kernel Main이 정적 kernel-owned 객체(`.bss` 초기화 끝난 후)로 검증·복사. 복사 성공/참조 종료가 원본 반환의 commit point. BootInfo magic은 완성된 map만 표시하며 다른 실패 시에도 Kernel Entry에 진입하지 않는다. 원본 내용은 유지하되 20B entry의 없는 attributes만 명시적으로 합성한다.

### 4.2 E820 Entry (24B)

| Offset | 크기 | 필드 |
|---:|---:|---|
| 0 | 8 | base |
| 8 | 8 | length |
| 16 | 4 | type |
| 20 | 4 | attributes |

BIOS에 ECX=24 요청. ECX=20,24 모두 유효. 각 요청 전 attributes=1 초기화, 20B 반환 시 1(기본 enabled)로 합성, 24B이면 반환값 보존. 원본 순서·base/length/type 유지, 병합/정렬은 검증용 논리 연산에만 사용. 길이 0, 24B의 bit0=0인 항목은 가용 범위 판단에서 제외. Unknown/non-usable type은 예약 취급. base+length overflow는 오류. 최대 128개, 추가 entry가 필요하면 조용히 절삭하지 않고 중단한다 (완전한 map 없이 reserved 여부를 확정할 수 없음).

### 4.3 Kernel Header (LBA63, 0xFA00, 512B)

| Offset | 크기 | 필드 |
|---:|---:|---|
| 0 | 4 | magic: ASCII `TKRN` (기본값) |
| 4 | 4 | raw_size: 1..262144 bytes |
| 8 | 4 | crc32: CRC-32/ISO-HDLC, raw_size bytes 대상 |
| 12 | 500 | 0 padding |

별도 설정 파일/동적 포맷 파싱/가변 entry address 없음. header/padding/BSS/NOLOAD는 CRC 대상 아님. CRC의 신뢰성은 빌드된 header와 이미지의 우발적 불일치 검사에 한정.

### 4.4 DAP (16B, 4B aligned)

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

![Boot activity](uml/v0.4/15_boot_activity.svg)

![Boot sequence](uml/v0.4/05_sequence_boot.svg)

### 5.1 Stage 1

BIOS entry의 CS:IP 표현을 정규화(0:7C00), CLI로 SS:SP 설정, DS/ES=0, CLD; BIOS 서비스에 필요한 Real Mode IRQ 상태 복구. DL 저장. AH=41h/BX=55AAh로 EDD 지원 확인(CF clear, BX=AA55h, CX bit0). LBA1 count63, segment 0 offset 0x7E00으로 읽는다. 이는 0x10000 경계를 넘지 않음. 총 5회 시도, reset 없음. 성공 후 Stage 2 entry(0:7E00)로 jump, DL 유지/복원. 실패 시 최소 VGA 원인 코드 표시 후 CLI/HLT loop. 510B 내 수용 여부는 빌드 검증 대상이다.

### 5.2 Stage 2: E820 수집과 범위 검증

1. BootInfo 4KiB 초기화; DL 보존, `EBX=0`으로 첫 E820 요청.
2. 매번 EAX=E820h, EDX=534D4150h, ECX=24, ES:DI=다음 entry 주소, attributes 초기값 1. 반환 CF, EAX=SMAP, ECX=20/24 검사; EBX를 다음 요청에 그대로 전달한다. 첫 CF set은 실패; 이전 정상 descriptor 뒤 CF set으로 종료하는 BIOS 계약은 정상 종료로 취급 가능, CF set이면 기타 반환 레지스터 무시. EBX=0이면 해당 descriptor 포함 후 완료. 128개 채울 경우 다음 continuation 유무 검사(필요 시 BootInfo의 사용하지 않는 예약 tail에 임시 24B scratch를 써 종료 확인, extra valid entry는 overflow); invalid progress/반복 토큰의 무한 루프는 제한된 호출 횟수로 차단. 빈 map 불허.
3. 모든 entry의 overflow 및 attributes/type 검사. `[start,end)` 필요 범위마다 cursor=start; 활성 non-usable overlap이 하나라도 있으면 실패. cursor를 포함하는 활성 usable entry들의 최대 end로 전진, 진전 없으면 hole로 실패, cursor≥end로 성공. 원본 배열 변경/정렬/병합 없음. E820의 정상 20B/24B 호환과 예약 역중첩 검증은 서로 독립된 검사다.
4. BootInfo header 채움(완성 후 Magic publish). 부팅 예약, 실제 EBDA/BIOS 영역, 임시 stack, kernel/guard/initial stack 및 A20 scratch 검사 후 header 검사로 진행. BIOS E820 map만으로 펌웨어의 모든 영역을 신뢰하지 않고 알려진 예약 구간도 배제한다.

### 5.3 EDD 분할 적재

고정 load ceiling 256KiB와 32KiB 분할 크기를 사용한다. 시작 LBA=64, PA=0x10000, remaining=512. 각 block마다 count=min(64, remaining, 현재 64KiB 물리 경계까지 가능한 sector 수); 기존 주소 및 32KiB 크기로는 항상 64. 목적지는 `segment=PA>>4, offset=PA&0xF`(이 범위에서 segment 16-bit 표현 가능)로 구성. DAP 초기화 후 INT13h AH=42h, 실패하면 동일 LBA/PA/count로 최대 총 5회 시도(최초 포함), reset 없음. 시도마다 레지스터/DAP 복원, 부분 읽기 결과는 무효. 성공 후에만 LBA+=count, PA+=count*512, remaining-=count. 최종 주소 0x50000(미포함), 마지막 LBA 575, 8개 블록. overflow, 64KiB 경계, image/예약 범위 밖 접근은 요청 전에 거부. CRC 검증 전 kernel executable 상태로 간주하지 않는다.

### 5.4 CRC32 (Real Mode, 적재 완료 후 1회)

CRC-32/ISO-HDLC reflected polynomial 0xEDB88320, initial 0xFFFFFFFF, final XOR 0xFFFFFFFF. Build-side와 동일(표준 check vector ASCII `123456789`=0xCBF43926). 전체 raw_size 데이터에 단 하나의 CRC accumulator를 사용. Real Mode에서 0x10000부터 최대 256KiB를 읽으므로 16-bit offset wrap을 방지해야 한다: segment:offset을 32KiB 또는 64KiB 미만 창마다 재설정하며 32-bit remaining/CRC 유지. 이는 **디스크 적재와 동시에 수행하는 incremental CRC가 아니라**, 적재가 끝난 후에 전체 raw 바이트를 한 번 순회하는 단일 CRC이다. bitwise 구현(테이블 불필요). DS 등 원래 레지스터 복원, 계산값과 Header.crc32 불일치 시 오류 + halt; CRC 실패의 추가 재적재는 없음. 패딩/BSS/헤더를 읽지 않고 raw_size 범위에서 정확히 종료.

### 5.5 A20 → Protected Mode → Kernel Entry

Fast A20 port 0x92의 bit1 set, bit0 clear(reset 방지), 기존 나머지 bit 보존. 검증은 저주소 scratch와 +1MiB의 안전한 두 주소의 alias 여부를 서로 다른 패턴으로 검사한다(예: 서로 다른 byte 기록 후 low가 바뀌었는지 확인). 두 원래 값을 먼저 보존, alias/비alias 어느 결과에서도 원본을 복원, IRQ 차단 및 segment 레지스터 복원. 검증 주소가 usable이고 아직 살아 있는 데이터/stack/GDT/BootInfo가 아님을 E820/레이아웃으로 보장. 실패 또는 검증 불가 시 중단; 대체 활성화 방법 없음(B안).

GDT는 기존 flat 32-bit ring0 null/code/data, selector 0x08/0x10 유지. 빌드 시 descriptor 크기, limit, base, selector, 이미지 내 위치 확인(A안); 별도 런타임 SGDT 검사 추가하지 않는다. CLI → LGDT → CR0.PE=1(PG는 0) → far jump(code selector) → SS=0x10, ESP=0x90000 → jump 0x10000. PM 진입 이후 BIOS 호출 금지. DS/ES/FS/GS 초기화는 Kernel Entry 담당이므로 해당 시점까지 일반 데이터 참조를 하지 않음. PM에서 IDT 없음에 따른 초기 예외 위험은 Kernel의 최소 IDT 설치 전까지 짧은 검증된 straight-line 경로로 제한한다; GDT 및 코드 검증을 생략하지 않는다.

Kernel Entry: DS/ES/FS/GS=0x10; EBP=ESP; CLD; `[__bss_start,__bss_end)` byte-wise zero (NOLOAD paging 등 별도 영역은 소유 초기화 단계에서 zero), BootInfo 물리 주소 0x5000을 `kernel_main(const BootInfo *)`에 cdecl 32-bit argument로 전달(현 kernel_main(void)에서 향후 signature 변경, caller stack cleanup). Kernel Main 반환은 비정상으로 간주, halt. IF=0 유지 및 ESP 4B alignment(현 Makefile ABI), 상태 변경/초기화 책임 중복 없음. Entry는 no-return, kernel GDT 전환까지 임시 descriptor 메모리 유효.

## 6. 함수/인터페이스 계약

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

상위 계획의 다른 컴포넌트 ABI/정적 풀 크기/초기화 순서는 변경하지 않는다. 구현 전 검증 항목: 510B Stage1 budget, Stage2≤31KiB, 20/24B 반환 및 경계 케이스, 64KiB 경계/DAP retry, CRC vector/실제 크기, A20 scratch 안전성, BSS/BootInfo 겹침, GDT/entry cdecl stack, QEMU 정상 및 손상 이미지 정지. 테스트 케이스/결과는 Test Plan과 실행 기록에 둔다. 전체 DD 완료 후 TODO skeleton을 준비하며 사용자가 직접 구현할 최소 30% 학습 범위를 보존한다. 이 DD에서는 구현 코드, 테스트 실행 결과, TODO 비율 달성을 주장하지 않는다.
