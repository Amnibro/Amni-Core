#!/usr/bin/env python3
from pathlib import Path
p=Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
d=p.read_text(encoding="utf-8",errors="replace")
old='g_lx_pend[fi].execd=1; if(g_lx_ser){const char* m="[R288-VFORK]"; while(*m)g_lx_ser(*m++);}'
new='g_lx_pend[fi].execd=1; for(int spin=0;spin<4000&&g_lx_pend[fi].used;spin++){ if(g_lx_pend[fi].parked)break; if(g_lx_last_ws_req==4&&spin>0)break; if(!lx_run_one())break; } if(g_lx_ser){const char* m="[R288-VFORK]"; while(*m)g_lx_ser(*m++);}'
if old not in d: raise SystemExit("nospin pattern missing")
p.write_text(d.replace(old,new,1),encoding="utf-8")
print("spin+break-on-init_process_done ok")
