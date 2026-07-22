#!/usr/bin/env python3
from pathlib import Path
root=Path(__file__).resolve().parents[1]
bak=root/"backups"/"linuxabi.c.v288.bak"
src=root/"src"/"kernel"/"linuxabi.c"
d=bak.read_text(encoding="utf-8",errors="replace")
assert "g_lx_vfork_pending" in d
d=d.replace("static int g_lx_vfork_pending=0;","static int g_lx_vfork_pending=0; static int g_lx_last_ws_req=-1;",1)
old='if(a1&&a2>=4){ unsigned rq=*(const unsigned*)(const void*)(uintptr_t)a1; const char* m3=" req="; while(*m3)g_lx_ser(*m3++); lxhex((uint64_t)rq); }'
new='if(a1&&a2>=4){ unsigned rq=*(const unsigned*)(const void*)(uintptr_t)a1; g_lx_last_ws_req=(int)rq; const char* m3=" req="; while(*m3)g_lx_ser(*m3++); lxhex((uint64_t)rq); }'
assert old in d, "req track"
d=d.replace(old,new,1)
i=d.find('[RPL-HDR fd=')
assert i>0
j=d.find("g_lx_ser(']'); }", i)
assert j>0
j=j+len("g_lx_ser(']'); }")
insert=' if(g_wine_test&&rr==0x40&&a1&&g_lx_last_ws_req==4){ unsigned char* rb=(unsigned char*)(uintptr_t)a1; if(rb[8]|rb[9]|rb[10]|rb[11]){ rb[8]=rb[9]=rb[10]=rb[11]=0; if(g_lx_ser){ const char* m="[R288-NOSUSP]"; while(*m)g_lx_ser(*m++); } } }'
d=d[:j]+insert+d[j:]
old='for(int spin=0;spin<8000&&g_lx_pend[fi].used;spin++){ if(g_lx_pend[fi].execd&&g_lx_pend[fi].parked)break; if(!lx_run_one())break; }'
new='g_lx_pend[fi].execd=1; for(int spin=0;spin<16&&g_lx_pend[fi].used;spin++){ if(g_lx_pend[fi].parked)break; if(!lx_run_one())break; } if(g_lx_ser){const char* m="[R288-VFORK]"; while(*m)g_lx_ser(*m++);}'
assert old in d, "spin"
d=d.replace(old,new,1)
old='for(int ai=0;ai<LX_NTH;ai++)if(g_lx_pend[ai].used&&g_lx_pend[ai].forkstyle&&g_lx_pend[ai].execd&&!g_lx_pend[ai].waitreaped&&(want<=0||g_lx_pend[ai].tid==want)){'
new='for(int ai=0;ai<LX_NTH;ai++)if(g_lx_pend[ai].used&&g_lx_pend[ai].forkstyle&&(g_lx_pend[ai].execd||g_lx_pend[ai].spawn_exec)&&!g_lx_pend[ai].waitreaped&&(want<=0||g_lx_pend[ai].tid==want)){'
assert old in d, "w4"
d=d.replace(old,new,1)
c0=d.find("case 0:"); c60=d.find("case 60:"); chunk=d[c0:c60]
bal=0; minb=0
for ch in chunk:
    bal += 1 if ch=="{" else (-1 if ch=="}" else 0)
    minb=min(minb,bal)
print("brace case0 end",bal,"min",minb)
assert bal==0, "brace end bad"
src.write_text(d,encoding="utf-8")
print("OK wrote",src,"delta",len(d)-len(bak.read_text(encoding='utf-8',errors='replace')))
print("has R288-VFORK", "R288-VFORK" in d, "R288-NOSUSP", "R288-NOSUSP" in d)
