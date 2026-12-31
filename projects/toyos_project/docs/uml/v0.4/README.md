# UML — ToyOS v0.4

These are editable design diagrams, not evidence of implemented features. The diagrams use UML-style component/actor/association/state notation; the sequence diagrams have explicit participant lifelines and call/return arrows. Scope and invariants are described in [SRS](../../SRS_v0.4.md) and [AD](../../AD_v0.4.md). For technical abbreviations see the [Glossary](../../GLOSSARY_v0.4.md). Diagram 11 separates the five-layer component structure from selected cross-subsystem routes. Companion diagrams 12 and 13 expand resource ownership and boot/initialization respectively. Repeated names in route lanes denote the same components, not additional instances. Exact interface dependencies and call ordering remain in the AD, DD, component and sequence diagrams.

| Diagram | SVG | Editable source |
|---|---|---|
| Architecture overview (system context / layers) | [00](00_architecture_overview.svg) | [DOT](00_architecture_overview.dot) |
| Use case (user goals; UC-01/02/05~08/11/12) | [01](01_use_case.svg) | [DOT](01_use_case.dot) |
| Component / layer dependencies | [02](02_component.svg) | [DOT](02_component.dot) |
| Deployment / images and environment | [03](03_deployment.svg) | [DOT](03_deployment.dot) |
| Class / memory and process | [04](04_class_memory_process.svg) | [DOT](04_class_memory_process.dot) |
| Sequence / boot | [05](05_sequence_boot.svg) | [Python specification](render_boot_diagrams.py) |
| Sequence / scheduler and syscall | [06](06_sequence_schedule_syscall.svg) | [Python specification](render_sequences.py) |
| Class / storage and IPC | [07](07_class_storage_ipc.svg) | [DOT](07_class_storage_ipc.dot) |
| Sequence / file read-write | [08](08_sequence_file.svg) | [Python specification](render_sequences.py) |
| Sequence / message and SHM | [09](09_sequence_ipc.svg) | [Python specification](render_sequences.py) |
| State machine / PCB lifecycle | [10](10_state_process.svg) | [DOT](10_state_process.dot) |
| Integrated system architecture / cross-subsystem collaboration | [11](11_integrated_architecture.svg) | [Python specification](render_integrated.py) |
| Resource ownership / reference relationships | [12](12_resource_ownership.svg) | [Python specification](render_integrated.py) |
| Boot / initialization dependencies | [13](13_boot_initialization_architecture.svg) | [Python specification](render_boot_diagrams.py) |
| Boot component responsibilities | [14](14_boot_components.svg) | [Python specification](render_boot_diagrams.py) |
| Boot activity / failure gates | [15](15_boot_activity.svg) | [Python specification](render_boot_diagrams.py) |
| Boot disk image / physical memory | [16](16_boot_memory.svg) | [Python specification](render_boot_diagrams.py) |
| Boot data layout / ownership | [17](17_boot_data.svg) | [Python specification](render_boot_diagrams.py) |

Boot diagrams 05, 13–17 use the approved [Bootloader DD](../../DD_BOOTLOADER_v0.4.md), not the old 40KiB implementation. Start with 14 (responsibilities), then 16 (disk/RAM), 17 (data contracts), 05 (time-ordered interactions), 15 (decisions/retries), and 13 (downstream initialization). Each boot diagram includes Korean explanations and its own arrow legend. Diagram 05 focuses on the boot handoff; downstream initialization and user launch are represented in diagram 13. The source generator for 14–17 replaces the previous DOT files.

Render on WSL with Graphviz + Python 3:

```sh
cd projects/toyos_project/docs/uml/v0.4
for f in *.dot; do dot -Tsvg "$f" -o "${f%.dot}.svg"; done
python3 render_sequences.py
python3 render_integrated.py
python3 render_boot_diagrams.py
```

The boot generator writes six standalone SVGs (05, 13–17) without third-party Python dependencies. The integrated and sequence generators delegate their boot views to it; other diagrams are unchanged. Use the original SVGs to zoom into component-level labels.

The conceptual class diagrams denote C structs and function/interface responsibilities, not C++ classes or concrete ABI layout. Data/composition relationships are conceptual; AD states exact ownership/lock rules. Some sequences combine alternative paths (e.g. read/write; message/SHM) and show the ordering contract, not implementation code.


## Interrupt / Exception (TODO-04)

[Interrupt / Exception 상세 설계서](../../DD_INTERRUPT_v0.4.md). SVG로 바로 읽고, 필요하면 PUML 원본을 수정한다. C 모듈·구조체 책임/ABI 개념도이며 C++ 상속이 아니다.

| Diagram | SVG | Editable PUML |
|---|---|---|
| 컴포넌트·계층 의존성 | [보기](interrupt_components.svg) | [PUML](interrupt_components.puml) |
| Frame·자료구조 소유권 | [보기](interrupt_frame.svg) | [PUML](interrupt_frame.puml) |
| 부팅 초기화 Activity | [보기](interrupt_init.svg) | [PUML](interrupt_init.puml) |
| 제한적 중첩 IRQ Sequence | [보기](interrupt_irq_sequence.svg) | [PUML](interrupt_irq_sequence.puml) |
| Exception / DF Activity | [보기](interrupt_fault.svg) | [PUML](interrupt_fault.puml) |

SVG는 PUML의 의미를 유지하여 Graphviz 및 Python sequence renderer로 다시 그린 별도 표시용 도식이다. PlantUML 직접 렌더 결과는 아니다. 수정 시 양쪽을 동기화한다. 재생성: `python3 render_interrupt_diagrams.py` (Graphviz dot 및 Python 3 필요). PlantUML 원본 자체는 별도 디렉터리에서 `plantuml -tsvg interrupt_*.puml`로 렌더 가능하다.
