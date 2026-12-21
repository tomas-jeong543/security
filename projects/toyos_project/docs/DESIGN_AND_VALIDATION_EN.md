# ToyOS — Requirements, design and validation

English technical companion to the [Korean v0.3 engineering workbook](<toy_os소프트웨어_요구사항및명세서.docx>), dated 2026-11-05. This document translates and consolidates its substantive decisions and plans; blank classroom templates and unfinished diagram placeholders are not reproduced. The original workbook remains the authoritative record. Requirements describe WHAT the system must do; design describes HOW. An approved target is not an implementation or test result.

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
| Interrupts | Interrupt initialization and keyboard IRQ | Page-fault handling, IRQ0, syscall entry |
| Keyboard | IRQ reads scan codes into circular queue; main loop drains queue | Define invariants and concurrency rules |
| Shell | Command dispatch and input buffer | Begin in Ring 0; migrate to Ring 3 after user-mode support |
| VGA | Text console output | Reuse via controlled kernel service where appropriate |
| Paging/user/task/filesystem | Not established by current source review | Implement and verify required features |

Current flow: IRQ1 -> ISR -> scan-code queue -> keyboard_poll -> shell_handle_char -> VGA. Planned logical flows include PIT ticks, task state/context, system-call requests and file CRUD. The design must define shared-state access and what work is permitted inside interrupt context.

## 4. Memory and privilege protection

| Design topic | Approved direction | Not yet verified or decided |
| --- | --- | --- |
| Initial virtual mapping (ADR-02) | Selectively identity-map essential regions, not the entire low 4 MiB | Exact addresses and sizes |
| Page size | 4 KiB on 32-bit x86 | Page-table placement and validation |
| Kernel pages | Supervisor-only (U/S=0) | Actual permissions |
| Code/data separation (ADR-03) | Kernel code read-only, data and stack writable | Section boundaries and CR0.WP behavior |
| Initial user space (ADR-01) | One Ring 3 program | TSS, kernel stack and transition procedure |
| Shell | Initially Ring 0, later Ring 3 | Migration approach and timing |
| Exceptions (ADR-04) | Detect and handle protection violations | Fault-code interpretation and recovery/termination policy |

The linker starts the kernel at 0x10000. VGA text memory is at 0xB8000; mapping length remains to be determined. Exact starts and ends for text, rodata, data, BSS, stack, page structures and user regions must be confirmed against actual binaries and execution state. Link-time layout is not proof of paging protection.

## 5. Verification plan and traceability

These are planned checks, not test results. Distinguish verification against requirements from validation of the project's educational and security goals. Record environment, image/version, procedure, expected and observed behavior, evidence and verdict for every executed test.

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

TC-06 remains an unfilled template identifier. FR-07–18 are draft requirement sentences reflecting approved scope; detailed acceptance criteria still require review. Existing FR-01–04 remain in the original workbook. Code presence does not imply successful verification.

## 6. Development roadmap

The workbook estimates roughly 200 hours for overall development, not a measured completion time or fixed schedule.

1. Foundation: boot, kernel, keyboard/VGA/shell v0.1; revalidate the current build.
2. Protection: essential paging, page faults and access checks.
3. User space: Ring 3 entry, system calls, shell migration.
4. Required extensions: PIT, task switching/scheduling and filesystem operations.
5. Optional extensions: dynamic allocation and ATA if adopted.

Open issues: exact page-table/stack placement; page-fault recovery; Ring 3 transition and syscall convention; PIT frequency and preemption; allocator policies; scheduling and process isolation; ATA policies; filesystem medium and persistence; acceptance criteria and work breakdown.

## 7. Evidence and limitations

The current source includes baseline modules and a Makefile. The [original QEMU notes](<../QEMU_내용.txt>) contain an earlier manual build procedure; use the current Makefile for all current C and assembly modules. This English companion was created from the documented design and source inspection, not a fresh QEMU run. No planned feature is claimed as delivered, and no new pass results were generated.
