#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/linuxabi.c")
s=p.read_text(encoding="utf-8",errors="replace")
old_tid="int amni_linux_cur_tid(void){ if(!g_lx_clone_cur)return 1; if(g_lx_cur_idx>=0&&g_lx_cur_idx<LX_NTH&&g_lx_pend[g_lx_cur_idx].used)return (int)g_lx_pend[g_lx_cur_idx].tid; return 1; }"
new_tid="int amni_linux_cur_tid(void){ if(g_lx_cur_idx>=0&&g_lx_cur_idx<LX_NTH&&g_lx_pend[g_lx_cur_idx].used)return (int)g_lx_pend[g_lx_cur_idx].tid; return 1; }"
if old_tid not in s:
 raise SystemExit("cur_tid missing")
s=s.replace(old_tid,new_tid,1)
old_get="case 39: case 111: case 112: case 121: case 124: return 1;"
new_get=("case 39: return (g_lx_cur_idx>=0&&g_lx_cur_idx<LX_NTH&&g_lx_pend[g_lx_cur_idx].used)?(int64_t)g_lx_pend[g_lx_cur_idx].tid:1; "
"case 111: case 112: case 121: case 124: return (g_lx_cur_idx>=0&&g_lx_cur_idx<LX_NTH&&g_lx_pend[g_lx_cur_idx].used)?(int64_t)g_lx_pend[g_lx_cur_idx].tid:1;")
if old_get not in s:
 raise SystemExit("getpid cluster missing")
s=s.replace(old_get,new_get,1)
old_186="case 186: return (g_lx_clone_cur&&g_lx_cur_idx>=0)?(int64_t)g_lx_pend[g_lx_cur_idx].tid:1;"
new_186="case 186: return (g_lx_cur_idx>=0&&g_lx_cur_idx<LX_NTH&&g_lx_pend[g_lx_cur_idx].used)?(int64_t)g_lx_pend[g_lx_cur_idx].tid:1;"
if old_186 not in s:
 raise SystemExit("gettid missing")
s=s.replace(old_186,new_186,1)
# longjmp fallthrough guard on park resume (forkstyle)
old_fr="if(g_lx_pend[idx].parked){ g_lx_pend[idx].parked=0; wrmsr(0xC0000100u,g_lx_pend[idx].fs); amni_longjmp_cr3(&g_lx_pend[idx].ctx,1,g_lx_pend[idx].fk_cr3); } /* round 172:"
new_fr=("if(g_lx_pend[idx].parked){ g_lx_pend[idx].parked=0; wrmsr(0xC0000100u,g_lx_pend[idx].fs); amni_longjmp_cr3(&g_lx_pend[idx].ctx,1,g_lx_pend[idx].fk_cr3); "
"g_lx_pend[idx].parked=1; g_lx_clone_cur=prev; g_lx_clone_ctid=pc; g_lx_clone_clear=pcl; g_lx_cur_idx=pcur; { extern void amni_efi_fdtab_restore(int); amni_efi_fdtab_restore(pfdg); } wrmsr(0xC0000100u,parent_fs); return 0; } /* round 172:")
if old_fr not in s:
 print("forkstyle park guard skip")
else:
 s=s.replace(old_fr,new_fr,1)
 print("forkstyle park fallthrough guarded")
old_nr="if(g_lx_pend[idx].parked){ g_lx_pend[idx].parked=0; wrmsr(0xC0000100u,g_lx_pend[idx].fs); amni_longjmp(&g_lx_pend[idx].ctx,1); }"
new_nr=("if(g_lx_pend[idx].parked){ g_lx_pend[idx].parked=0; wrmsr(0xC0000100u,g_lx_pend[idx].fs); amni_longjmp(&g_lx_pend[idx].ctx,1); "
"g_lx_pend[idx].parked=1; g_lx_clone_cur=prev; g_lx_clone_ctid=pc; g_lx_clone_clear=pcl; g_lx_cur_idx=pcur; { extern void amni_efi_fdtab_restore(int); amni_efi_fdtab_restore(pfdg); } wrmsr(0xC0000100u,parent_fs); return 0; }")
if old_nr not in s:
 print("nonfork park guard skip")
else:
 s=s.replace(old_nr,new_nr,1)
 print("nonfork park fallthrough guarded")
p.write_text(s,encoding="utf-8",newline="\n")
print("brace", s.count("{")-s.count("}"))
print("getpid unique", "case 39: return (g_lx_cur_idx" in s)
print("gettid unique", "case 186: return (g_lx_cur_idx" in s)
print("cur_tid no clone gate", "if(!g_lx_clone_cur)return 1" not in s)
