#!/usr/bin/env python3
from pathlib import Path
import re
p = Path(__file__).resolve().parents[1] / "src" / "kernel" / "efi_syscalls.c"
t = p.read_text(encoding="utf-8", errors="replace")
m = re.search(r"AMNI_ZP2M_BATCH = (\d+)", t)
print("was", m.group(1) if m else None)
if "AMNI_ZP2M_BATCH = 255" in t:
    t = t.replace("AMNI_ZP2M_BATCH = 255", "AMNI_ZP2M_BATCH = 4095", 1)
elif "AMNI_ZP2M_BATCH = 63" in t:
    t = t.replace("AMNI_ZP2M_BATCH = 63", "AMNI_ZP2M_BATCH = 4095", 1)
p.write_text(t, encoding="utf-8")
m = re.search(r"AMNI_ZP2M_BATCH = (\d+)", t)
print("now", m.group(1) if m else None)
