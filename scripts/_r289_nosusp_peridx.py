#!/usr/bin/env python3
from pathlib import Path
root=Path(__file__).resolve().parents[1]
src=root/"src"/"kernel"/"linuxabi.c"
d=src.read_text(encoding="utf-8",errors="replace")
o=d
old='static int g_lx_vfork_pending=0; static int g_lx_last_ws_req=-1; static int g_lx_last_ws_fd=-1;'
new='static int g_lx_vfork_pending=0; static int g_lx_last_ws_req=-1; static int g_lx_last_ws_fd=-1; static int g_lx_last_req_idx[18]; static int g_lx_saw_initdone=0;'
if old not in d:
    old='static int g_lx_vfork_pending=0; static int g_lx_last_ws_req=-1;'
    new='static int g_lx_vfork_pending=0; static int g_lx_last_ws_req=-1; static int g_lx_last_ws_fd=-1; static int g_lx_last_req_idx[18]; static int g_lx_saw_initdone=0;'
assert old in d, "statics"
d=d.replace(old,new,1)
old='g_lx_last_ws_req=(int)rq; g_lx_last_ws_fd=(int)a0;'
new='g_lx_last_ws_req=(int)rq; g_lx_last_ws_fd=(int)a0; { int _si=(g_lx_cur_idx>=0&&g_lx_cur_idx<16)?g_lx_cur_idx:16; g_lx_last_req_idx[_si]=(int)rq; if((int)rq==4)g_lx_saw_initdone=1; }'
if old not in d:
    old='g_lx_last_ws_req=(int)rq;'
    new='g_lx_last_ws_req=(int)rq; g_lx_last_ws_fd=(int)a0; { int _si=(g_lx_cur_idx>=0&&g_lx_cur_idx<16)?g_lx_cur_idx:16; g_lx_last_req_idx[_si]=(int)rq; if((int)rq==4)g_lx_saw_initdone=1; }'
assert old in d, "track"
d=d.replace(old,new,1)
old='if(g_wine_test&&rr==0x40&&a1&&g_lx_last_ws_req==4&&g_lx_last_ws_fd==(int)a0){ unsigned char* rb=(unsigned char*)(uintptr_t)a1; if(rb[8]|rb[9]|rb[10]|rb[11]){ rb[8]=rb[9]=rb[10]=rb[11]=0; if(g_lx_ser){ const char* m="[R288-NOSUSP]"; while(*m)g_lx_ser(*m++); } } }'
new='if(g_wine_test&&rr==0x40&&a1){ int _si=(g_lx_cur_idx>=0&&g_lx_cur_idx<16)?g_lx_cur_idx:16; int _lr=g_lx_last_req_idx[_si]; if(_lr==4||g_lx_last_ws_req==4){ unsigned char* rb=(unsigned char*)(uintptr_t)a1; unsigned err=*(unsigned*)(void*)rb; unsigned rsz=*(unsigned*)(void*)(rb+4); if(err==0&&(rb[8]|rb[9]|rb[10]|rb[11])){ rb[8]=rb[9]=rb[10]=rb[11]=0; g_lx_last_req_idx[_si]=-1; if(g_lx_last_ws_req==4)g_lx_last_ws_req=-1; if(g_lx_ser){ const char* m="[R289-NOSUSP]"; while(*m)g_lx_ser(*m++); const char* m2=" rsz="; while(*m2)g_lx_ser(*m2++); lxhex((uint64_t)rsz); g_lx_ser(\']\'); } } } }'
if old not in d:
    old='if(g_wine_test&&rr==0x40&&a1&&g_lx_last_ws_req==4){ unsigned char* rb=(unsigned char*)(uintptr_t)a1; if(rb[8]|rb[9]|rb[10]|rb[11]){ rb[8]=rb[9]=rb[10]=rb[11]=0; if(g_lx_ser){ const char* m="[R288-NOSUSP]"; while(*m)g_lx_ser(*m++); } } }'
assert old in d, "nosusp site: "+repr(d[d.find("NOSUSP")-80:d.find("NOSUSP")+100] if "NOSUSP" in d else "none")
d=d.replace(old,new,1)
old='g_lx_pend[fi].execd=1; for(int spin=0;spin<4000&&g_lx_pend[fi].used;spin++){ if(g_lx_pend[fi].parked)break; if(!lx_run_one())break; } if(g_lx_ser){const char* m="[R288-VFORK]"; while(*m)g_lx_ser(*m++);}'
new='g_lx_pend[fi].execd=1; g_lx_saw_initdone=0; for(int spin=0;spin<8000&&g_lx_pend[fi].used;spin++){ if(g_lx_pend[fi].parked)break; if(g_lx_saw_initdone&&spin>2)break; if(!lx_run_one())break; } if(g_lx_ser){const char* m="[R289-VFORK]"; while(*m)g_lx_ser(*m++);}'
if old not in d:
    old='g_lx_pend[fi].execd=1; for(int spin=0;spin<4000&&g_lx_pend[fi].used;spin++){ if(g_lx_pend[fi].parked)break; if(!lx_run_one())break; } if(g_lx_ser){const char* m="[R288-VFORK]"; while(*m)g_lx_ser(*m++);}'
assert old in d, "vfork spin"
d=d.replace(old,new,1)
assert d!=o
src.write_text(d,encoding="utf-8")
bal=0
for ch in d:
    bal+=1 if ch=="{" else (-1 if ch=="}" else 0)
print("r289 patched brace",bal,"R289-NOSUSP", "R289-NOSUSP" in d, "R289-VFORK","R289-VFORK" in d)
