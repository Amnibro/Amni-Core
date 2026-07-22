#!/usr/bin/env python3
from pathlib import Path
lp=Path("src/kernel/linuxabi.c")
s=lp.read_text(encoding="utf-8",errors="replace")
# At very start of amni_linux_syscall0 after preempt=0, force CR3 from self_pid pend
old="void amni_linux_syscall0(void){\n    { extern volatile int g_preempt_safe; g_preempt_safe=0; }"
if old not in s:
  i=s.find("void amni_linux_syscall0")
  print(repr(s[i:i+200]))
  raise SystemExit(1)
new=(
"void amni_linux_syscall0(void){\n"
"    { extern volatile int g_preempt_safe; g_preempt_safe=0; }\n"
"    { extern int g_wine_test; if(g_wine_test&&g_lx_self_pid>1){ for(int zi=0;zi<LX_NTH;zi++){ if(g_lx_pend[zi].used&&g_lx_pend[zi].forkstyle&&(int)g_lx_pend[zi].tid==g_lx_self_pid&&g_lx_pend[zi].fk_cr3){ g_lx_cur_idx=zi; uint64_t want=g_lx_pend[zi].fk_cr3,cur; __asm__ volatile(\"mov %%cr3,%0\":\"=r\"(cur)); if((cur&0x000FFFFFFFFFF000ull)!=(want&0x000FFFFFFFFFF000ull)) __asm__ volatile(\"mov %0,%%cr3\"::\"r\"(want):\"memory\"); break; } } } }"
)
s=s.replace(old,new,1)
lp.write_text(s,encoding="utf-8")
print("r282d: force CR3 from self_pid at every wine syscall entry")
