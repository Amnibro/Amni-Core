#!/usr/bin/env python3
from pathlib import Path
p=Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
d=p.read_text(encoding="utf-8",errors="replace")
old='if(g_lx_cur_idx<0 && g_lx_cow2_live && g_reexecd<2 && g_lx_execve){'
new='if(g_lx_cur_idx<0 && g_lx_cow2_live && g_reexecd<2 && g_lx_execve && !g_lx_vfork_pending && !g_lx_saw_initdone){'
assert d.count(old)>=1, "reexec gate missing"
d=d.replace(old,new,1)
# After R290-VFORK: pump child so wait_suspend/resume can complete
old3='if(g_lx_ser){const char* m="[R290-VFORK]"; while(*m)g_lx_ser(*m++);}'
new3='if(g_lx_ser){const char* m="[R290-VFORK]"; while(*m)g_lx_ser(*m++);} for(int _pk=0;_pk<400&&g_lx_pend[fi].used;_pk++){ if(!lx_run_one())break; } if(g_lx_ser){const char* m="[R290-PUMP]"; while(*m)g_lx_ser(*m++);}'
if old3 not in d:
    raise SystemExit("vfork marker missing")
d=d.replace(old3,new3,1)
p.write_text(d,encoding="utf-8")
bal=0
for ch in d:
    bal+=1 if ch=='{' else (-1 if ch=='}' else 0)
print("r290b ok brace",bal,"PUMP","R290-PUMP" in d)
