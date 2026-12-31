# ToyOS v0.4 — Interrupt / Exception 검증 항목

상태: 계획 · 시험 코드 및 실행 미완료.  
참조: [상세 설계](DD_INTERRUPT_v0.4.md) · [SRS](SRS_v0.4.md) · [Test Plan](TEST_PLAN_v0.4.md)

## 세부 검증 항목

본 표는 상세 설계 계약에 대응하는 검증 목표이며 실행 결과가 아니다. 시스템 TC 번호는 [Test Plan](TEST_PLAN_v0.4.md)을 유지한다. IE-T는 세부 시험 식별자 초안이다.

| IE-T | 근거 | 입력/관찰 합격 조건 | 방식 |
|---|---|---|---|
| 01 | FR-07/08, DD-C23 | GDT 7개 encode byte 비교, GDTR limit 55, TSS104, TR busy/CS/DS 확인, invalid stack 실패 | Host+Ring0 |
| 02 | FR-07/08, AD §2/4 | IDT gate size8, IDTR limit2047, #DF selector, IRQ DPL0, 0x80 absent until registered then DPL3, invalid input unchanged | Host+Ring0 |
| 03 | FR-07, KD-03 | 실제 #UD/#GP, IRQ에서 vector/error 및 register canary, CPL0 frame tail 미접근, IRETD 복귀 가능 시험 handler로 확인 | Ring0; Ring3 후속 |
| 04 | FR-02, NFR-03, HAL-T | IRQ0/1 handler 정확히 1회; accept→handler→EOI, IRQ7/15 spurious EOI 규약, IRQ2 불변식 오류 | Host mock+Ring0 |
| 05 | FR-07/28, IE-04 | accepted IRQ3/15 미등록 시 mask→log→EOI, 재호출 차단 및 PIC 오류 panic | Host mock+QEMU |
| 06 | FR-14/15, NFR-03 | IRQ1 실행 중 IRQ0 강제 유도: depth=2, timer nesting 없음, EOI0→EOI1, depth0 전 switch 금지; IF 보존 | Host event trace+QEMU |
| 07 | FR-14, IE-06 | low wrap, high change 사이 reader retry, fallback IF 보존, 초기 tick0, 실제 IRQ0 N회 → tick N | Host+QEMU |
| 08 | FR-07/28, TC-09 | #PF CR2/error/EIP/CPL 기록, CPL0 tail 미읽기; PF log 후 halt, 다른 vector에 CR2 invalid | Host+QEMU (실제 PG 후속 연동) |
| 09 | FR-07, CV-05 | guard fault 전달 실패 → DF 전용 stack/CR3/marker, reboot 없이 halt; 일반 frame/lock 호출 없음 | QEMU, Paging 연동 필수 |
| 10 | FR-28, NFR-03/07 | VGA 경계·Serial timeout/양쪽 장애·재진입 → bounded 시도 후 halt | Host mock+QEMU |
| 11 | FR-02/03, NFR-05/10, TC-02/12/30 | 기존 Shell·keyboard 입력/queue, boot/QEMU smoke, HAL/Bootloader 회귀 및 API/Manifest/DAG 검사 | CI |
| 12 | FR-07/08/17, TC-10/15/20 | Ring3 fault만 terminate, 다음 task 실행, off-stack cleanup, syscall gate 및 stack tail 검증 | 후속 Ring3/Scheduler/Paging 통합 |
| 13 | FR-14/15, TC-18/19 | 5ms nominal tick, safe-point/lock-held/preempt_count 조건과 중첩 후 EOI 완료→실제 전환 | 후속 Scheduler 통합 |

시험 설계 규약: 각 세부 케이스는 정상/경계/실패 입력, expected enum/output/order와 Mock port trace, QEMU isolated image 성공/실패 marker 및 timeout을 정의한다. Interrupt / Exception 단독 검증에서는 Host와 실제 Ring0 실행을 요구하고 이전 HAL 필수 게이트를 유지한다. 후속 의존 케이스는 DEFERRED로 구분하며 PASS로 오인하지 않는다. 실제 CI 수정/실행은 테스트 구현 때 수행.
