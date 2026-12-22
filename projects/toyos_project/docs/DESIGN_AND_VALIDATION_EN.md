# ToyOS — Requirements, design and validation

English companion to the [consolidated Korean v0.3 technical design](ToyOS_설계서_v0.3.md), updated 2026-12-22. The [Korean v0.5 workbook](<toy_os소프트웨어_요구사항및명세서.docx>) is preserved as historical requirements and evidence. Architecture and paging decisions below reflect AD/RD/CR and supersede earlier contradictory technical choices. An approved target is not an implementation or test result.

## 1. Purpose and environment

ToyOS is an educational 32-bit x86 OS intended to explore bootloaders, basic kernel I/O, memory protection and the security effects of privilege separation. Development uses NASM, freestanding C, GCC with `-m32`, GNU ld, Make, Ubuntu/WSL and QEMU. The current linker script places the kernel at `0x10000`. Exact CPU/BIOS assumptions, versions, and the actual image/memory layout must still be verified.

## 2. Scope and approved decisions

| ID | Topic | Approved scope | Outstanding decisions |
| --- | --- | --- | --- |
| DEC-001 | Scope management | Classify each feature as Must, Should/Could or Out of Scope; retain core protection goals | Final excluded-feature list not established |
| DEC-002 | PIT | Must: initialization, IRQ0, system tick and evidence of periodic interrupts | Frequency and preemption |
| DEC-003 | Dynamic allocation | Should/Could: optional kernel allocation/deallocation | Interface, algorithm, heap size and policy |
| DEC-004 | Multiple tasks | Must: track task state, exchange CPU context, verify execution and switching | Cooperative vs preemptive scheduling, algorithm, maximum tasks and address-space policy |
| DEC-005 | ATA | Should/Could: optional device sector access | Driver structure, writes, errors and recovery |
| DEC-006 | Filesystem | Must: create, read, write and delete files and verify each | RAM vs disk, interface and persistence |

The existing Must goals are 32-bit paging, Ring 0/Ring 3 separation, system calls and negative security tests. A required filesystem does not make ATA or reboot persistence mandatory. Multiple tasks do not imply separate process address spaces. Paging can initially use static structures without a dynamic allocator. No unapproved implementation decision is implied.

## 3. Architecture

Layered modular monolithic architecture with five levels. Calls cross only to an adjacent lower level; calls within a level must be acyclic. Boot and processor exception entry transfer control outside the runtime API dependency graph.

| Level | Modules |
| --- | --- |
| L5 | User space (future) |
| L4 | System call interface (future) |
| L3 | Kernel Main, Shell, File System |
| L2 | Paging facade, Page Table Manager, Lock Manager, Interrupt Stub/IDT, IRQ/Exception Dispatcher, Page Fault Handler, Scheduler Core, Keyboard Queue, Console |
| L1 | CPU Control, Atomic/IRQ, PIC, Port I/O, VGA hardware, future PIT |

The keyboard core returns an event to Kernel Main rather than calling the shell. Console delegates hardware access to VGA HAL. IRQ dispatch handles EOI via PIC HAL. Source folders reflect these responsibilities. Paging, exception handling beyond the existing IRQ1 path, scheduling and upper layers remain planned.

## 4. Memory and synchronization

- Selective identity mapping; initial supervisor RW; later RO/WP. 4 KiB pages and a static 32-table pool (132 KiB for directory and hardware tables, excluding metadata). Linker starts paging data at 1 MiB in NOLOAD; actual boundaries and RAM validity require checking.
- Page Table Manager owns PDE/PTE, directory, pool, metadata and paging-specific lock objects. The paging facade exposes common operations; the generic Lock Manager supplies synchronization. Metadata has three fields (used, pde_index, present_count), directly updated under the same lock.
- Global + 8 Region + 32 Table locks. Region is PDE index divided by 128. Existing-PTE modifications release upper locks early after acquiring lower locks; structural allocation/reclamation keeps Global and uses Region/Table in order. Never reacquire an upper lock while holding a lower lock. Revalidate after restarting a structural operation.
- Early IRQ contexts must not obtain Paging locks. Blocking synchronization is a future scheduler-dependent feature. Scheduler Core uses CPU/Atomic/IRQ HAL.
- CR3 reload whenever required for translation invalidation; single CPU, non-global pages. Explicitly detach empty tables and allow reuse only after invalidation. Map rejects existing mappings; remap is explicit.
- Stack [0x8C000,0x90000), guard [0x8B000,0x8C000); same exception stack, initial page fault prints diagnostics and halts. Fault delivery on an exhausted stack is not guaranteed.
- Boot contract: 80 sectors (40 KiB), BSS explicitly zeroed. Original remote main held 32 sectors; branch reconstructs reported 80-sector changes, not a byte-exact copy of WSL.

See the [consolidated design](ToyOS_설계서_v0.3.md) and [component diagram](uml/01_system_component.puml) for decision traceability, lock/return and failure rules.

## 5. Verification plan and traceability

The following table retains the original workbook test IDs (distinct from v0.3 design IDs). The current branch validation is recorded in [REFACTOR_VALIDATION.md](REFACTOR_VALIDATION.md). Distinguish verification against requirements from validation of the project's educational and security goals. Record environment, image/version, procedure, expected and observed behavior, evidence and verdict for every executed test.

| Test | Requirement or target | Planned acceptance evidence |
| --- | --- | --- |
| TC-01 | FR-01 boot | Boot image in QEMU and show shell prompt |
| TC-02 | Input bounds | Fill command buffer without memory overrun |
| TC-03 | FR-04/07/10 protection | Ring 3 access to supervisor page causes expected fault |
| TC-04 | FR-08/10 privilege | User-mode direct port I/O is prohibited |
| TC-05 | FR-07/10 paging | Access unmapped address and observe correct page fault |
| TC-07 | FR-11 PIT | Periodic IRQ0 and increasing tick; frequency tolerance TBD |
| TC-08 | FR-12 allocation (conditional) | Allocate/free; boundary and failure criteria TBD |
| TC-09 | FR-13 tasks | Execute multiple tasks and verify saved/restored CPU context |
| TC-10 | FR-14 ATA (conditional) | Compare sector data after read/write; policies TBD |
| TC-11 | FR-15 filesystem | Create a file and confirm existence |
| TC-12 | FR-16 filesystem | Read known contents and compare |
| TC-13 | FR-17 filesystem | Write then read back matching data; reboot persistence not required |
| TC-14 | FR-18 filesystem | Delete file and confirm absence |
| TC-15 | FR-09 syscall | Ring 3 program invokes an agreed service and receives defined result |
| TC-16 | FR-08 privilege separation | Confirm Ring 0 and Ring 3 execution privileges |
| TC-17 | FR-07 paging | Inspect actual selective mappings and page permissions |

User-provided results on 2026-12-21–22: basic QEMU boot and shell input/help (TC-01); successful rebuild with 40 KiB padded kernel and 72 KiB image (TC-18, full load-boundary test pending); QEMU A20=1 (TC-19); ELF section starts aligned to 4 KiB and eight boundary symbols present (TC-20). The latest linker change still requires a boot retest. Paging is not enabled yet. Further tests TC-21–25 cover BSS, static pool, mapping/remapping/reclamation, TLB invalidation and guard/fault handling.

Additional planned paging checks: verify BSS zeroing before C entry; validate the larger image/load contract; verify 4 KiB alignment and usable RAM, 32 successful table allocations and exhaustion reported on the 33rd request (TC-22), duplicate-map rejection, explicit remap, unmap and deferred table reclamation; check that CR3 reload prevents stale translations; inspect guard-page non-presence and test fault reporting with a usable exception stack. Existing TC-03/04/15/16 depend on later Ring 3 support. TC-06 remains an unfilled template identifier. FR-07–18 are draft requirement sentences reflecting approved scope; detailed acceptance criteria still require review. Existing FR-01–04 remain in the original workbook. Code presence does not imply successful verification.

## 6. Development roadmap

The workbook estimates roughly 200 hours for overall development, not a measured completion time or fixed schedule. The user's target is completion by mid-January 2027; detailed work breakdown and time allocation remain open.

1. Foundation: boot, kernel, keyboard/VGA/shell v0.1; revalidate the current build.
2. Protection: essential paging, page faults and access checks.
3. User space: Ring 3 entry, system calls, shell migration.
4. Required extensions: PIT, task switching/scheduling and filesystem operations.
5. Optional extensions: dynamic allocation and ATA if adopted.

Open issues: exact page-structure placement and stack/guard usable RAM verification; mapping API signatures and actual memory layout; unregistered exception policy; later kernel-mode fault policy; Ring 3 transition and syscall convention; PIT frequency and preemption; allocator policies; scheduling and process isolation; ATA policies; filesystem medium and persistence; acceptance criteria and work breakdown.

## 7. Evidence and limitations

The current source includes baseline modules and a Makefile. The [original QEMU notes](<../QEMU_내용.txt>) contain an earlier manual build procedure; use the current Makefile for all current C and assembly modules. This English companion was created from the documented design and source inspection, not a fresh QEMU run. The limited passes above are from user-provided logs, not an independent QEMU rerun. Other planned features and tests remain unverified.
