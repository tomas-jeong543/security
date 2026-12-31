# ToyOS TODO-04 — 개발 작업 계획

상태: 계획 · 구현 및 검증 전. 이 문서는 개발 작업용이며 공식 설계 계약은 [Interrupt / Exception DD](DD_INTERRUPT_v0.4.md)를 따른다. 검증 목표: [IE-T 항목](TEST_INTERRUPT_v0.4.md).

## 작업 분해 및 진행 순서

아래 사용자 TODO는 기존 결정대로 유지한다. 사용자 코드 작성 전에 assistant가 해당 테스트와 필요한 기반을 먼저 제공한다.

| TODO | 사용자가 채울 핵심 | assistant 준비/통합 |
|---|---|---|
| 04-1a | GDT byte encoder | 상수·packed 구조체·assert·HAL 적용 |
| 04-1b | normal/DF TSS 필드 | linker 예약 검증·주소 검사·DF entry |
| 04-2a | IDT entry 인코딩 | IDT 초기화 상태·vector map |
| 04-2b | 공통 ASM 저장/복원 | vector macro·ABI 검사·빌드 |
| 04-3a | IRQ 라우팅·accept/mask/EOI | depth 관리·중첩 전제·mock trace |
| 04-3b | tick 증가/읽기 | PIT 연동·향후 scheduler hook |
| 04-4a | CPL, #PF 비트 해석 | FaultRecord·분류 기준·시험 입력 |
| 04-4b | DF 핵심 설정 검토 | 비상 stack 및 격리 시험 |
| 04-4c | panic 정지 및 제한 출력 | guard·formatter·HAL 연결 |
| 04-5 | 공동 리뷰 | 기존 코드 중복 제거·빌드·TDD·CI·문서/manifest 일치 |

최소 emergency output은 04-1 전에 준비한다. 새 구현으로 이행하면서 기존 IRQ1 경로를 삭제하고, 기존 Shell·키보드 동작과 HAL/Bootloader 검증을 계속 유지한다. API Index/Manifest/계층 검사는 실제 구현에 맞춰 변경한다. 실패 enum과 데이터 수명을 각 함수 계약대로 검증한다.
