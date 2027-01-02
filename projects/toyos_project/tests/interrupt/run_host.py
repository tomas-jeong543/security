"""Real L2 candidate code, separate process per case; no privileged host I/O."""
import argparse
from pathlib import Path
import subprocess
import sys
import resource

ROOT = Path(__file__).resolve().parents[2]
CASES = ("gdt-encode", "tss-init", "desc-invalid", "desc-layout", "ctrl-order", "ctrl-gates", "irq0", "irq1",
         "unregistered", "spurious7", "spurious15", "nested", "timer", "timer-fail",
         "log", "log-fail", "panic", "fault", "fault-ud", "irq2", "accept-error", "timer-rollover", "ctrl-repeat", "timer-preinit",
         "mask-error", "eoi-error", "bad-vector", "fault-user-unready",
         "desc-boundaries", "log-positions", "df-direct", "fault-record-pf", "fault-record-ud", "panic-reentry")
REAL_CASES = ("hal-boundary", "hal-irq0", "hal-irq1", "hal-unregistered3", "hal-unregistered15",
              "hal-spurious7", "hal-spurious15", "hal-log", "hal-log-down", "hal-panic", "hal-df",
              "completed", "irq-shell", "timer-pit", "log-console", "log-uart-timeout")
MODULES = ("interrupt/descriptors", "interrupt/interrupt_control", "interrupt/timer",
           "interrupt/fault", "console/log")

def sources():
    for stem in MODULES:
        path = ROOT / "src/l2_core" / (stem + ".c")
        yield path if path.exists() else path.with_suffix(".skeleton.c")

def main():
    resource.setrlimit(resource.RLIMIT_CORE, (0, 0))
    parser = argparse.ArgumentParser()
    parser.add_argument("--cc", default="gcc")
    parser.add_argument("--real-hal", action="store_true")
    parser.add_argument("cases", nargs="*", choices=None)
    args = parser.parse_args()
    available = REAL_CASES if args.real_hal else CASES
    cases = args.cases or available
    if any(case not in available for case in cases):
        parser.error("unknown test case")
    build = ROOT / "build/boot-target/interrupt-test/host"
    build.mkdir(parents=True, exist_ok=True)
    exe = build / ("real-hal" if args.real_hal else "contract")
    fixture = "test_real_hal.c" if args.real_hal else "test_host.c"
    hal = ROOT / "src/l1_hal"
    real = [hal / name for name in ("pic.c", "pit.c", "serial.c", "vga_hw.c",
                                  "cpu_irq_wrapper.c", "cpu_paging_wrapper.c")]
    real.extend(ROOT / name for name in ("src/l2_core/keyboard.c", "src/l2_core/console.c", "src/l3_services/shell.c"))
    try:
        subprocess.run([args.cc, "-std=c11", "-Wall", "-Wextra", "-Werror", "-fno-pie", "-no-pie",
                        "-DTOYOS_INTERRUPT_TEST", "-Isrc", "-Itests/interrupt", str(ROOT/"tests/interrupt"/fixture),
                        *map(str, sources()), *map(str, real if args.real_hal else []), "-o", str(exe)], cwd=ROOT, check=True)
    except (OSError, subprocess.CalledProcessError):
        print("ERROR BUILD: interrupt host test did not compile/link")
        return 2
    failed = 0
    for case in cases:
        try:
            result = subprocess.run([str(exe), case], cwd=ROOT, timeout=3)
            if result.returncode:
                print(f"RED {case}: exit={result.returncode}", flush=True)
                failed += 1
        except subprocess.TimeoutExpired:
            print(f"RED {case}: timeout", flush=True)
            failed += 1
    print(f"Interrupt {'real HAL' if args.real_hal else 'host'}: {len(cases)-failed}/{len(cases)} PASS; {failed} RED")
    return int(bool(failed))

if __name__ == "__main__":
    sys.exit(main())
