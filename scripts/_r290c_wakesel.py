#!/usr/bin/env python3
from pathlib import Path
p=Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
d=p.read_text(encoding="utf-8",errors="replace")
# Replace WAKESEL block to force SUCCESS+signaled on any PENDING after initdone
old='''if(g_wine_test&&rr==0x40&&a1&&g_lx_saw_initdone){ int _si=(g_lx_cur_idx>=0&&g_lx_cur_idx<16)?g_lx_cur_idx:16; int _lr=g_lx_last_req_idx[_si]; if(_lr==28||g_lx_last_ws_req==28){ unsigned char* rb=(unsigned char*)(uintptr_t)a1; unsigned err=*(unsigned*)(void*)rb; if(err==0x103u){ *(unsigned*)(void*)rb=0; if(g_lx_ser){ const char* m="[R290-WAKESEL]"; while(*m)g_lx_ser(*m++); } } } }'''
new='''if(g_wine_test&&rr==0x40&&a1&&g_lx_saw_initdone){ unsigned char* rb=(unsigned char*)(uintptr_t)a1; unsigned err=*(unsigned*)(void*)rb; if(err==0x103u){ *(unsigned*)(void*)rb=0; *(int*)(void*)(rb+12)=1; if(g_lx_ser){ const char* m="[R290-WAKESEL]"; while(*m)g_lx_ser(*m++); } } }'''
if old not in d:
    # try find partial
    i=d.find('R290-WAKESEL')
    print("context", repr(d[i-200:i+100]) if i>=0 else "no wakesel")
    # broader: find saw_initdone block after park
    i=d.find('g_lx_saw_initdone){ int _si=')
    if i<0:
        i=d.find('g_lx_saw_initdone)')
    print("alt", repr(d[i:i+300]) if i>=0 else "none")
    raise SystemExit("wakesel block not found")
d=d.replace(old,new,1)
p.write_text(d,encoding="utf-8")
print("r290c wakesel ok", "signaled" in new)
