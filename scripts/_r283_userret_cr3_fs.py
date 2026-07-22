#!/usr/bin/env python3
from pathlib import Path
lp=Path("src/kernel/linuxabi.c")
s=lp.read_text(encoding="utf-8",errors="replace")
old="{ extern volatile int g_preempt_safe; g_preempt_safe=1; } /* returning to USER code -> preemptible */"
if old not in s:
  i=s.find("g_preempt_safe=1")
  print(repr(s[i-80:i+100]) if i>=0 else "none")
  raise SystemExit(1)
new=(
"{ extern int g_wine_test; if(g_wine_test){"
" int i=g_lx_cur_idx;"
" if(i>=0&&i<LX_NTH&&g_lx_pend[i].used&&g_lx_pend[i].forkstyle&&g_lx_pend[i].fk_cr3){"
" uint64_t want=g_lx_pend[i].fk_cr3,cur; __asm__ volatile(\"mov %%cr3,%0\":\"=r\"(cur));"
" if((cur&0x000FFFFFFFFFF000ull)!=(want&0x000FFFFFFFFFF000ull)) __asm__ volatile(\"mov %0,%%cr3\"::\"r\"(want):\"memory\");"
" if(g_lx_pend[i].fk_fsbase)wrmsr(0xC0000100u,g_lx_pend[i].fk_fsbase);"
" else if(g_lx_pend[i].fs)wrmsr(0xC0000100u,g_lx_pend[i].fs);"
" g_lx_self_pid=(int)g_lx_pend[i].tid;"
" } else if(g_lx_self_pid>1){"
" for(int zi=0;zi<LX_NTH;zi++){ if(g_lx_pend[zi].used&&g_lx_pend[zi].forkstyle&&(int)g_lx_pend[zi].tid==g_lx_self_pid&&g_lx_pend[zi].fk_cr3){"
" uint64_t want=g_lx_pend[zi].fk_cr3,cur; __asm__ volatile(\"mov %%cr3,%0\":\"=r\"(cur));"
" if((cur&0x000FFFFFFFFFF000ull)!=(want&0x000FFFFFFFFFF000ull)) __asm__ volatile(\"mov %0,%%cr3\"::\"r\"(want):\"memory\");"
" if(g_lx_pend[zi].fk_fsbase)wrmsr(0xC0000100u,g_lx_pend[zi].fk_fsbase);"
" g_lx_cur_idx=zi; break; } }"
" }"
" } }"
"{ extern volatile int g_preempt_safe; g_preempt_safe=1; }"
)
s=s.replace(old,new,1)
# Also: when arch_prctl sets fsbase, save to .fs as well for park/resume
# already sets fk_fsbase. Also set .fs for consistency when forkstyle
old2="if(g_lx_cur_idx>=0&&g_lx_cur_idx<LX_NTH)g_lx_pend[g_lx_cur_idx].fk_fsbase=a1;"
if old2 in s:
  s=s.replace(old2,"if(g_lx_cur_idx>=0&&g_lx_cur_idx<LX_NTH){ g_lx_pend[g_lx_cur_idx].fk_fsbase=a1; g_lx_pend[g_lx_cur_idx].fs=a1; }",1)
  print("arch_prctl also saves .fs")
lp.write_text(s,encoding="utf-8")
print("r283: restore CR3+FSBASE before return to userspace")
