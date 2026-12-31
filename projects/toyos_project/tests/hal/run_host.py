"""Run independent HAL contract groups; missing target API is RED (build), not PASS."""
import argparse
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
HAL = ROOT / "src/l1_hal"
TEST = ROOT / "tests/hal/test_hal_host.c"
GROUPS = {
    "pic": ("pic.c", ["PIC-init", "PIC-mask", "PIC-invalid", "PIC-IRQ"]),
    "pit": ("pit.c", ["PIT-valid", "PIT-invalid"]),
    "serial": ("serial.c", ["UART-unready", "UART-init", "UART-bad", "UART-ready", "UART-timeout"]),
    "vga": ("vga_hw.c", ["VGA-cursor"]),
    "atomic": (None, ["atomic-load-store"]),
}

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("groups", nargs="*", choices=list(GROUPS))
    parser.add_argument("--cc", default=os.environ.get("CC", "gcc"))
    parser.add_argument("--pic-mask-only", action="store_true", help="Run TODO-03-2a independently of IRQ acceptance/EOI")
    args = parser.parse_args()
    if args.pic_mask_only and args.groups:
        parser.error("--pic-mask-only cannot be combined with groups")
    build = ROOT / "build/hal-test/host"
    build.mkdir(parents=True, exist_ok=True)
    passed = failed = blocked = 0
    typed = "IrqState" in (HAL / "cpu.h").read_text()
    for group in (["pic"] if args.pic_mask_only else (args.groups or GROUPS)):
        source, cases = GROUPS[group]
        if args.pic_mask_only:
            cases = ["PIC-init", "PIC-mask", "PIC-mask-invalid"]
        output = build / ("pic-mask-only" if args.pic_mask_only else group)
        cmd = [args.cc, "-std=c11", "-Wall", "-Wextra", "-Werror",
               "-Wno-unused-function", "-I" + str(ROOT / "src"), "-DTEST_" + group.upper()]
        if args.pic_mask_only:
            cmd.append("-DTEST_PIC_MASK_ONLY")
        if typed:
            cmd.append("-DTYPED_IRQ")
        cmd += [str(TEST)]
        if source:
            real = HAL / source
            if not real.exists():
                real = HAL / source.replace(".c", ".skeleton.c")
            cmd.append(str(real))
        cmd += ["-o", str(output)]
        cp = subprocess.run(cmd, capture_output=True, text=True)
        if cp.returncode:
            print(f"RED BUILD [{group}]: {', '.join(cases)}\n{cp.stderr}", flush=True)
            blocked += len(cases)
            continue
        for case in cases:
            try:
                cp = subprocess.run([str(output), case], capture_output=True, text=True, timeout=5)
                if cp.returncode == 0 and cp.stdout.strip() == "PASS":
                    print(f"PASS {case}", flush=True)
                    passed += 1
                else:
                    print(f"RED {case}: {cp.stderr.strip() or cp.stdout.strip() or cp.returncode}", flush=True)
                    failed += 1
            except subprocess.TimeoutExpired:
                print(f"RED {case}: timeout", flush=True)
                failed += 1
    print(f"HAL host: PASS={passed}, RED={failed}, RED_BUILD={blocked}", flush=True)
    return int(bool(failed or blocked))

if __name__ == "__main__":
    sys.exit(main())
