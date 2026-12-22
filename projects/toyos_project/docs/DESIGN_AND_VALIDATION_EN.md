# ToyOS — Requirements, design and validation

English technical companion to the [Korean v0.5 requirements and design workbook](<toy_os소프트웨어_요구사항및명세서.docx>), updated 2026-12-22. The Korean workbook is the authoritative record; this companion summarizes the same approved decisions and verification status. Requirements describe WHAT the system must do; design describes HOW. An approved target is not an implementation or test result.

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

## 3. Current architecture and proposed extension

This is a procedural C/NASM design. The workbook prioritizes structured analysis (context diagram, event list and data-flow diagrams) rather than forcing an object-oriented class model onto a kernel.

| Module | Present source-level role | Proposed extension |
| --- | --- | --- |
| BIOS/bootloader | Load kernel and enter protected mode | Reuse existing boot path |
| Kernel entry/linker | Establish entry environment; organize sections at linked addresses | Determine exact memory ranges |
| Interrupts | Interrupt initialization and keyboard IRQ | Exception entry and forwarding, IRQ0, syscall entry |
| Keyboard | IRQ reads scan codes into circular queue; main loop drains queue | Define invariants and concurrency rules |
| Shell | Command dispatch and input buffer | Begin in Ring 0; migrate to Ring 3 after user-mode support |
| VGA | Text console output | Reuse via controlled kernel service where appropriate |
| Paging | Not implemented | Initialization and PDE/PTE mapping, unmapping and remapping |
| Page Table Pool | Not implemented | Separate static pool of 32 tables and metadata; allocation and reclamation |
| CPU Control | Not implemented | Separate control-register access and TLB operations |
| Exception Dispatcher / Page Fault Handler | Not implemented | Common dispatch with a switch-case; initially handle page faults |
| User/task/filesystem | Not established by current source review | Implement and verify required features |

Current flow: IRQ1 -> ISR -> scan-code queue -> keyboard_poll -> shell_handle_char -> VGA. Planned logical flows include PIT ticks, task state/context, system-call requests and file CRUD. The design must define shared-state access and what work is permitted inside interrupt context.

## 4. Memory and privilege protection

| Design topic | Approved direction | Not yet verified or decided |
| --- | --- | --- |
| Initial virtual mapping (ADR-02) | Selectively identity-map essential regions, not the entire low 4 MiB | Exact addresses and usable RAM ranges |
| Page size | 4 KiB on 32-bit x86 | Static structures above 1 MiB; exact placement and validation pending |
| Kernel pages | Supervisor-only (U/S=0) | Initially supervisor read/write; actual permissions must be verified |
| Code/data separation (ADR-03) | Initially all essential kernel pages read/write; defer code/rodata read-only protection until time permits | Final scope of earlier read-only requirement, section boundaries and CR0.WP behavior |
| Initial user space (ADR-01) | One Ring 3 program | TSS, kernel stack and transition procedure |
| Shell | Initially Ring 0, later Ring 3 | Migration approach and timing |
| Exceptions (ADR-04) | Initially report fault and halt; later terminate the faulting user process | Fault reporting details and later kernel-mode fault policy |

The linker starts the kernel at 0x10000. VGA text memory is at 0xB8000; mapping length remains to be determined. Exact starts and ends for text, rodata, data, BSS, stack, page structures and user regions must be confirmed against actual binaries and execution state. Link-time layout is not proof of paging protection.

### 4.1 Approved paging implementation decisions (2026-12-21)

| ID | Decision | Rationale / implementation boundary |
| --- | --- | --- |
| PG-01 | Linker-based static allocation; place paging structures at or above physical 1 MiB | Keep kernel load base at 0x10000 unless separately changed. Verify A20 and usable RAM; exact addresses remain open. Separate allocation from mapping so a physical frame allocator can replace the static pool later if time permits. |
| PG-02 | One 4 KiB page directory and a pool of 32 aligned 4 KiB page tables | Reserve 132 KiB of RAM for these structures (excluding metadata). Up to 32 distinct 4 MiB linear-address regions can be represented simultaneously; only necessary PTEs are present. This is not a promise of 128 MiB physical RAM. Capacity revised from 16 to 32 on 2026-12-22. |
| PG-03 | General map/unmap interface | Allocate tables from the static pool; report exhaustion. Keep table allocation separate from mapping logic. Dynamic frame allocation is outside initial scope. |
| PG-04 | Initially map essential kernel regions supervisor-only, read/write | Establish basic paging first. Preserve section boundaries so code/rodata read-only and CR0.WP can be added if time permits. Do not claim read-only protection in the initial milestone. |
| PG-05 | 16 KiB kernel stack plus one 4 KiB unmapped guard page below it | DD-05 retains stack top 0x90000, stack [0x8C000, 0x90000) and guard [0x8B000, 0x8C000). Verify usable RAM and nonoverlapping regions. A guard page detects accesses to it, not all stack overflows; exception delivery on an exhausted kernel stack may itself fail. |
| PG-06 | Initial page fault: report error and halt the system | Report CR2 and the CPU-pushed error code where exception delivery succeeds. Later terminate only the faulting user process when process management is available. The later kernel-mode fault policy is not yet decided. |
| PG-07 | Increase kernel disk-load capacity and explicitly zero BSS before kernel_main | The approved capacity is 80 sectors (40 KiB); keep the bootloader and build limits consistent. Keep paging structures in RAM-only/NOBITS or equivalent reserved sections so the high-address gap and zero-filled pool need not be stored in the flat image. Ensure all zero-initialized static storage is initialized, including paging structures if placed outside ordinary BSS. |
| PG-08 | Explicit remapping interface | Ordinary map_page rejects already-present virtual pages; changes to existing mappings require an explicit remap operation or explicit option. Exact API signatures and error codes remain open. |
| PG-09 | Reclaim empty page tables only through an explicit cleanup operation | Unmap removes the mapping but retains the table until cleanup. Cleanup must detach only empty tables, invalidate relevant cached translations before reuse, and return them to the static pool. |
| PG-10 | Use INVLPG for targeted TLB invalidation | Invalidate affected linear pages after active mapping changes or removal. Directory-level changes and table reclamation must also account for all affected translations and paging-structure caches. Initial CR3 load is still required. Assume single CPU and no global pages initially. |

Implementation constraints: verify actual ELF section boundaries, reserved memory and bootloader load limits; ensure the running kernel, stack, GDT, IDT, exception handler, VGA and software-accessed paging structures remain accessible after enabling paging. Do not identity-map the guard page. The exact full memory map, API signatures and implementation details remain open. No paging implementation or test result is implied by these decisions.

### 4.2 Approved detailed design decisions (2026-12-22)

| ID | Selected option | Decision |
| --- | --- | --- |
| DD-01 | B | Separate Paging and Page Table Pool Manager responsibilities. |
| DD-02 | B | Separate CPU Control from existing port I/O helpers to limit coupling and improve maintainability. |
| DD-03 | D | Common Exception Dispatcher; implement the Page Fault Handler first, allowing other exceptions later. |
| DD-04 | A | Use switch-case dispatch for the current scope; consider a handler table if the number of exceptions grows. |
| DD-05 | A | Retain the existing stack position with the PG-05 guard page. Verify usable RAM. |
| DD-06 | B | Use C static arrays in a dedicated linker-aligned NOLOAD section. Retain the static pool; dynamic physical allocation is outside initial scope. |
| DD-07 | C | Use an array of 32 metadata structures, one per page table. Specific fields and invariants remain open. PG-02 revised to 32 tables. |

The directory and pool require 132 KiB (4 KiB + 128 KiB); metadata is additional. A contiguous placement at [0x100000, 0x121000) is only a candidate, pending actual memory-map and overlap checks. The approved UML views are component, sequence, activity and state machine diagrams; final diagrams will be incorporated after the detailed design is settled. These are design decisions, not implemented features.

## 5. Verification plan and traceability

The table lists planned checks; limited observed results are recorded below. Distinguish verification against requirements from validation of the project's educational and security goals. Record environment, image/version, procedure, expected and observed behavior, evidence and verdict for every executed test.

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

Additional planned paging checks: verify BSS zeroing before C entry; validate the larger image/load contract; verify 4 KiB alignment and usable RAM, 32 successful table allocations and exhaustion reported on the 33rd request (TC-22), duplicate-map rejection, explicit remap, unmap and deferred table reclamation; check that INVLPG prevents stale translations; inspect guard-page non-presence and test fault reporting with a usable exception stack. Existing TC-03/04/15/16 depend on later Ring 3 support. TC-06 remains an unfilled template identifier. FR-07–18 are draft requirement sentences reflecting approved scope; detailed acceptance criteria still require review. Existing FR-01–04 remain in the original workbook. Code presence does not imply successful verification.

## 6. Development roadmap

The workbook estimates roughly 200 hours for overall development, not a measured completion time or fixed schedule. The user's target is completion by mid-January 2027; detailed work breakdown and time allocation remain open.

1. Foundation: boot, kernel, keyboard/VGA/shell v0.1; revalidate the current build.
2. Protection: essential paging, page faults and access checks.
3. User space: Ring 3 entry, system calls, shell migration.
4. Required extensions: PIT, task switching/scheduling and filesystem operations.
5. Optional extensions: dynamic allocation and ATA if adopted.

Open issues: exact page-structure placement and stack/guard usable RAM verification; mapping API details, pool metadata fields and cleanup invariants; unregistered exception policy; later kernel-mode fault policy; Ring 3 transition and syscall convention; PIT frequency and preemption; allocator policies; scheduling and process isolation; ATA policies; filesystem medium and persistence; acceptance criteria and work breakdown.

## 7. Evidence and limitations

The current source includes baseline modules and a Makefile. The [original QEMU notes](<../QEMU_내용.txt>) contain an earlier manual build procedure; use the current Makefile for all current C and assembly modules. This English companion was created from the documented design and source inspection, not a fresh QEMU run. The limited passes above are from user-provided logs, not an independent QEMU rerun. Other planned features and tests remain unverified.
