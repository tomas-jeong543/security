"""Static target contract checks, separate from baseline runtime/image tests."""
from pathlib import Path
import json
import os
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parent.parent
MANIFEST = json.loads((ROOT / "tests/interface_manifest.json").read_text())
GRAPH = json.loads((ROOT / "tests/interface_dependencies.json").read_text())
CC = os.environ.get("CC", "gcc")
FLAGS = ["-m32", "-march=i386", "-std=c11", "-ffreestanding", "-fno-pie",
         "-fno-stack-protector", "-Wall", "-Wextra", "-Werror",
         "-I" + str(ROOT / "src"), "-I" + str(ROOT / "user/include")]

def run(*cmd, **kwargs):
    return subprocess.check_output(cmd, text=True, cwd=ROOT, **kwargs)

def level(path):
    if path.startswith("user/"):
        return 5
    m = re.match(r"src/l([1-4])_", path)
    return int(m.group(1)) if m else 0

# Explicit proposed call graph (not evidence that future calls exist in C).
assert {e["header"] for e in MANIFEST} <= set(GRAPH)
for caller, deps in GRAPH.items():
    assert (ROOT / caller).is_file(), caller
    for dep in deps:
        assert dep in GRAPH and (ROOT / dep).is_file(), (caller, dep)
        assert level(dep) in (level(caller), level(caller)-1), (caller, dep)
done = set()
def visit(node, active):
    assert node not in active, ("proposed call cycle", node, active)
    if node not in done:
        for dep in GRAPH[node]:
            visit(dep, active | {node})
        done.add(node)
for header in GRAPH:
    visit(header, set())

# Every header self-contained; runtime and remaining candidate objects checked.
seen = set()
checked_headers = set()
with tempfile.TemporaryDirectory() as tmp:
    for i, e in enumerate(MANIFEST):
        header, source = ROOT / e["header"], ROOT / e["source"]
        assert header.is_file() and source.is_file(), e
        if header not in checked_headers:
            run(CC, *FLAGS, "-x", "c", "-fsyntax-only", "-", input=f'#include "{header}"\n')
            checked_headers.add(header)
        # A manifest public symbol must also be declared by its own public header.
        # Private assembly symbols remain internal to their C wrappers.
        public = e["functions"]
        probe = f'#include "{header}"\n' + "\n".join(
            f'__typeof__(&{name}) probe_{name};' for name in public)
        run(CC, *FLAGS, "-x", "c", "-fsyntax-only", "-", input=probe)
        obj = str(Path(tmp) / f"{i}.o")
        if source.suffix == ".asm":
            run(os.environ.get("NASM", "nasm"), "-f", "elf32", str(source), "-o", obj)
        else:
            run(CC, *FLAGS, "-c", str(source), "-o", obj)
        nm = run("nm", "-g", "--defined-only", obj)
        actual = {line.split()[-1] for line in nm.splitlines() if len(line.split()) == 3}
        expected = set(e["functions"]) | set(e.get("private_symbols", []))
        assert expected == actual, (source, expected ^ actual)
        assert not (seen & actual), ("duplicate target symbol", source, seen & actual)
        seen |= actual
        if e["header"].startswith("user/"):
            for inc in re.findall(r'^\s*#\s*include\s*"([^"]+)"', source.read_text() + "\n" + header.read_text(), re.M):
                assert inc == "l4_syscall/uapi.h" or (ROOT / "user/include" / inc).is_file(), inc
    # All canonical HAL headers coexist and match the approved public signatures.
    run(CC, *FLAGS, "-fsyntax-only", str(ROOT / "tests/hal/test_hal_interfaces.c"))
    # Wire layouts also checked on a single independent TU.
    run(CC, *FLAGS, "-x", "c", "-fsyntax-only", "-", input='#include "l2_core/memory/boot_info.h"\n#include "l4_syscall/uapi.h"\n')
    # Canonical runtime symbol may be in baseline too: candidate kernel_main must stay excluded.
    recipe = run("make", "-n", "-B", "all")
    assert ".skeleton.c" not in recipe and ".skeleton.o" not in recipe, "placeholder entered baseline build"
print(f"Interface check PASS: {len(MANIFEST)} objects, {len(seen)} 32-bit symbols, {len(GRAPH)} call-graph nodes; candidate ABI layout assertions")
