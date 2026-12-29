# TODO-02 Bootloader 병행 구현 (TODO-02-1 체크포인트)

기준: DD_BOOTLOADER_v0.4.md 및 TODO-01 commit ce65e958. 기존 boot12.asm,
src/boot/kernel_entry.asm, linker.ld와 기본 os12.img(40KiB 커널 예약)는 보존한다.
이번 대상 이미지는 build/boot-target/os12-target.img(256KiB 커널 예약)로 분리한다.
성공하더라도 BootInfo 가져오기까지만 확인하는 독립 smoke kernel이다.
기존 Shell/IRQ 회귀, 전체 AD 물리 예약 검증 및 실제 Kernel Main 초기화는 후속 연동 전에 별도 검증한다.
원본 BootInfo 회수는 아직 하지 않는다.

## 확정한 추가 구현 결정

- Stage1/2 소스 분리, Makefile 직접 생성(C/NASM/ld 공통 상수).
- E820 BIOS 호출 최대 512회, 저장 엔트리 최대 128개.
- 기존 이미지 병행 유지, 오류 이미지 테스트 자동화.
- 기존 DD의 5회 EDD 시도, 64-sector chunk, 원본 E820, 20/24B, CRC32,
  A20, GDT/stack/entry와 오류 코드 0x01~0x0A는 그대로 유지.
- 개발용 TODO 오류 0x7F는 별도 진단이며 제품 오류 계약에 추가하지 않는다.

## 구현 및 미구현 경계

| 위치 | 담당 / 기능 |
|---|---|
| boot_target.mk | 공통 상수 생성, 빌드·검증 타깃 |
| stage1.asm | 정규화, EDD 확인, 동일 DAP 복원 재시도, Stage2 인계 |
| stage2.asm | E820 수집, BDA/EBDA 검사, 범위 호출, Header 검사, 단발 EDD helper, CRC 호출·비교, A20, GDT/PM, VGA 진단 |
| todo_helpers.inc | 사용자 TODO-02-1 범위 검증, TODO-02-2 EDD retry/loader, TODO-02-3 CRC32 |
| kernel_entry.asm | 사용자 TODO-02-4 data selectors/EBP/DF/BSS/cdecl |
| bootinfo_import.c / kernel_main.c | 정적 커널 소유 복사 및 smoke 진단 |
| tools/boot_target_image.py | raw 크기, CRC, zero padding, signature, GDT/GDTR, ELF/linker 일치 검증 |
| tools/check_boot_target_qemu.py | QMP VGA 관찰: 미구현 E7F 또는 완료 후 정상/E06/E08 |

Real Mode helper ABI: DS=0, CF status, AL error, EAX/ECX/EDX scratch,
BX/BP/SI/DI 및 DS/ES 보존, DF=0 유지, BIOS는 PM 전만 호출.
edd_read_once는 read_lba/read_pa/read_count를 입력으로 받아 한 번만 요청한다.
요청 상태는 전체 읽기 성공 전 변경하지 않는다. 유효한 주소/LBA/전송 경계도 방어 검사한다.
E820 수집은 raw 순서 유지, 20B attributes=1 합성, 128개째 후 continuation CF 종료
확인용 24B 임시 scratch는 BootInfo 예약 tail에 한정하며 실패 응답 바이트는 지운다.
사용자 validate_range는 전체 map의 64-bit base+length overflow까지 확인한다.

## 실행

- make boot-target-host: 생성 상수 비교, C 32-bit 컴파일, BootInfo import,
  synthetic image CRC/경계/손상 검증.
- make boot-target: 실제 NASM 조립/ELF link/objcopy/이미지 생성.
- make boot-target-check: 실제 이미지 정적 검증.
- make boot-target-qemu-smoke: TODO 상태 E7F 관찰.
- make boot-target-qemu-check: TODO 완료 후 정상 import 및 손상 헤더/CRC 부팅 검사.
- make all / make test-host / make check-interfaces: 기존 경로 유지.
  boot-target object는 기존 object 의존성 그래프에서 분리한다.

초기 구현 환경: NASM/QEMU 미설치. C 32-bit 및 host tests, 인터페이스/기존 회귀는
실행 가능. 실제 NASM 크기/명령 인코딩, QEMU BIOS 호환성, 사용자 TODO는 미검증.
초기 자동 QEMU 검사는 미실행이었으며 EDD 실패 주입과 E820 다양한 BIOS 응답은 별도 시험 대상.

## TODO-02-1 구현 체크포인트

- TODO-01 (ce65e958) 위에서 사용자 작성 validate_range의 1a~1f를 통합했다.
- 실제 Stage 1으로 독립 테스트 이미지를 부팅한 뒤 같은 todo_helpers.inc의
  validate_range를 실행한다. E820 합성 맵 18개에 대해 CF/AL,
  BX/BP/SI/DI 보존 및 원본 Entry 불변을 검증한다.
- WSL/Ubuntu: `sudo apt install gcc binutils make nasm qemu-system-x86 python3`
- `make practice-units`: TODO-01 (22개 검사).
- `make boot-target-host`: BootInfo import 및 이미지 호스트 검증.
- `make boot-target-check`: 신규 이미지 실제 조립/링크/정적 검사.
- `make boot-target-range-test`: 실제 16-bit validate_range QEMU 독립 테스트.
- `make boot-target-qemu-smoke`: BIOS E820/예약 검사 이후 현재 미구현
  EDD loader의 E7F에서 정지하는지 관찰한다. 전체 커널 부팅 성공이 아니다.
- TODO-02-2 (EDD), TODO-02-3 (CRC32), TODO-02-4 (Kernel Entry)는
  사용자 구현 자리로 남겨 둔다. 기본 os12.img 빌드 경로는 그대로 보존.
