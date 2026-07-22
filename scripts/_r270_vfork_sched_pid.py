#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/linuxabi.c")
s=p.read_text(encoding="utf-8",errors="replace")
# self pid for top-level
if "g_lx_self_pid" not in s:
 old="static int g_lx_cur_idx=-1; static int g_lx_rr=0;"
 new="static int g_lx_cur_idx=-1; static int g_lx_rr=0; static int g_lx_self_pid=1;"
 if old not in s: raise SystemExit("cur_idx decl missing")
 s=s.replace(old,new,1)
 print("self_pid static")
old_tid="int amni_linux_cur_tid(void){ if(g_lx_cur_idx>=0&&g_lx_cur_idx<LX_NTH&&g_lx_pend[g_lx_cur_idx].used)return (int)g_lx_pend[g_lx_cur_idx].tid; return 1; }"
new_tid=("int amni_linux_cur_tid(void){ if(g_lx_cur_idx>=0&&g_lx_cur_idx<LX_NTH&&g_lx_pend[g_lx_cur_idx].used)return (int)g_lx_pend[g_lx_cur_idx].tid; return g_lx_self_pid>0?g_lx_self_pid:1; }\n"
"int amni_linux_bump_self_pid(void){ g_lx_self_pid=(int)(++g_lx_pidctr); if(g_lx_self_pid<=1)g_lx_self_pid=2; return g_lx_self_pid; }")
if old_tid not in s: raise SystemExit("cur_tid missing")
s=s.replace(old_tid,new_tid,1)
# getpid/gettid use self_pid
old_pid="case 39: return (g_lx_cur_idx>=0&&g_lx_cur_idx<LX_NTH&&g_lx_pend[g_lx_cur_idx].used)?(int64_t)g_lx_pend[g_lx_cur_idx].tid:1; case 111: case 112: case 121: case 124: return (g_lx_cur_idx>=0&&g_lx_cur_idx<LX_NTH&&g_lx_pend[g_lx_cur_idx].used)?(int64_t)g_lx_pend[g_lx_cur_idx].tid:1;"
new_pid=("case 39: return (g_lx_cur_idx>=0&&g_lx_cur_idx<LX_NTH&&g_lx_pend[g_lx_cur_idx].used)?(int64_t)g_lx_pend[g_lx_cur_idx].tid:(int64_t)(g_lx_self_pid>0?g_lx_self_pid:1); "
"case 111: case 112: case 121: case 124: return (g_lx_cur_idx>=0&&g_lx_cur_idx<LX_NTH&&g_lx_pend[g_lx_cur_idx].used)?(int64_t)g_lx_pend[g_lx_cur_idx].tid:(int64_t)(g_lx_self_pid>0?g_lx_self_pid:1);")
if old_pid not in s: raise SystemExit("getpid missing")
s=s.replace(old_pid,new_pid,1)
old_186="case 186: return (g_lx_cur_idx>=0&&g_lx_cur_idx<LX_NTH&&g_lx_pend[g_lx_cur_idx].used)?(int64_t)g_lx_pend[g_lx_cur_idx].tid:1;"
new_186="case 186: return (g_lx_cur_idx>=0&&g_lx_cur_idx<LX_NTH&&g_lx_pend[g_lx_cur_idx].used)?(int64_t)g_lx_pend[g_lx_cur_idx].tid:(int64_t)(g_lx_self_pid>0?g_lx_self_pid:1);"
if old_186 not in s: raise SystemExit("gettid missing")
s=s.replace(old_186,new_186,1)
# bump self pid on top-level exec before g_lx_execve
old_ex="if(g_lx_execve&&p){ int r=g_lx_execve(p,av,ev);"
new_ex="if(g_lx_execve&&p){ if(g_lx_cur_idx<0){ g_lx_self_pid=(int)(++g_lx_pidctr); if(g_lx_self_pid<=1)g_lx_self_pid=2; if(g_lx_ser){const char* m=\"[SELF-PID \"; while(*m)g_lx_ser(*m++); lxhex((uint64_t)g_lx_self_pid); g_lx_ser(']');} } int r=g_lx_execve(p,av,ev);"
if old_ex not in s: raise SystemExit("execve call missing")
s=s.replace(old_ex,new_ex,1)
# after VFORK-EXEC create, run child immediately before return to parent
old_vf="int d=--g_lx_vfork_pending; g_lx_ret_rip=g_lx_vf_rip[d]; g_lx_guest_rsp=g_lx_vf_rsp[d]; g_lx_flags=g_lx_vf_flg[d]; return (int64_t)g_lx_vf_cpid[d]; }"
new_vf=("int d=--g_lx_vfork_pending; g_lx_ret_rip=g_lx_vf_rip[d]; g_lx_guest_rsp=g_lx_vf_rsp[d]; g_lx_flags=g_lx_vf_flg[d]; "
"{ int cpid=(int)g_lx_vf_cpid[d]; for(int spin=0;spin<8000&&g_lx_pend[fi].used;spin++){ if(g_lx_pend[fi].execd&&g_lx_pend[fi].parked)break; if(!lx_run_one()){ for(int z=0;z<LX_NTH;z++)if(!g_lx_pend[z].used||g_lx_pend[z].fblocked)continue; if(g_lx_pend[z].parked||!g_lx_pend[z].started){ /* keep trying */ } break; } } "
"if(g_lx_ser){const char* m=\"[VFORK-RUN pid=\"; while(*m)g_lx_ser(*m++); lxhex((uint64_t)cpid); m=\" execd=\"; while(*m)g_lx_ser(*m++); g_lx_ser((char)('0'+(g_lx_pend[fi].execd?1:0))); m=\" parked=\"; while(*m)g_lx_ser(*m++); g_lx_ser((char)('0'+(g_lx_pend[fi].parked?1:0))); g_lx_ser(']');} return (int64_t)cpid; }")
if old_vf not in s: raise SystemExit("vfork return missing")
s=s.replace(old_vf,new_vf,1)
# lx_run_one: prefer !started spawn_exec / forkstyle children
old_sel="for(int k=0;k<LX_NTH;k++){ int j=(g_lx_rr+1+k)%LX_NTH; if(g_lx_pend[j].used&&!g_lx_pend[j].fblocked&&(g_lx_pend[j].parked||!g_lx_pend[j].started)){ i=j; break; } }"
new_sel=("for(int k=0;k<LX_NTH;k++){ int j=(g_lx_rr+1+k)%LX_NTH; if(g_lx_pend[j].used&&!g_lx_pend[j].fblocked&&!g_lx_pend[j].started&&g_lx_pend[j].forkstyle){ i=j; break; } } "
"if(i<0){ for(int k=0;k<LX_NTH;k++){ int j=(g_lx_rr+1+k)%LX_NTH; if(g_lx_pend[j].used&&!g_lx_pend[j].fblocked&&(g_lx_pend[j].parked||!g_lx_pend[j].started)){ i=j; break; } } }")
if old_sel not in s: raise SystemExit("select missing")
s=s.replace(old_sel,new_sel,1)
# need lx_run_one forward decl or ensure VFORK block can call it - lx_run_one is static earlier? 
# VFORK is in case 59, lx_run_one is static later - C requires decl
if "static int lx_run_one(void);" not in s:
 # add forward decl near top after pend structs
 anchor="int amni_linux_cur_tid(void)"
 if anchor not in s: raise SystemExit("anchor for decl")
 s=s.replace(anchor,"static int lx_run_one(void);\n"+anchor,1)
 print("forward decl lx_run_one")
p.write_text(s,encoding="utf-8",newline="\n")
print("brace", s.count("{")-s.count("}"))
print("SELF-PID", "[SELF-PID" in s)
print("VFORK-RUN", "VFORK-RUN" in s)
print("prefer unstarted", "!g_lx_pend[j].started&&g_lx_pend[j].forkstyle" in s)
print("self_pid", "g_lx_self_pid" in s)
