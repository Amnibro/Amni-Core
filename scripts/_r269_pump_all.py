#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/linuxabi.c")
s=p.read_text(encoding="utf-8",errors="replace")
old_pump="void amni_linux_pump_threads(void){ static int once=0; if(!once&&g_lx_systrace==1&&g_lx_ser){ once=1; g_lx_ser('Q'); } lx_run_one(); if(g_lx_render_pump)g_lx_render_pump(); }"
new_pump=("void amni_linux_pump_threads(void){ static int once=0; if(!once&&g_lx_systrace==1&&g_lx_ser){ once=1; g_lx_ser('Q'); } "
"for(int n=0;n<LX_NTH;n++){ if(!lx_run_one())break; } if(g_lx_render_pump)g_lx_render_pump(); }")
if old_pump not in s:
 raise SystemExit("pump not found")
s=s.replace(old_pump,new_pump,1)
# RLOOP: more pumps when !clone_cur; after park also full pump pass via pump_threads pattern;
# raise budget; log pend snapshot
old_rloop=("while(rr==-11&&it++<6000){ if(g_lx_clone_cur)lx_park(); else { for(int pz=0;pz<4;pz++)amni_linux_pump_threads(); } "
"rr=g_lx_api->sys_read((int)a0,(void*)(uintptr_t)a1,a2); { extern int g_wine_test; if(g_wine_test&&g_lx_ser&&(it%500)==0){ "
"const char* m=\"[RLOOP it=\"; while(*m)g_lx_ser(*m++); lxhex((uint64_t)it); const char* m2=\" rr=\"; while(*m2)g_lx_ser(*m2++); "
"lxhex((uint64_t)(int64_t)rr); g_lx_ser(']'); } } }")
if old_rloop not in s:
 # try find approximate
 i=s.find("while(rr==-11&&it++<6000)")
 print("rloop at", i)
 print(repr(s[i:i+500]) if i>=0 else "missing")
 raise SystemExit("rloop not found")
new_rloop=("while(rr==-11&&it++<20000){ if(g_lx_clone_cur){ lx_park(); for(int pz=0;pz<LX_NTH;pz++){ if(!lx_run_one())break; } } "
"else { for(int pz=0;pz<8;pz++)amni_linux_pump_threads(); } "
"rr=g_lx_api->sys_read((int)a0,(void*)(uintptr_t)a1,a2); { extern int g_wine_test; if(g_wine_test&&g_lx_ser&&(it%500)==0){ "
"const char* m=\"[RLOOP it=\"; while(*m)g_lx_ser(*m++); lxhex((uint64_t)it); const char* m2=\" rr=\"; while(*m2)g_lx_ser(*m2++); "
"lxhex((uint64_t)(int64_t)rr); int pu=0,pp=0,pf=0; for(int zi=0;zi<LX_NTH;zi++){ if(g_lx_pend[zi].used){pu++; if(g_lx_pend[zi].parked)pp++; if(g_lx_pend[zi].fblocked)pf++; } } "
"const char* m3=\" pend=\"; while(*m3)g_lx_ser(*m3++); lxhex((uint64_t)pu); g_lx_ser('/'); lxhex((uint64_t)pp); g_lx_ser('/'); lxhex((uint64_t)pf); g_lx_ser(']'); } } }")
s=s.replace(old_rloop,new_rloop,1)
# same for write RLOOP-like
old_w=("while(wr==-11&&wit++<6000){ if(g_lx_clone_cur)lx_park(); else { for(int pz=0;pz<4;pz++)amni_linux_pump_threads(); } "
"wr=(g_lx_api&&g_lx_api->sys_write)?(int64_t)g_lx_api->sys_write((int)a0,(const void*)(uintptr_t)a1,a2):(int64_t)a2; }")
if old_w in s:
 new_w=("while(wr==-11&&wit++<20000){ if(g_lx_clone_cur){ lx_park(); for(int pz=0;pz<LX_NTH;pz++){ if(!lx_run_one())break; } } "
 "else { for(int pz=0;pz<8;pz++)amni_linux_pump_threads(); } "
 "wr=(g_lx_api&&g_lx_api->sys_write)?(int64_t)g_lx_api->sys_write((int)a0,(const void*)(uintptr_t)a1,a2):(int64_t)a2; }")
 s=s.replace(old_w,new_w,1)
 print("write loop updated")
else:
 print("write loop skip")
# epoll: before park, pump all others once via full pump_threads when clone_cur
old_ep="if(n!=0)return n; lx_park(); if(to==0)return 0; if(to>0&&++iter>(to>>1)+1)return 0;"
# appears in epoll case with clone_cur branch - may be multiple
cnt=s.count(old_ep)
print("epoll park patterns", cnt)
if cnt>=1:
 new_ep="if(n!=0)return n; for(int pz=0;pz<LX_NTH;pz++){ if(!lx_run_one())break; } lx_park(); if(to==0)return 0; if(to>0&&++iter>(to>>1)+1)return 0;"
 s=s.replace(old_ep,new_ep)
 print("epoll updated", s.count(new_ep))
# also the !clone_cur epoll path already pumps x8 - boost to full rounds
old_ep2="if(n!=0)return n; for(int pz=0;pz<8;pz++)amni_linux_pump_threads(); if(to==0)return 0;"
if old_ep2 in s:
 s=s.replace(old_ep2,"if(n!=0)return n; for(int pz=0;pz<4;pz++)amni_linux_pump_threads(); if(to==0)return 0;",1)
 print("epoll noclone updated (pump_threads now multi)")
p.write_text(s,encoding="utf-8",newline="\n")
print("brace", s.count("{")-s.count("}"))
print("pump_all", "for(int n=0;n<LX_NTH;n++)" in s)
print("rloop 20000", "it++<20000" in s)
print("pend log", "pend=" in s and "fblocked" in s)
