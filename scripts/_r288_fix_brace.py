#!/usr/bin/env python3
from pathlib import Path
p=Path(__file__).resolve().parents[1]/Path("src/kernel/linuxabi.c")
d=p.read_text(encoding="utf-8",errors="replace")
bad='if(g_wine_test&&rr==0x40&&a1&&g_lx_last_ws_req==4){ unsigned char* rb=(unsigned char*)(uintptr_t)a1; if(rb[8]|rb[9]|rb[10]|rb[11]){ rb[8]=rb[9]=rb[10]=rb[11]=0; if(g_lx_ser){ const char* m="[R288-NOSUSP]"; while(*m)g_lx_ser(*m++); } } } }'
good='if(g_wine_test&&rr==0x40&&a1&&g_lx_last_ws_req==4){ unsigned char* rb=(unsigned char*)(uintptr_t)a1; if(rb[8]|rb[9]|rb[10]|rb[11]){ rb[8]=rb[9]=rb[10]=rb[11]=0; if(g_lx_ser){ const char* m="[R288-NOSUSP]"; while(*m)g_lx_ser(*m++); } } }'
if bad not in d:
    i=d.find("R288-NOSUSP")
    print("context",repr(d[i-100:i+140]))
    raise SystemExit("bad pattern missing")
d=d.replace(bad,good,1)
p.write_text(d,encoding="utf-8")
c0=d.find("case 0:"); c60=d.find("case 60:"); chunk=d[c0:c60]
bal=0; minb=0
for ch in chunk:
    bal+=1 if ch=="{" else (-1 if ch=="}" else 0)
    minb=min(minb,bal)
print("fixed brace end",bal,"min",minb,"R288", "R288-NOSUSP" in d)
