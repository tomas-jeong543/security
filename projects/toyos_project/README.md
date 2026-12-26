# ToyOS — A minimal 32-bit x86 operating system

ToyOS is a personal learning project that starts with a BIOS boot sector and progresses through a freestanding C kernel, paging, protected user programs, scheduling, storage and IPC.

**Status (2026-12-26):** Bootloader, kernel entry, VGA text output, IRQ1, keyboard queue and kernel shell are present in the repository; the validated pre-v0.4 baseline refactoring (PR #3) is merged into main. The v0.4 documents describe the next implementation target, not completed features. Common detailed-design contracts and Bootloader/Kernel Entry DD are approved; HAL DD is next.

## Current design (v0.4)

- [Integrated API contracts and target skeleton](docs/INTERFACES_v0.4.md): interface-first candidate headers and fail-closed TODO sources; baseline image unchanged. Run `make check-interfaces` before migration.

- [Software Requirements Specification (Korean)](docs/SRS_v0.4.md): scope, functional and nonfunctional requirements, use cases and acceptance criteria.
- [Architecture & Design Specification (Korean)](docs/AD_v0.4.md): five-layer subsystem architecture, memory map, scheduler, synchronization, syscall ABI, file system and IPC, including cross-subsystem collaboration.
- [Detailed Design (Korean, draft)](docs/DD_v0.4.md): approved common interface contracts and the component design roadmap.
- [Bootloader / Kernel Entry Detailed Design (Korean)](docs/DD_BOOTLOADER_v0.4.md): approved target layout, EDD/E820, CRC32, A20, handoff ABI and diagrams; implementation pending.
- [Test Plan (Korean)](docs/TEST_PLAN_v0.4.md): verification cases (TC-01–30), acceptance tracking, and planned implementation gates.
- [Glossary (Korean)](docs/GLOSSARY_v0.4.md): terminology, acronyms and their meaning in ToyOS.
- [Design decision trace (Korean)](docs/DECISIONS_v0.4.md): approved KD, SD and C&C decisions; superseded v0.3 policies and implementation defaults.
- [Documentation validation](docs/VALIDATION_v0.4.md): design checks, rendered diagrams, and tests not run.
- [UML index](docs/uml/v0.4/README.md): rendered SVG diagrams and editable sources.

![Integrated architecture v0.4](docs/uml/v0.4/11_integrated_architecture.svg)

[Resource ownership and references](docs/uml/v0.4/12_resource_ownership.svg) · [Boot and initialization architecture](docs/uml/v0.4/13_boot_initialization_architecture.svg)

[Simplified architecture overview](docs/uml/v0.4/00_architecture_overview.svg) · [Detailed component dependencies](docs/uml/v0.4/02_component.svg) · [User-goal use cases](docs/uml/v0.4/01_use_case.svg)

The target supports single-CPU QEMU (32 MiB baseline RAM), 8 user processes, isolated address spaces, priority/RR/aging, a separate ATA file-system image, an inode/B+ tree file system, message passing/shared memory and a basic user shell. Full scope and exclusions are in the SRS.

## Current implementation and build

- NASM bootloader experiments, protected mode and a 32-bit kernel linked at 0x10000.
- VGA text output, keyboard interrupt/scan-code queue and help/clear/version/echo shell.
- Five-layer refactor of the HAL, core and kernel services. L4/L5 and additional core mechanisms remain future implementation.
- GNU Make produces ELF, flat kernel binary and raw boot image; it rejects oversized kernels.

Use Linux/WSL, GNU Make, GCC with 32-bit freestanding support, NASM, binutils and QEMU. On Ubuntu/WSL install `gcc binutils make nasm qemu-system-x86 python3`.

```sh
make rebuild
qemu-system-x86_64 -drive format=raw,file=os12.img
```

**Current code contract:** 32KiB bootloader + 80-sector (40KiB) kernel = 72KiB boot image. v0.4 specifies the approved 256KiB kernel ceiling (32KiB boot + 256KiB kernel target), 64-sector chunked loader and separate FS disk as future changes; do not interpret that target as the current build contract. Always rebuild before QEMU. The actual WSL tree was not compared byte-for-byte.

Baseline refactoring (before v0.4 detailed design): the bootloader no longer contains the superseded assembly console/shell/IRQ implementation; the 32KiB/80-sector disk contract is unchanged. The kernel shell owns both the input buffer and editing cursor. The keyboard queue still retains 63 unread bytes and drops new bytes when full; the next accepted byte resets transient Shift/extended-prefix state after a gap (lost events cannot be reconstructed, and the known Caps Lock toggle is retained).

```sh
make test-host                  # HAL-mocked C regression tests (no NASM/QEMU)
make test                       # build, image layout, host tests and dependency checks
python3 tests/check_image.py --boot   # QEMU startup smoke
```

Startup smoke testing covers limited boot messages only. For manual regression in QEMU, type `echo ab`, press Left, type `c`, press Enter (expect `acb`); also check Backspace across a wrapped line and Left/Right at the prompt boundary. The host tests cover queue overflow and extended-key cases; they are not a replacement for actual hardware/emulator input validation. See [v0.3 refactor validation](docs/REFACTOR_VALIDATION.md) for actual historical checks; v0.4 is a documentation update, not a new kernel runtime test.

## Design and learning history

- [Consolidated design v0.3 (historical, Korean)](docs/ToyOS_설계서_v0.3.md)
- [Historical design and validation notes (English)](docs/DESIGN_AND_VALIDATION_EN.md)
- [OS learning notes (English)](docs/OS_LEARNING_NOTES_EN.md)
- [Original requirements/design workbook (Korean)](<docs/toy_os소프트웨어_요구사항및명세서.docx>)
- [Original learning notes (Korean)](docs/newOsknowledge.docx)
- [Original QEMU command notes (Korean)](<QEMU_내용.txt>)
- [Portfolio overview](../../README.md)

AI explanations and scaffolding were used as learning aids. Source review, testing and future contributions must be independently understood and validated.
