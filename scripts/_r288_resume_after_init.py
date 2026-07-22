#!/usr/bin/env python3
import pathlib
p=pathlib.Path(__file__).resolve().parents[1]/pathlib.Path("src/kernel/linuxabi.c")
d=p.read_text(encoding="utf-8",errors="replace")
o=d
a="static int g_lx_vfork_pending=0;"
b="static int g_lx_vfork_pending=0; static int g_lx_last_ws_req=-1;"
if a not in d: raise SystemExit("vfork_pending static missing")
d=d.replace(a,b,1)
a2='if(a1&&a2>=4){ unsigned rq=*(const unsigned*)(const void*)(uintptr_t)a1; const char* m3=" req="; while(*m3)g_lx_ser(*m3++); lxhex((uint64_t)rq); }'
b2='if(a1&&a2>=4){ unsigned rq=*(const unsigned*)(const void*)(uintptr_t)a1; g_lx_last_ws_req=(int)rq; const char* m3=" req="; while(*m3)g_lx_ser(*m3++); lxhex((uint64_t)rq); }'
if a2 not in d: raise SystemExit("RWW req track missing")
d=d.replace(a2,b2,1)
a3='if(g_wine_test&&rr==0x40&&a0<16&&a1&&rh++<40&&g_lx_ser){ const uint8_t* b=(const uint8_t*)(uintptr_t)a1; const char* m="[RPL-HDR fd="; while(*m)g_lx_ser(*m++); lxhex(a0); g_lx_ser(\' \'); for(int zi=0;zi<8;zi++){ unsigned v=b[zi]; g_lx_ser("0123456789abcdef"[v>>4]); g_lx_ser("0123456789abcdef"[v&15]); } g_lx_ser(\']\'); }'
b3='if(g_wine_test&&rr==0x40&&a0<16&&a1&&rh++<40&&g_lx_ser){ const uint8_t* b=(const uint8_t*)(uintptr_t)a1; const char* m="[RPL-HDR fd="; while(*m)g_lx_ser(*m++); lxhex(a0); g_lx_ser(\' \'); for(int zi=0;zi<8;zi++){ unsigned v=b[zi]; g_lx_ser("0123456789abcdef"[v>>4]); g_lx_ser("0123456789abcdef"[v&15]); } g_lx_ser(\']\'); } if(g_wine_test&&rr==0x40&&a1&&g_lx_last_ws_req==4){ unsigned char* rb=(unsigned char*)(uintptr_t)a1; if(rb[8]|rb[9]|rb[10]|rb[11]){ rb[8]=rb[9]=rb[10]=rb[11]=0; if(g_lx_ser){ const char* m="[R288-NOSUSP]"; while(*m)g_lx_ser(*m++); } } }'
if a3 not in d: raise SystemExit("RPL-HDR site missing")
d=d.replace(a3,b3,1)
a4='for(int spin=0;spin<8000&&g_lx_pend[fi].used;spin++){ if(g_lx_pend[fi].execd&&g_lx_pend[fi].parked)break; if(!lx_run_one())break; }'
b4='g_lx_pend[fi].execd=1; for(int spin=0;spin<16&&g_lx_pend[fi].used;spin++){ if(g_lx_pend[fi].parked)break; if(!lx_run_one())break; } if(g_lx_ser){const char* m="[R288-VFORK]"; while(*m)g_lx_ser(*m++);}'
if a4 not in d: raise SystemExit("VFORK spin missing")
d=d.replace(a4,b4,1)
a5='for(int ai=0;ai<LX_NTH;ai++)if(g_lx_pend[ai].used&&g_lx_pend[ai].forkstyle&&g_lx_pend[ai].execd&&!g_lx_pend[ai].waitreaped&&(want<=0||g_lx_pend[ai].tid==want)){ g_lx_pend[ai].waitreaped=1; void* dst=(void*)(uintptr_t)((nr==247)?a2:a1); if(dst)*(int*)dst=0; if(g_lx_ser){const char* m="[w4execd0 pid="; while(*m)g_lx_ser(*m++); lxhex((uint64_t)g_lx_pend[ai].tid); g_lx_ser(\']\'); } return g_lx_pend[ai].tid; }'
b5='for(int ai=0;ai<LX_NTH;ai++)if(g_lx_pend[ai].used&&g_lx_pend[ai].forkstyle&&(g_lx_pend[ai].execd||g_lx_pend[ai].spawn_exec)&&!g_lx_pend[ai].waitreaped&&(want<=0||g_lx_pend[ai].tid==want)){ g_lx_pend[ai].waitreaped=1; void* dst=(void*)(uintptr_t)((nr==247)?a2:a1); if(dst)*(int*)dst=0; if(g_lx_ser){const char* m="[w4execd0 pid="; while(*m)g_lx_ser(*m++); lxhex((uint64_t)g_lx_pend[ai].tid); g_lx_ser(\']\'); } return g_lx_pend[ai].tid; }'
if a5 not in d: raise SystemExit("w4execd match missing")
d=d.replace(a5,b5,1)
if d==o: raise SystemExit("no changes")
p.write_text(d,encoding="utf-8")
print("r288 patched",p,"delta",len(d)-len(o))
