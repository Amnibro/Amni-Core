#!/usr/bin/env python3
from pathlib import Path
lp=Path("src/kernel/linuxabi.c")
s=lp.read_text(encoding="utf-8",errors="replace")
old='if(g_wine_test&&g_lx_self_pid>1){ for(int zi=0;zi<LX_NTH;zi++){ if(g_lx_pend[zi].used&&g_lx_pend[zi].forkstyle&&(int)g_lx_pend[zi].tid==g_lx_self_pid&&g_lx_pend[zi].fk_cr3){ g_lx_cur_idx=zi; uint64_t want=g_lx_pend[zi].fk_cr3,cur; __asm__ volatile("mov %%cr3,%0":"=r"(cur)); if((cur&0x000FFFFFFFFFF000ull)!=(want&0x000FFFFFFFFFF000ull)) __asm__ volatile("mov %0,%%cr3"::"r"(want):"memory"); break; } } }'
if old not in s:
  i=s.find("g_lx_self_pid>1")
  print(repr(s[i-50:i+300]) if i>=0 else "missing")
  raise SystemExit(1)
new='if(g_wine_test&&(g_lx_clone_cur||(g_lx_cur_idx>=0&&g_lx_cur_idx<LX_NTH&&g_lx_pend[g_lx_cur_idx].used&&g_lx_pend[g_lx_cur_idx].forkstyle))){ if(g_lx_cur_idx>=0&&g_lx_pend[g_lx_cur_idx].forkstyle)g_lx_self_pid=(int)g_lx_pend[g_lx_cur_idx].tid; for(int zi=0;zi<LX_NTH;zi++){ if(g_lx_pend[zi].used&&g_lx_pend[zi].forkstyle&&(int)g_lx_pend[zi].tid==g_lx_self_pid&&g_lx_pend[zi].fk_cr3){ g_lx_cur_idx=zi; uint64_t want=g_lx_pend[zi].fk_cr3,cur; __asm__ volatile("mov %%cr3,%0":"=r"(cur)); if((cur&0x000FFFFFFFFFF000ull)!=(want&0x000FFFFFFFFFF000ull)) __asm__ volatile("mov %0,%%cr3"::"r"(want):"memory"); break; } } }'
s=s.replace(old,new,1)
lp.write_text(s,encoding="utf-8")
print("r282d refined: CR3 force only when clone_cur or forkstyle idx")
