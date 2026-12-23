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
