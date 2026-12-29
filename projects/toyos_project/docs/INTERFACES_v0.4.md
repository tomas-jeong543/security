# ToyOS v0.4 — 통합 공개 인터페이스와 Skeleton

**2026-12-26 · 기존 정책 유지 / 신규 C 시그니처 후보 / 런타임 미연결**

[요구사항](SRS_v0.4.md) · [아키텍처](AD_v0.4.md) · [공통 DD](DD_v0.4.md) · [Bootloader DD](DD_BOOTLOADER_v0.4.md) · [전체 API 시그니처 및 계약 색인](INTERFACE_API_INDEX_v0.4.md) · [시험 계획](TEST_PLAN_v0.4.md)

**HAL 목표 계약 (2026-12-29):** [HAL DD](DD_HAL_v0.4.md)의 승인된 정책 및 M01~M08 확정 사항을 참조한다. 기존 헤더/API 색인은 구현 전 후보이며 HAL 헤더 통합, IRQ token, PIC cascade 및 L2 TSS 소유권 변경은 TODO-03에서 호출부와 함께 이행한다.

## TODO-01 공통 자료형 및 소유권

- DT-01~03. src/common/values.h에 주소·ID 8종을 구분했다. 커널 내부에서만 공유하며 UAPI, 부팅 wire 형식과 기존 동작 코드는 그대로 유지한다. 6개 ID의 무효값은 타입별 상수로 예약했다. 초기 후보는 각각 UINT32_MAX다. FD 0과 Block 0은 유효하며 주소는 별도 무효값이 없다. PID 순환 및 IPC generation 배정 시 무효값을 건너뛰고 외부 숫자를 검증한 뒤 래핑한다.
- DT-04. 바이트, 오프셋, 섹터 수, 페이지 수, 블록 수, 항목 수, 시간과 주파수를 구분한다. 논리 블록 인덱스는 기존 B안대로 정수다. ATA 요청의 SectorCount는 32비트이며 장치 허용 범위 검증 후 축소해야 한다. TickCount는 누적 64비트, TickDuration은 요청용 32비트다.
- DT-05~06. const는 수정 권한, acquire/put은 참조 생명주기를 의미한다. pcb_bind_execution은 준비한 자원을 빌려 연결한다. scheduler_publish 성공 전까지 생성자가 역순 정리하고, 성공 이후 프로세스 종료 시 Reaper가 반환을 조정한다. 실제 회수는 소유 Manager가 수행한다.
- DT-07. 공유 객체에만 src/l2_core/lifetime_internal.h의 Lifetime을 0 초기화하여 포함한다. 소유자가 같은 락 또는 IRQ 보호 구간에서 조회와 전이를 직렬화해야 한다. prepare → publish 또는 cancel. destroy 요청 후 신규 acquire 거부, 기존 put 허용. 마지막 put과 매핑 해제 등에서 회수 가능 여부를 재검사한다. 참조 0, pending 및 소유자의 정리 완료가 모두 필요하다. 실제 Manager 연동과 wakeup은 후속 DD 범위다.
- DT-08. PcbExecution은 값만 전달한다. 실제 주소 공간이 필요하면 보유한 PCB에 pcb_space_acquire → pcb_space_put → pcb_put 순서를 사용한다. 주소 공간 참조가 남아 있으면 파괴를 연기한다. 이 두 함수의 본체는 PCB DD에서 구현할 스텁이다. LoaderTarget은 호출 중에만 유효한 입력 인수다.
- 검증은 make check-interfaces 및 make test-host. src/common/units.c의 네 함수는 구현 완료되었으며 make practice-units 및 make check-interfaces로 확인한다. 빈 범위는 false, 마지막 바이트가 UINT32_MAX이면 허용한다. 현재 공통 단위 함수는 기본 이미지에 링크하지 않는다. 실제 사용 시 각 관리자와 연결하고 빌드에 포함해야 한다.

## 1. 목적과 상태

기존 21개 공통 DD 규약, KD/SD/CV 결정, Bootloader DD를 다시 결정하지 않는다.
개별 DD를 시작하기 전, 컴포넌트 간 호출과 값 전달의 구체적인 C 함수 후보를 코드에 명시하여
충돌을 초기에 찾아내고 이후 내부 알고리즘을 계약에 맞춰 설계한다.

- 기존 40KiB 이미지, boot12.asm, kernel_entry.asm, 실제 kernel_main(void), 기존 HAL/Core/Shell 코드는 변경하지 않았다.
- 43개 신규 모듈의 공개·제한 공개 헤더, 280개 C 함수 후보와 TODO 스텁을 구현 위치에 배치했다. PTM/PCB 내부 조정 API는 지정된 호출자만 사용하는 제한 공개 계약이다.
- *.skeleton.c 및 *.skeleton.asm은 현재 기본 빌드에서 제외한다. enum 기반 스텁은 NOT_IMPLEMENTED(-127)를 반환하고 결과 인자를 쓰지 않는다. 아직 구현되지 않은 direct/void 함수는 trap한다. syscall 후보는 E_NOSYS를 반환한다. 따라서 실패를 성공으로 위장하지 않는다.
- 기존 실행 경로를 마이그레이션할 때 해당 DD 검토, TODO 구현, 테스트 이후에만 실제 소스로 전환한다. 최소 30% 사용자 직접 구현 목표는 유지하되 이 문서가 코드 구현 비율 준수를 주장하지 않는다.
- 시그니처 후보는 변경 영향 분석을 위한 기준이다. 새로운 정책 승인 또는 동결된 외부 ABI가 아니다. 기존 승인 수치 및 정책이 우선한다.

## 2. 호출 경계

| 제공자 | 사용할 컴포넌트 / 책임 | 금지 |
|---|---|---|
| L1 HAL | L2: CPU 제어, IF 보존, Port I/O, PIC/PIT, VGA/Serial, ATA | FD/FS/스케줄러 정책, Blocking Lock 역호출 |
| L2 Paging | Process/Memory Access/SHM: 공간 생성·매핑·권한·검증/복사 | PDE/PTE 직접 수정, Scheduler→Paging 순환 |
| L2 PCB/Scheduler/Context | Lock/Timer/Exception 및 L3: NEW/READY/종료, 실행 문맥, 관측 | PCB 필드 직접 수정, 실행 스택 회수 |
| L2 Lock/WaitQueue | Paging/Heap/Storage/IPC: 동일한 원자적 대기 계약 | IRQ에서 Blocking, Scheduler→Lock 역호출 |
| L2 Block/B+Tree/Inode/Directory/FsCore/FD | L3 FS Service: 파일 객체/FD 서비스와 저수준 디스크 작업 | L3→ATA 직접 호출, 외부 metadata 수정 |
| L2 IPC | L3 IPC Service: MQ/SHM ID 기반 요청 | user VA를 커널 포인터로 사용, 수명 보장 없는 raw 참조 |
| L3 Services | L4 syscall: 전달용 값, kernel snapshot, 사용자 버퍼 검증 | L4→L2 직접 호출, raw PCB/물리 주소 반환 |
| L4 UAPI | L5 user runtime: int 0x80, EAX/EBX, 버전·크기 | 커널 헤더/관리 포인터 의존 |
| Boot composition | Kernel Entry→Kernel Main, L4 entry 주소를 L2 IDT에 등록 | 일반 런타임 상향 호출로 사용 |

기존 port_io.h/cpu.h/atomic.h/pic.h/vga_hw.h, interrupts.h/keyboard.h/console.h 및 shell.h를 그대로 유지한다.
대상 HAL 확장, PIC 제어, 인터럽트/콘솔 서비스 헤더는 구현 시 기존 함수와 합치는 경계를 검토한다.
전체 구체 시그니처·허용 문맥 및 계약은 [API 색인](INTERFACE_API_INDEX_v0.4.md)과 각 헤더 주석에서 확인한다.

### 2.1 주요 호출 경로(안)

- Paging → PTM → Lock → Scheduler → Context/PCB → HAL. Scheduler는 PCB의 안정적으로 보관된 directory PA/stack 정보를 사용해 CR3/ESP0를 교체한다. Paging을 역호출하지 않는다.
- Process Service → Loader → FS Service → FD/FsCore → Directory/Inode/B+Tree → Block → ATA. 시작 프로그램 적재는 user FD 없이 내부 FsImageReader를 사용한다. 호출자가 커널 버퍼/파일 참조 수명을 보장한다.
- IRQ0 → L2 Interrupt Dispatcher → Timer → Scheduler tick, EOI 완료 후 사용자 선점/안전 지점. IRQ1 → Keyboard queue → Console input wakeup. 하드웨어 사건은 일반 역방향 호출이 아니다.
- L4 dispatcher → L3 Memory Access (copy-in/검증), 해당 Service → Core → HAL, 결과를 L3 Memory Access로 copy-out. L4는 L2와 직접 의존하지 않는다.
- Process Service NEW 자원 예약 → Loader 준비 → Scheduler READY publish → PID 반환. Exit/Fault는 terminated 표시만 하고 Reaper가 다른 스택에서 FD/IPC/매핑/arena/stack/PCB를 정리한 뒤 exit record를 공개한다.
- SHM destroy는 신규 attach 금지, 기존 ref를 보존하며 마지막 detach의 unmap 및 TLB 동기화 후 회수한다.

정합성 검사에는 별도 명시적 호출 그래프(tests/interface_dependencies.json)를 사용한다.
이는 향후 C 구현 계약이며 아직 호출하지 않는 스텁에서 실제 동작을 역공학한 그래프가 아니다.

## 3. 공통 반환·수명·동시성

- 실패 가능한 관리 API는 모듈별 enum + output pointer, 실패 시 출력 보존을 기본으로 한다.
  기존 Paging 오류 값 0, -1..-5(잘못된 인수/고갈/중복/미매핑/비어 있지 않은 Table)는 유지했다.
  추가 오류 값 및 이름은 구현 후보. NOT_IMPLEMENTED는 검증용 스텁 전용이며 사용자 ABI의 안정 값이 아니다.
- 포인터는 기본적으로 호출 동안 빌리는 kernel pointer이다. 명시된 acquire/reserve/create/open/alloc 성공 결과만 소유/retained 참조이며 짝지어진 release/destroy/close/free가 필요하다.
  ID는 권한 및 generation/live 상태 검증을 대체하지 않는다. opaque 관리 객체의 필드 구조는 공개 헤더에 넣지 않는다.
- IRQ/exception/panic은 blocking 금지. 초기화 API는 Boot 문맥, 일반 관리 API는 초기화 완료 Process 문맥이 기본이다.
  direct HW 연산의 인수는 상위 소유자가 검증하며, ATA의 타임아웃과 부분 전송은 명시된 예외다.
- Lock Manager가 내부 락과 획득 순서를 소유한다. PD/PT의 G→R→T, file inode 오름차순→metadata→block/cache→ATA, 객체 lock→Paging 계약을 변경하지 않는다.
- Scheduler의 block/wake는 동일 IRQ-save scope의 조건 검사·등록·상태 변화와 연결한다. block 성공 후 IRQ token을 다시 복원하는 등의 이중 복원은 금지한다.
- FD write/read와 ATA의 실제 partial count만 명시된 예외. 단순 output 값으로 변경 전 상태 보존/rollback을 자동으로 보장하지 않는다.

## 4. 우선 해결할 정합성 검토 결과

| 경계 | 발견 사항 / 현재 후보 해결 |
|---|---|
| Scheduler ↔ Paging/Lock | Scheduler가 직접 Paging/Lock을 호출하면 순환. 생성 시 directory PA와 stack top을 PCB에 바인딩, scheduler는 HAL/Context를 사용하고 Lock은 scheduler를 호출한다. |
| PCB ↔ Context | opaque PCB의 ESP 필드 주소를 외부로 노출하지 않는다. context_switch는 Pcb 참조를 받고 소유자 행위 API를 통해 저장; switch-frame byte layout/저장 시점은 DD-C23에서 확정. |
| Paging ↔ DF TSS 초기화 | 최종 kernel PD가 생기기 전에 DF의 CR3를 확정할 수 없다. paging_init은 매핑 준비, descriptors_bind_df_directory 후 paging_activate에서 PG/WP를 켜는 두 단계 후보. 기존 IDT/예외 준비 후 PG라는 정책은 유지. |
| L4 ↔ L2 | 커널은 ProcessId/FileDescriptor/VirtAddr 등을 공유하고 L4에서 UAPI 고정 폭 값으로 변환한다. UAPI는 32비트 숫자/주소이며 L2 구조를 전송하지 않는다. |
| Loader ↔ FD | 최초 User Shell은 아직 user FD가 없다. Loader-only FsImageReader로 독립 파일 참조를 열고 닫음. |
| ATA ↔ Blocking Lock | L1 ATA는 bounded polling만, L2 Block Manager가 장치 식별·직렬화·cache를 담당한다. BIOS DL과 QEMU ATA device identity 변환/검증은 별도 DD에서 확정. |
| BootInfo | 확정 3084B/24B entry/512B header/16B DAP를 C static assert로 확인; 목표 kernel_main(const BootInfo*)는 독립 후보, 기존 kernel_main(void)과 동시에 링크하지 않는다. |
| IRQ wait & lifetime | wait_queue/lock/IPC의 구체 static slot 용량, waiter association, IF token 전달과 ref 회수 조건은 개별 DD에서 C18/C23 계약을 구체화. 임의 용량은 정하지 않는다. |
| user copy-out 이후 실패 | FD offset, msg dequeue, wait record 소비 후 out 버퍼가 invalid가 될 수 있음. 복사 전 검증 + blocking 후 재검증만으로 완전 rollback 보장 불가. 소비 예약/commit 또는 명시적 partial/consumed 실패 정책을 해당 DD에서 검토해야 하며 현재 후보는 미활성. |
| syscall ABI | int 0x80, EAX/EBX, 고정 폭/version-size는 기존 결정. 신규 25개 번호, packet/field, flags/errno는 리뷰 대상 초안 DD-C24. spawn argv는 UapiText array의 user VA를 snapshot. wide ticks/ID/VA는 output packet. |
| user flat binary | Header 필드 의미는 AD 유지. wire magic/offset/entry/stack argument layout, startup assembly는 Loader/User Runtime DD-C23에서 확정; ELF 추가 없음. |

## 5. 마이그레이션과 검증

기존 구현을 보존한 채 대상 헤더를 읽고 각 *.skeleton.c 안에서 구현할 TODO를 선정한다.
실제 구현 및 해당 테스트를 통과한 뒤 해당 파일의 .skeleton 접미사를 제거하거나 기존 모듈에 통합하고,
manifest/의존성 그래프를 실제 변경에 맞춰 갱신한다. Bootloader/Entry/Kernel Main 변경은 한 번에 연동해야 한다.
내부 알고리즘과 private 구조, C/NASM frame, syscall wire layout 등은 후속 DD에서 검증 후 확정한다.

| 검사 | 결과 |
|---|---|
| 독립 32비트 freestanding C header + 스텁 object 컴파일, 공개 symbol 대조 | PASS (43 모듈, 280 함수) |
| 명시적 호출 그래프 인접 계층 및 DAG | PASS (52 노드) |
| BootInfo/UAPI sizeof/offsetof assertion 및 user header 허용 의존 | PASS |
| make -n -B all에 placeholder 미포함 | PASS |
| 기존 make test-host 및 tests/check_layers.py | PASS (host 회귀 및 header 검사) |
| NASM 전체 빌드, image, QEMU 및 신규 기능 시험 | NOT RUN (환경에 NASM/QEMU 없음; 목표 기능은 구현 전) |

실행: make check-interfaces, make test-host. 기존 make test는 image/build/host/계층 검사에 새 정적 인터페이스 검사도 추가한다.
이 결과로 신규 기능의 동작, IRQ/Lock 원자성 또는 디스크 일관성을 검증했다고 주장하지 않는다.
