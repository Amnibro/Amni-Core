#!/usr/bin/env python3
from pathlib import Path
p=Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
d=p.read_text(encoding="utf-8",errors="replace")
old='g_lx_pend[fi].execd=1; for(int spin=0;spin<16&&g_lx_pend[fi].used;spin++){ if(g_lx_pend[fi].parked)break; if(!lx_run_one())break; } if(g_lx_ser){const char* m="[R288-VFORK]"; while(*m)g_lx_ser(*m++);}'
new='g_lx_pend[fi].execd=1; if(g_lx_ser){const char* m="[R288-VFORK]"; while(*m)g_lx_ser(*m++);}'
if old not in d:
    raise SystemExit("spin pattern missing: "+repr(d[d.find("execd=1; for"):d.find("execd=1; for")+200] if "execd=1; for" in d else "no"))
p.write_text(d.replace(old,new,1),encoding="utf-8")
print("nospin ok")
