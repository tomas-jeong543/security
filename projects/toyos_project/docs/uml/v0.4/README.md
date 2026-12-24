# UML — ToyOS v0.4

These are editable design diagrams, not evidence of implemented features. The diagrams use UML-style component/actor/association/state notation; the sequence diagrams have explicit participant lifelines and call/return arrows. Scope and invariants are described in [SRS](../../SRS_v0.4.md) and [AD](../../AD_v0.4.md). For technical abbreviations see the [Glossary](../../GLOSSARY_v0.4.md). Diagram 11 summarizes selected subsystem collaborations; detailed interface dependencies and ordering remain in the component and sequence diagrams.

| Diagram | SVG | Editable source |
|---|---|---|
| Architecture overview (system context / layers) | [00](00_architecture_overview.svg) | [DOT](00_architecture_overview.dot) |
| Use case (user goals; UC-01/02/05~08/11/12) | [01](01_use_case.svg) | [DOT](01_use_case.dot) |
| Component / layer dependencies | [02](02_component.svg) | [DOT](02_component.dot) |
| Deployment / images and environment | [03](03_deployment.svg) | [DOT](03_deployment.dot) |
| Class / memory and process | [04](04_class_memory_process.svg) | [DOT](04_class_memory_process.dot) |
| Sequence / boot | [05](05_sequence_boot.svg) | [Python specification](render_sequences.py) |
| Sequence / scheduler and syscall | [06](06_sequence_schedule_syscall.svg) | [Python specification](render_sequences.py) |
| Class / storage and IPC | [07](07_class_storage_ipc.svg) | [DOT](07_class_storage_ipc.dot) |
| Sequence / file read-write | [08](08_sequence_file.svg) | [Python specification](render_sequences.py) |
| Sequence / message and SHM | [09](09_sequence_ipc.svg) | [Python specification](render_sequences.py) |
| State machine / PCB lifecycle | [10](10_state_process.svg) | [DOT](10_state_process.dot) |
| Integrated system architecture / cross-subsystem collaboration | [11](11_integrated_architecture.svg) | [Python specification](render_integrated.py) |

Render on WSL with Graphviz + Python 3:

```sh
cd projects/toyos_project/docs/uml/v0.4
for f in *.dot; do dot -Tsvg "$f" -o "${f%.dot}.svg"; done
python3 render_sequences.py
python3 render_integrated.py
```

The conceptual class diagrams denote C structs and function/interface responsibilities, not C++ classes or concrete ABI layout. Data/composition relationships are conceptual; AD states exact ownership/lock rules. Some sequences combine alternative paths (e.g. read/write; message/SHM) and show the ordering contract, not implementation code.
