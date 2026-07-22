#!/usr/bin/env python3
from pathlib import Path
lp=Path("src/kernel/linuxabi.c")
s=lp.read_text(encoding="utf-8",errors="replace")
# Find and replace the userret block we inserted
start=s.find("{ extern int g_wine_test; if(g_wine_test){ int i=g_lx_cur_idx;")
if start<0:
  start=s.find("if(g_wine_test){ int i=g_lx_cur_idx;")
if start<0:
  print("block not found")
  # show preempt area
  i=s.find("g_preempt_safe=1")
  print(repr(s[i-400:i+50]))
  raise SystemExit(1)
# find end - next preempt_safe=1 block after start
end=s.find("{ extern volatile int g_preempt_safe; g_preempt_safe=1; }", start)
if end<0: raise SystemExit("no preempt after")
# include from start of wine_test block - need beginning
# walk back to {
b=start
while b>0 and s[b]!='{': b-=1
# actually start already at {
new=(
"{ extern int g_wine_test; if(g_wine_test){ int i=g_lx_cur_idx;"
" if(i>=0&&i<LX_NTH&&g_lx_pend[i].used&&g_lx_pend[i].forkstyle&&g_lx_pend[i].fk_cr3){"
" uint64_t want=g_lx_pend[i].fk_cr3,cur; __asm__ volatile(\"mov %%cr3,%0\":\"=r\"(cur));"
" if((cur&0x000FFFFFFFFFF000ull)!=(want&0x000FFFFFFFFFF000ull)) __asm__ volatile(\"mov %0,%%cr3\"::\"r\"(want):\"memory\");"
" if(g_lx_pend[i].fk_fsbase)wrmsr(0xC0000100u,g_lx_pend[i].fk_fsbase);"
" }"
" } }"
"{ extern volatile int g_preempt_safe; g_preempt_safe=1; }"
)
s=s[:start]+new+s[end+len("{ extern volatile int g_preempt_safe; g_preempt_safe=1; }"):]
lp.write_text(s,encoding="utf-8")
print("r283b: userret only when cur_idx forkstyle; no self_pid steal")
