# Refactor validation — 2026-12-22

Base: remote main `f78e7508c111da9c94c5d3c7eb0de92a3c4d684c`. The remote Makefile, loader and attached project copies contained a 32-sector load contract. The user confirmed the intended local contract was 80 sectors. This branch reconstructs agreed changes; the WSL working tree was not accessible and was not overwritten.

| Check | Result |
|---|---|
| 32-bit freestanding C compilation | 9/9 translation units compiled with GCC 14 |
| Header dependencies and C object symbol graph | No upward/skip-layer references or cycles detected; assembly objects not available |
| Host core checks | PASS: queue, modifier and cursor events; help via key events, echo, version, unknown, clear, backspace, long input and scroll; ASan and UBSan (LeakSanitizer disabled because ptrace prevents it) |
| Makefile/DAP | 40960 bytes / 80 sectors; 32768 + 40960 = expected 73728 bytes |
| Full NASM build, ELF/raw image and QEMU | Not executed successfully: NASM/QEMU unavailable in this environment |
| Paging, #PF, lock protocol runtime | Not implemented; no passing-test claim |
| UML | Four editable PlantUML sources; Component DOT rendered to SVG and inspected; PlantUML rendering not available |

Implementation choices beyond the architectural decisions: restore an explicit real-mode stack and use BIOS EDD LBA for the existing 63-sector second stage, checking carry for both reads; preserve 80-sector kernel transfer. VGA console editing and shell command semantics are retained; keyboard queue events no longer call L3 directly. Atomic acquire/release operations preserve SPSC publication ordering. Current generated binaries are removed from this work branch to prevent stale image execution; historical boot experiments remain intact. No new Paging functionality or scheduler claimed.

Run on WSL:
```sh
make rebuild
python3 tests/check_image.py --boot
python3 tests/check_layers.py
gcc -std=c11 -O2 -Isrc tests/test_core.c src/l2_core/keyboard.c src/l2_core/console.c src/l3_services/shell.c -o /tmp/toyos-core-test
/tmp/toyos-core-test
qemu-system-x86_64 -drive format=raw,file=os12.img
```

In QEMU manually verify keyboard input, help, clear, version, echo, backspace and display scroll. Check A20 and actual ELF addresses with QEMU monitor and readelf/nm. Do not merge until the working tree has been compared with the user's current WSL source and the boot check passes.

## Shell line-editing regression — 2026-12-23

Base: main `8aaf2ae024f3a423b1bc08164ef88b6c3e94a1db`. The two reproduced defects were console-only arrow movement (display and command buffer differed) and Backspace at column zero on a wrapped input line.

- L3 Kernel Main dispatches character and arrow events to L3 Shell. Shell owns the input length and logical cursor; insertion/deletion redraws only the affected suffix and restores the cursor.
- L2 Console owns row/column movement and wraps across adjacent screen rows. L1 HAL, Keyboard Queue, IRQ and Paging decisions are unchanged.
- TC-02: the host regression covers original commands, real scan-code arrow events, middle insertion/deletion, Enter before the end, prompt bounds, column wrap, bottom-row scroll and the 127-character limit.
- PASS: all nine freestanding C objects; header and C object dependency checks; host core tests with ASan/UBSan (LeakSanitizer disabled).
- Pending: NASM, complete ELF/image build, assembly object dependency check, QEMU boot and hardware keyboard/console regression on WSL. No live QEMU test claim.
- The updated interface is within the existing L3-to-L2 and same-layer acyclic dependencies; the component diagram and paging design remain unchanged.

Use the test branch for WSL validation before merging to main.
