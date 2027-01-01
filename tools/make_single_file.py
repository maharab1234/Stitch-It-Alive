#!/usr/bin/env python3
"""Rebuild MAIN.cpp, the self-contained single-file edition, from src/."""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "src"
HEADERS = ["core_types.h", "game_types.h", "mesh_types.h", "basic_camera.h", "kantha_common.h"]

umbrella = (SRC / "kantha_common.h").read_text()
extern_names = set()
for m in re.finditer(r"^extern\s+[^;]+;", umbrella, re.M):
    for part in m.group(0)[len("extern "):-1].split(","):
        name = re.search(r"([A-Za-z_]\w*)\s*(?:\[|$)", part)
        if name:
            extern_names.add(name.group(1))


def clean(text):
    """Drop local includes and header guards; system includes are hoisted."""
    return "\n".join(line for line in text.splitlines()
                     if not line.startswith('#include "')
                     and not re.match(r"^#(ifndef|define)\s+KANTHA_", line)
                     and not re.match(r"^#endif\s*//\s*KANTHA_", line))


system_includes = []
for h in HEADERS:
    for line in (SRC / h).read_text().splitlines():
        if line.startswith("#include <") and line not in system_includes:
            system_includes.append(line)

sources = sorted(SRC.glob("*.cpp"), key=lambda p: (p.name == "main.cpp", p.name))
globals_block, bodies = [], []
for path in sources:
    lines = path.read_text().splitlines()
    body, i = [], 0
    while i < len(lines):
        line = lines[i]
        m = re.match(r"^(?:extern\s+)?(?:const\s+)?[A-Za-z_][\w:<>,*\s]*?\s+([A-Za-z_]\w*)\s*(?:=|\[|\(|;)", line)
        is_global = (m and m.group(1) in extern_names and not line.startswith((" ", "\t", "#", "/", "}"))
                     and not line.rstrip().endswith("{"))
        if is_global:
            stmt = line
            raw = 'R"(' in line
            while ((raw and ')";' not in stmt) or
                   (not raw and (not stmt.rstrip().endswith(";") or stmt.count("{") > stmt.count("}")))):
                i += 1
                if i >= len(lines):
                    break
                stmt += "\n" + lines[i]
            globals_block.append(stmt)
        else:
            body.append(line)
        i += 1
    bodies.append(f"/* --- {path.name} --- */\n" + clean("\n".join(body)))

out = [(ROOT / "tools" / "single_file_banner.txt").read_text(),
       "\n".join(system_includes),
       "\n/* --- Inlined shared headers --- */",
       "\n".join(clean((SRC / h).read_text()) for h in HEADERS),
       "\n/* --- Shared global state and GPU resources --- */",
       "\n\n".join(globals_block),
       "\n/* --- Modular implementation --- */",
       "\n\n".join(bodies)]
(ROOT / "MAIN.cpp").write_text("\n\n".join(out) + "\n")
print(f"Generated MAIN.cpp ({len((ROOT / 'MAIN.cpp').read_text().splitlines())} lines) "
      f"from {len(HEADERS)} headers and {len(sources)} modules.")
