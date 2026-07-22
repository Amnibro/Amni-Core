#!/usr/bin/env python3
from pathlib import Path
root=Path(__file__).resolve().parents[1]
bak=root/"backups"/"linuxabi.c.v288.bak"
src=root/"src"/"kernel"/"linuxabi.c"
d=bak.read_text(encoding="utf-8",errors="replace")
d=d.replace("static int g_lx_vfork_pending=0;","static int g_lx_vfork_pending=0; static int g_lx_last_ws_req=-1;",1)
old='if(a1&&a2>=4){ unsigned rq=*(const unsigned*)(const void*)(uintptr_t)a1; const char* m3=" req="; while(*m3)g_lx_ser(*m3++); lxhex((uint64_t)rq); }'
new='if(a1&&a2>=4){ unsigned rq=*(const unsigned*)(const void*)(uintptr_t)a1; g_lx_last_ws_req=(int)rq; const char* m3=" req="; while(*m3)g_lx_ser(*m3++); lxhex((uint64_t)rq); }'
assert old in d; d=d.replace(old,new,1)
i=d.find('[RPL-HDR fd=')
j=d.find("g_lx_ser(']'); }", i)
j=j+len("g_lx_ser(']'); }")
ins=' if(g_wine_test&&rr==0x40&&a1&&g_lx_last_ws_req==4){ unsigned char* rb=(unsigned char*)(uintptr_t)a1; if(rb[8]|rb[9]|rb[10]|rb[11]){ rb[8]=rb[9]=rb[10]=rb[11]=0; if(g_lx_ser){ const char* m="[R288-NOSUSP]"; while(*m)g_lx_ser(*m++); } } }'
d=d[:j]+ins+d[j:]
old='for(int spin=0;spin<8000&&g_lx_pend[fi].used;spin++){ if(g_lx_pend[fi].execd&&g_lx_pend[fi].parked)break; if(!lx_run_one())break; }'
new='g_lx_pend[fi].execd=1; for(int spin=0;spin<4000&&g_lx_pend[fi].used;spin++){ if(g_lx_pend[fi].parked)break; if(!lx_run_one())break; } if(g_lx_ser){const char* m="[R288-VFORK]"; while(*m)g_lx_ser(*m++);}'
assert old in d; d=d.replace(old,new,1)
old='for(int ai=0;ai<LX_NTH;ai++)if(g_lx_pend[ai].used&&g_lx_pend[ai].forkstyle&&g_lx_pend[ai].execd&&!g_lx_pend[ai].waitreaped&&(want<=0||g_lx_pend[ai].tid==want)){'
new='for(int ai=0;ai<LX_NTH;ai++)if(g_lx_pend[ai].used&&g_lx_pend[ai].forkstyle&&(g_lx_pend[ai].execd||g_lx_pend[ai].spawn_exec)&&!g_lx_pend[ai].waitreaped&&(want<=0||g_lx_pend[ai].tid==want)){'
assert old in d; d=d.replace(old,new,1)
old='while(rr==-11&&it++<20000){ if(g_lx_clone_cur){ uint64_t _sr=g_lx_ret_rip,_sp=g_lx_guest_rsp,_sf=g_lx_flags,_s0=g_lx_a0,_s1=g_lx_a1,_s2=g_lx_a2,_s3=g_lx_a3,_s4=g_lx_a4,_s5=g_lx_a5,_sn=g_lx_nr; int _si=g_lx_cur_idx; amni_jmpbuf_t* _sc=g_lx_clone_cur; for(int pz=0;pz<LX_NTH;pz++){ if(!lx_run_one())break; }'
new='while(rr==-11&&it++<20000){ if(g_lx_clone_cur&&it>80){ lx_park(); } if(g_lx_clone_cur){ uint64_t _sr=g_lx_ret_rip,_sp=g_lx_guest_rsp,_sf=g_lx_flags,_s0=g_lx_a0,_s1=g_lx_a1,_s2=g_lx_a2,_s3=g_lx_a3,_s4=g_lx_a4,_s5=g_lx_a5,_sn=g_lx_nr; int _si=g_lx_cur_idx; amni_jmpbuf_t* _sc=g_lx_clone_cur; for(int pz=0;pz<LX_NTH;pz++){ if(!lx_run_one())break; }'
assert old in d; d=d.replace(old,new,1)
src.write_text(d,encoding="utf-8")
print("r288 final ok", "R288" in d, "lx_park" in new)
