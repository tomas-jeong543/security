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
