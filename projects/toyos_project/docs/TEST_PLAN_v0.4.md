# ToyOS v0.4 테스트 계획 및 검증 추적표 (Test Plan)

[SRS v0.4](SRS_v0.4.md) · [AD v0.4](AD_v0.4.md) · [용어집](GLOSSARY_v0.4.md)

**범위:** 무엇을 어떤 방법으로 검증할지를 관리한다. SRS의 FR/NFR 및 수용 기준, AD의 설계 계약에 대응하는 기존 TC-01~30의 기대 결과와 검증 방식·단계별 완료 기준을 보존했다. 상세 테스트 구현 여부와 실행 결과는 별도로 관리한다. 이 문서로 테스트 실행 완료를 주장하지 않는다.

## 1. 구현 순서와 단계별 완료 조건

| 단계 | 구현 | 완료 조건 |
|---|---|---|
| 0 | WSL/remote 최신본 대조, 기존 회귀, boot EDD/E820 계약 확장 | TC-01/02/03/14, 기존 기능 유지 |
| 1 | 예외, PD/PT/metadata/lock 준비, paging 및 보호, DF | TC-03~13/15, 단일 주소 공간→다중 주소 공간 단계별 |
| 2 | Heap/PCB/loader/PIT/scheduler/context/Blocking Lock | TC-16~19, 초기 테스트 binary (FS 전 임시 테스트 payload; 제품 목표는 disk binary) |
| 3 | Syscall 및 사용자 runtime, ATA, FS/B+ Tree, 캐시/복구 | TC-20~25, disk 프로그램 적재 |
| 4 | Ring3 Shell, IPC, foreground, 로그/통합 | TC-26~30, 정상/오류/동시성 회귀 |
| 5 | 선택 기능은 core 전부 통과 후 | 별도 요구사항/테스트 승인 |

## 2. 테스트 케이스 목록 (TC-01~30)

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

### 2.1 컴포넌트별 상세 시험

[HAL 상세 테스트 명세](TEST_HAL_v0.4.md)는 SRS의 FR/NFR, 본 문서의 TC-01~30, HAL DD의 계약을 연결하여 HAL-T01~11 및 하위 시험의 입력, 사전 조건, 절차, 기대값과 현재 자동화 범위를 정의한다. HAL 시험은 시스템 TC의 일부를 담당하며 전체 시스템 수용 기준을 대체하지 않는다.

## 3. 내부 설계 시나리오 추적

[AD §7.3](AD_v0.4.md#73-내부-설계-시나리오-srs-use-case와-구분)의 내부 설계 시나리오와 대응하는 검증 항목이다. 세부 설계는 AD, 검증 목록은 이 문서를 기준으로 한다.

| 내부 시나리오 | 설계의 목적 | 설계/검증 |
|---|---|---|
| IS-01: Page mapping / release | 프로세스 또는 IPC 요청에 필요한 매핑 생성 및 안전한 회수 | §2.3~2.4 / TC-03~08, TC-13 |
| IS-02: Syscall entry / protection fault | 검증된 사용자 요청 전달 및 권한 위반 처리 | §4.1, §7.1 / TC-09~10, TC-20 |
| IS-03: Heap allocate / free | 사전 확보된 영역 내 작은 블록의 재사용 및 고갈 처리 | §3.5 / TC-17 |
| IS-04: Context Switch / Lock wait | 실행 문맥 저장, 대기 및 Wakeup, 안전 지점 선점 | §3.2~3.4 / TC-18~19 |
| IS-05: B+ Tree / Block IO | 파일 논리 블록의 물리 주소 탐색 및 metadata 일관성 | §5 / TC-21~25 |

## 4. 시험 결과 기록

결과 문서에는 PASS/FAIL/NOT RUN을 구분하고 사용한 command, commit hash, 환경, 기대 결과 및 실제 결과를 남긴다. 이 Test Plan은 시험 설계/계획이며 개별 테스트의 상세 절차와 코드는 구현 단계에서 추가한다. 어느 신규 OS 기능도 이 문서로만 통과했다고 보고하지 않는다.

[Interrupt / Exception 검증 항목](TEST_INTERRUPT_v0.4.md)은 상세 설계의 IE-T01~13과 SRS/시스템 TC의 연계를 정의한다. 현재는 검증 계획이며 실행 결과가 아니다.

현재 CI는 기존 clean build, `make test`, legacy boot smoke, TODO-02 Bootloader host/image/range/QEMU test 및 별도의 HAL host/Ring0 TDD 테스트를 실행한다. 개발 브랜치의 HAL RED는 실제 실패로 기록하지만 기존 회귀와 구분한다. 미구현 L2 통합·동시성 시험은 각 상세 테스트 명세에서 계획으로 유지한다. [현재 CI 및 문서 검증 기록](VALIDATION_v0.4.md)을 참조한다.
