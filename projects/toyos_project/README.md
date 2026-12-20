# ToyOS — A minimal 32-bit x86 operating system

ToyOS is a personal learning project that starts with a BIOS boot sector and progresses to a freestanding C kernel. The goal is to understand the boot process, hardware interrupts, memory protection and privilege separation by implementing and testing them directly.

**Status:** In progress. Bootloader, kernel entry, text output, keyboard handling and a basic shell are present in the repository. Paging, user-mode execution, system calls and other later features are planned, not completed.

## Current implementation

- Incremental NASM bootloader experiments (`boot.asm`, `boot2.asm` through `boot12.asm`), including loading additional sectors and entering protected mode.
- A 32-bit kernel linked at `0x10000`, with assembly entry code and freestanding C.
- VGA text output, keyboard interrupt handling and a scan-code queue processed by the kernel main loop.
- A command-table-based shell with `help`, `clear`, `version` and `echo`.
- GNU Make build that links ELF objects, produces a flat kernel binary and builds a bootable raw disk image. It fails instead of silently truncating an oversized kernel.

## Architecture

```text
BIOS -> bootloader -> protected mode -> kernel entry -> kernel_main
                                                       |
                    keyboard IRQ -> scan-code queue -> keyboard_poll
                                                       |
                                                      shell -> VGA
```

| Component | Source |
| --- | --- |
| Current bootloader | [boot12.asm](boot12.asm) |
| Entry and memory layout | [kernel_entry.asm](kernel_entry.asm), [linker.ld](linker.ld) |
| Kernel | [kernel.c](kernel.c) |
| Interrupts and low-level I/O | [interrupts.asm](interrupts.asm), [lowlevel.asm](lowlevel.asm) |
| Keyboard | [keyboard.c](keyboard.c) |
| Console and shell | [vga.c](vga.c), [shell.c](shell.c) |
| Build | [Makefile](Makefile) |

## Build and run

Use a Linux/WSL development environment with GNU Make, GCC capable of producing 32-bit freestanding objects, GNU binutils, NASM and QEMU. From this directory:

On Ubuntu/WSL, install the tools with `sudo apt install gcc binutils make nasm qemu-system-x86 python3`.

```sh
make rebuild
qemu-system-x86_64 -drive format=raw,file=os12.img
```

The current Makefile expects a 32 KiB bootloader and pads the kernel to 16 KiB. The resulting image is 48 KiB. On 2026-12-20, the Makefile dry run and syntax checks of four C translation units passed locally. A [fresh GitHub Actions run](https://github.com/tomas-jeong543/security/actions/runs/50620639303) built the 49,152-byte image (5,716-byte kernel), verified its layout and boot signature, and reached the kernel shell prompt in headless QEMU.

After a clean build, check the disk image and optionally verify startup in headless QEMU:

```sh
python3 tests/check_image.py
python3 tests/check_image.py --boot
```

The boot smoke check is limited to visible startup messages; it does not validate keyboard input or privilege separation. Earlier experimental binaries and images are retained as historical artifacts, not proof that the current source was tested.

## Next milestones

- Selective identity mapping, 4 KiB paging, supervisor-only kernel pages and page-fault handling.
- One Ring 3 program, system calls and privilege-boundary tests; eventually move the shell to user mode.
- PIT timer, task switching/scheduling and basic file operations.
- Optional dynamic allocation and ATA storage access, depending on scope and available time.

The exact memory layout, scheduling policy and filesystem design remain open.

## Documentation

- [Development notes and design roadmap (English)](docs/DESIGN_AND_VALIDATION_EN.md)
- [OS learning notes (English)](docs/OS_LEARNING_NOTES_EN.md)
- [Original requirements and design workbook (Korean)](<docs/toy_os소프트웨어_요구사항및명세서.docx>)
- [Original learning notes (Korean)](docs/newOsknowledge.docx)
- [Original QEMU command notes (Korean)](<QEMU_내용.txt>)
- [Portfolio overview](../../README.md)

AI explanations and scaffolding were used as learning aids. Source review, testing and any future contribution must be independently understood and validated; the project is not presented as entirely unaided work.
