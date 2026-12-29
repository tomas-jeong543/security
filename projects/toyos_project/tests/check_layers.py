"""Check direct includes and object-file symbols for architectural dependencies."""
from pathlib import Path
import re
import subprocess

root = Path(__file__).resolve().parent.parent
src = root / "src"
paths = list(src.rglob("*.c")) + list(src.rglob("*.h")) + list(src.rglob("*.asm"))
def level(p):
    first = p.relative_to(src).parts[0]
    return int(first[1]) if re.match(r"l[1-5]_", first) else None

for path in paths:
    for header in re.findall(r'^\s*#\s*include\s*"([^"]+)"', path.read_text(encoding="utf-8-sig"), re.M):
        target = path.parent / header
        if not target.exists():
            target = src / header
        assert target.exists(), (path, header)
        if target.resolve() in {(src / "common" / n).resolve() for n in ("values.h", "units.h")}:
            assert level(path) in (1, 2, 3) or path.parent == src / "common", path
            continue
        assert path.parent != src / "common", (path, target)
        a, b = level(path), level(target)
        assert a is None or b in (a, a - 1), (path, target)

# The isolated boot smoke target intentionally has duplicate entry/main symbols.
# Its own link validates them; do not mix target and baseline object graphs.
objects = sorted(p for p in (root / "build").rglob("*.o")
                 if p.relative_to(root / "build").parts[0] != "boot-target")
if objects:
    owners, dependencies = {}, {}
    for obj in objects:
        out = subprocess.check_output(["nm", "-g", str(obj)], text=True)
        refs = []
        for line in out.splitlines():
            part = line.split()
            if len(part) == 2 and part[0] == "U":
                refs.append(part[1])
            elif len(part) == 3:
                owners[part[2]] = obj
        dependencies[obj] = refs
    graph = {obj: set() for obj in objects}
    for obj, refs in dependencies.items():
        a = obj.relative_to(root / "build").parts[0]
        for ref in refs:
            other = owners.get(ref)
            if other is None or other == obj:
                continue
            b = other.relative_to(root / "build").parts[0]
            if a.startswith("l"):
                assert b.startswith("l") and int(b[1]) in (int(a[1]), int(a[1])-1), (obj, other)
            graph[obj].add(other)
    def visit(obj, active, done):
        assert obj not in active, ("cycle", obj)
        if obj in done:
            return
        active.add(obj)
        for child in graph[obj]:
            visit(child, active, done)
        active.remove(obj)
        done.add(obj)
    done = set()
    for obj in graph:
        visit(obj, set(), done)
    print(f"Object dependency check PASS ({len(objects)} available objects; unresolved symbols excluded)")
print("Header layer check PASS")
