#!/usr/bin/env python3
from pathlib import Path
import re
import sys

roots = [
    Path(r"d:\mochi\.agents\skills"),
    Path.home() / ".agents" / "skills",
    Path.home() / ".claude" / "skills",
    Path.home() / ".cursor" / "skills",
    Path.home() / ".codex" / "skills",
    Path.home() / ".devin" / "skills",
]
ok = True
for root in roots:
    for name in ("generate-avatar", "blood", "tinyasr"):
        path = root / name / "SKILL.md"
        if not path.exists():
            print(f"MISSING {path}")
            ok = False
            continue
        text = path.read_text(encoding="utf-8")
        match = re.match(r"^---\n(.*?)\n---\n", text, re.S)
        if not match:
            print(f"BAD FRONTMATTER {path}")
            ok = False
            continue
        front = match.group(1)
        skill_name = re.search(r"^name:\s*(\S+)", front, re.M)
        desc = re.search(r"^description:\s*(.+)$", front, re.M)
        if not skill_name or skill_name.group(1) != name:
            print(f"BAD NAME {path}")
            ok = False
        if not desc or not (1 <= len(desc.group(1)) <= 1024):
            print(f"BAD DESCRIPTION {path}")
            ok = False
        lines = len(text.splitlines())
        if lines > 500:
            print(f"TOO LONG {path} ({lines})")
            ok = False
        extra = ""
        if name == "generate-avatar":
            engine = root / name / "engine" / "scripts" / "avatar-validate.ts"
            extra = f" engine={engine.exists()}"
            if not engine.exists():
                ok = False
        print(f"OK {path} lines={lines}{extra}")
sys.exit(0 if ok else 1)
