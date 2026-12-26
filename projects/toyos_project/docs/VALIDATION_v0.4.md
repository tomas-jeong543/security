# v0.4 문서 검증 기록 — 2026-12-23

대상: SRS, AD, KD/SD/CV 결정 이력, UML 및 ToyOS README. 기존 코드 v0.3을 기준으로 설계 확장 내용을 명세했다. 커널 소스 및 빌드 산출물은 변경하지 않았다.

| 항목 | 결과 |
|---|---|
| FR-01~30, NFR-01~10, KD-01~10, SD-01~39, CV-01~10, TC-01~30 식별자 존재 | PASS (문서 정적 검사) |
| v0.4 문서 및 다이어그램 상대 경로 | PASS (신규 문서 내부 경로 확인, 기존 README 링크 보존) |
| UML 10개 SVG 문법 | PASS (XML parser) |
| Graphviz DOT 렌더링 및 sequence generator | PASS |
| SVG를 PNG로 렌더링해 시각 검토 | PASS (가독성 및 레이아웃 검토 후 수정) |
| 기존 커널 및 신규 v0.4 기능의 build/boot/runtime 시험 | NOT RUN (문서 커밋; 별도 구현·검증 계획) |
| 실제 WSL 작업 트리와 byte-for-byte 비교 | NOT RUN (사용자의 로컬 작업 환경에 접근하지 않음) |

특히 256KiB loader 상한, 주소 배치, 구조체 wire layout, 캐시/종료 기록/SHM 객체 수 등은 AD에 제안 기본값으로 구분했다. 32개 Page Table 예상 예산, E820 검증, off-stack reaping, 안전 지점 선점, ATA 실패 처리, B+ Tree 삭제 및 limited recovery는 구현 후 테스트해야 한다. UML은 C 자료구조/모듈 및 호출의 개념 설계이며 실제 코드 역공학 결과가 아니다.

## 2026-12-23 — 설명 구조 및 Use Case 재검토

- 기존 SRS §1~4·§6 및 FR/NFR 전부 동일함을 본문 비교로 검증. §5만 사용자 목표/Actor/시스템 경계 중심으로 개편. 기존 UC-03/04/09는 AD IS-01~03과 연결, UC-10은 DS-01 및 UC-02로 추적하며 UC-11/12를 추가했다. 신규 기능을 요구하는 변경은 아님.
- AD는 전체 구성과 책임, 선택 이유, 정상 동작 사례 및 세부 구현 계약을 분리해 설명. B+ Tree 상세 절 위치 변경에 맞춰 KD-08 절 참조 갱신. 승인 정책과 구현 기본값의 구분 유지.
- 전체 아키텍처 구조도(00) 및 수정 Use Case(01): Graphviz SVG 생성·PNG 렌더링 후 시각 확인. 총 11개 SVG XML 파싱, v0.4 상대 경로, FR/NFR/TC 식별자 검사 PASS.
- 실행 중 실제 OS의 동작이 아님. 커널 소스·빌드 계약·구현 순서·검증 계획의 기능 범위 변경 없음. Build/boot/runtime 시험 NOT RUN.

## 2026-12-24 — Deployment Diagram의 CI 경계 수정

- 로컬 WSL/개발용 QEMU와 GitHub Actions의 별도 Ubuntu 24.04 runner 및 headless QEMU를 독립된 실행 환경으로 표시했다. Git push/PR/수동 실행, checkout, clean build, 이미지 검증, 부팅 smoke test 및 결과 반환을 표현했다.
- 현재 `.github/workflows/portfolio-checks.yml`의 ToyOS job은 `make rebuild` 및 `python3 tests/check_image.py --boot`를 실행한다. [이전 CI 실행](https://github.com/tomas-jeong543/security/actions/runs/51333739488)은 commit `45e59831`에 대하여 성공했음을 별도로 확인했다. `make test` 및 v0.4 모듈별 단위/회귀 테스트는 계획 단계이며 이 결과는 신규 기능 검증이 아니다.
- 수정된 DOT의 Graphviz 렌더링, SVG XML 파싱 및 시각 확인: PASS. 커널과 workflow 자체는 변경하지 않았다.

## 2026-12-24 — 통합 아키텍처 및 문서 책임 분리

- 통합 구조도(11): 5계층, 부팅/하드웨어 진입, 주요 서비스→코어 및 서브시스템 간 협력 관계를 명시. 전체 개요(00)와 Component Diagram(02)은 보존한다. Python 원본으로 SVG 재생성 및 시각 검토.
- AD의 테스트 목록(TC-01~30), 단계별 완료 기준, 내부 설계 시나리오와 검증 연결을 별도 Test Plan으로 이동. SRS의 FR/NFR/UC 본문 및 수용 기준, 기존 TC ID·기대 결과·검증 방식은 유지. SRS 검증 링크만 변경. 구현 정책과 실제 CI는 변경하지 않았다.
- 약어의 원어, 한국어 뜻과 ToyOS 맥락을 설명하는 용어집 및 상호 링크 추가. AD 주요 약어를 풀어 설명하고 통합 구조도의 대표 흐름을 해설했다.
- SVG XML/재생성, 내부 링크/TC 및 IS 추적, SRS 요구사항 표의 동일성 등 정적 문서 검사 수행. 커널 소스·workflow는 변경하지 않았고 신규 OS 기능의 runtime 시험은 미실행.


## 2026-12-26 — Bootloader 상세 설계 정리

- 기존 40KiB(80 sectors) 구현을 보존하고 승인한 256KiB 목표, LBA63 header, E820 20/24B→24B 및 BootInfo 복사, 최대 5회 읽기 시도, 전체 raw CRC32 Real Mode 검증, Stage2/Entry 책임을 Bootloader DD와 결정 이력에 기록. 다른 컴포넌트 요구사항·ABI는 변경하지 않음.
- DD/AD/README/UML 인덱스를 갱신. UML 05/11/13 갱신 및 14–17 추가. DOT/Python source, SVG 및 문서 링크 정적 검사를 수행; 실제 코드, build, runtime/QEMU 및 WSL 작업 트리 검증은 NOT RUN.
- 510B Stage1 크기, E820 호환, CRC32, A20 alias test, 주소 충돌 및 C/NASM ABI는 구현 단계의 검증 게이트. 이 기록은 구현 완료를 주장하지 않는다.

## 2026-12-26 — Bootloader DD 및 UML 가독성 개편

- 신규 독자를 위한 용어·읽기 순서, 컴포넌트 책임/관계 구분 및 E820 범위 확인·EDD 분할·CRC32 전체 검증·A20 예시를 DD에 추가. 기존 승인 설계 계약과 구현 범위 유지.
- 05 및 13–17의 SVG를 공통 Python 원본으로 재생성하고 XML 파싱 및 Inkscape PNG 시각 검토 수행. 기존 06/08/09/11/12 재생성 결과가 이전 Git blob과 동일함을 확인. 14–17 DOT 원본은 공통 Python 원본으로 대체.
- DD 및 UML 인덱스의 대상 파일 존재 확인. 초심자 대상 이해도 측정은 별도 시행하지 않음. 실제 OS 코드, Makefile, CI 설정 변경 없음; build/boot/runtime/QEMU 테스트는 이 문서 개편에서 실행하지 않음.
