"""Real L2 candidate code, separate process per case; no privileged host I/O."""
import argparse
from pathlib import Path
import subprocess
import sys
import resource

ROOT = Path(__file__).resolve().parents[2]
CASES = ("desc-invalid", "desc-layout", "ctrl-order", "ctrl-gates", "irq0", "irq1",
         "unregistered", "spurious7", "spurious15", "nested", "timer", "timer-fail",
         "log", "log-fail", "panic", "fault", "fault-ud", "irq2", "accept-error", "timer-rollover")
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
    parser.add_argument("cases", nargs="*", choices=None)
    args = parser.parse_args()
    cases = args.cases or CASES
    if any(case not in CASES for case in cases):
        parser.error("unknown test case")
    build = ROOT / "build/boot-target/interrupt-test/host"
    build.mkdir(parents=True, exist_ok=True)
    exe = build / "contract"
    try:
        subprocess.run([args.cc, "-std=c11", "-Wall", "-Wextra", "-Werror", "-fno-pie", "-no-pie",
                        "-DTOYOS_INTERRUPT_TEST", "-Isrc", "-Itests/interrupt", str(ROOT/"tests/interrupt/test_host.c"),
                        *map(str, sources()), "-o", str(exe)], cwd=ROOT, check=True)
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
    print(f"Interrupt host: {len(cases)-failed}/{len(cases)} PASS; {failed} RED")
    return int(bool(failed))

if __name__ == "__main__":
    sys.exit(main())
