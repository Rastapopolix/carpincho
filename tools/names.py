#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""app/cp_names.h and cp_names_end.h: every file-scope name of src/ gets a cp_ in front in the FM-1's one unit, so none
meets the platform's. Run it after adding a function or a variable (--check: are they current?)."""
import pathlib, re, subprocess, sys
R = pathlib.Path(__file__).resolve().parents[1]
names = set()
for f in ("engine", "synth", "out", "run", "ui"):
    o = R / f"build/{f}.names.o"; o.parent.mkdir(exist_ok=True)
    subprocess.run(["gcc", "-w", "-O0", "-fkeep-static-consts", "-fkeep-static-functions", "-fno-stack-protector", "-I" + str(R / "src"), "-c", str(R / f"src/{f}.c"), "-o", str(o)], check=True)
    for l in subprocess.run(["nm", str(o)], check=True, capture_output=True, text=True).stdout.splitlines():
        t, n = l.split()[-2:]
        if t in "tTdDbBrRC" and re.fullmatch(r"[A-Za-z_]\w*", n): names.add(n)
        elif t in "tTdDbBrRC" and "." not in n[:1]: pass
keep = {"host_midi", "MO_FONT"}                              # (the platform has the same face)
src = "".join(p.read_text() for p in (R / "src").glob("*.[ch]"))
names |= set(re.findall(r"^enum \{([^}]*)\}", src, re.M) and re.findall(r"\b([A-Z][A-Z0-9_]*)\b", " ".join(re.findall(r"^enum \{([^}]*)\}", src, re.M))))
names |= set(re.findall(r"^typedef struct [^;]*?\} (\w+);", src, re.M | re.S)) | set(re.findall(r"\} (\w+_t);", src))
names = sorted(names - keep)
macros = sorted(set(re.findall(r"^#define (\w+)", "".join((R / "src" / f).read_text() for f in ("carpincho.h", "out.h", "ui.h", "engine.c", "synth.c", "out.c", "run.c", "ui.c", "draw.c", "land.c", "help.c", "menu.c", "keep.c", "scene.c", "setup.c", "host.c", "own.h", "wires.c")), re.M)) - {"CARPINCHO_H", "CARPINCHO_OUT_H", "CARPINCHO_UI_H", "CP_POOL", "CP_HOT", "CP_PUBLISH", "CP_BUILD", "HOST_SCAN"})
a = "/* Made by tools/names.py: Carpincho's own names, so that none meets the platform's in the one unit */\n" + "".join(f"#define {n} cp_{n}\n" for n in names)
b = "/* Made by tools/names.py */\n" + "".join(f"#undef {n}\n" for n in sorted(set(names) | set(macros)))
bad = 0
for f, t in (("cp_names.h", a), ("cp_names_end.h", b)):
    p = R / "app" / f
    if "--check" in sys.argv: bad |= not p.exists() or p.read_text() != t
    else: p.write_text(t)
sys.exit("tools/names.py: app/cp_names.h is out of date" if bad else 0)
