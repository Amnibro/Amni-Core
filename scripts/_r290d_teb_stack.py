#!/usr/bin/env python3
from pathlib import Path
p=Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
d=p.read_text(encoding="utf-8",errors="replace")
if 'g_lx_init_teb' not in d:
    d=d.replace('static int g_lx_saw_initdone=0;','static int g_lx_saw_initdone=0; static uint64_t g_lx_init_teb=0;',1)
old='if((int)rq==4)g_lx_saw_initdone=1;'
new='if((int)rq==4){ g_lx_saw_initdone=1; if(a2>=24ull)g_lx_init_teb=*(const uint64_t*)(const void*)((const char*)(uintptr_t)a1+16); }'
if old in d:
    d=d.replace(old,new,1)
elif 'g_lx_init_teb=*(const uint64_t' not in d:
    # already expanded form from prior partial?
    oldb='if((int)rq==4){ g_lx_saw_initdone=1; }'
    if oldb in d:
        d=d.replace(oldb,new,1)
# Fix TEB stack on INITPARK (before client continues to signal_start_thread)
old2='if(g_lx_ser){ const char* m="[R290-INITPARK sus="; while(*m)g_lx_ser(*m++); g_lx_ser((char)(\'0\'+(rb[8]&1))); g_lx_ser(\']\'); } if(g_lx_clone_cur&&g_lx_cur_idx>=0)lx_park();'
new2='''if(g_lx_init_teb>=0x10000ull){ uint64_t* psb=(uint64_t*)(uintptr_t)(g_lx_init_teb+8ull); uint64_t* psl=(uint64_t*)(uintptr_t)(g_lx_init_teb+16ull); uint64_t sb=*psb,sl=*psl; if(g_lx_ser){ const char* m="[R290-TEB sb="; while(*m)g_lx_ser(*m++); lxhex(sb); const char* m2=" sl="; while(*m2)g_lx_ser(*m2++); lxhex(sl); g_lx_ser(']'); } if(sb<0x10000ull||sb<sl){ *psb=0x7ffffe3a0000ull; *psl=0x7ffffe390000ull; if(g_lx_ser){ const char* m="[R290-FIXSTACK]"; while(*m)g_lx_ser(*m++); } } } if(g_lx_ser){ const char* m="[R290-INITPARK sus="; while(*m)g_lx_ser(*m++); g_lx_ser((char)('0'+(rb[8]&1))); g_lx_ser(']'); } if(g_lx_clone_cur&&g_lx_cur_idx>=0)lx_park();'''
if old2 not in d:
    raise SystemExit("initpark not found "+repr(d[d.find("INITPARK")-30:d.find("INITPARK")+150] if "INITPARK" in d else "x"))
d=d.replace(old2,new2,1)
p.write_text(d,encoding="utf-8")
bal=0
for ch in d:
    bal+=1 if ch=='{' else (-1 if ch=='}' else 0)
print("r290d ok brace",bal,"FIXSTACK","R290-FIXSTACK" in d,"TEB","R290-TEB" in d)
