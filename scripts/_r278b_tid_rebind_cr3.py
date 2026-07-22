#!/usr/bin/env python3
from pathlib import Path
lp=Path("src/kernel/linuxabi.c")
s=lp.read_text(encoding="utf-8",errors="replace")
old=(
"void amni_linux_syscall0(void){\n"
"    { extern volatile int g_preempt_safe; g_preempt_safe=0; }\n"
"    { if(g_lx_cur_idx>=0&&g_lx_cur_idx<LX_NTH&&g_lx_pend[g_lx_cur_idx].used&&g_lx_pend[g_lx_cur_idx].forkstyle&&g_lx_pend[g_lx_cur_idx].fk_cr3){uint64_t want=g_lx_pend[g_lx_cur_idx].fk_cr3;uint64_t cur;__asm__ volatile(\"mov %%cr3,%0\":\"=r\"(cur));if((cur&0x000FFFFFFFFFF000ull)!=(want&0x000FFFFFFFFFF000ull))__asm__ volatile(\"mov %0,%%cr3\"::\"r\"(want):\"memory\");} }"
)
if old not in s:
 i=s.find("void amni_linux_syscall0(void){")
 print(repr(s[i:i+350]) if i>=0 else "no")
 raise SystemExit(1)
new=(
"void amni_linux_syscall0(void){\n"
"    { extern volatile int g_preempt_safe; g_preempt_safe=0; }\n"
"    { extern int g_wine_test; if(g_wine_test){"
" if(g_lx_cur_idx<0||g_lx_cur_idx>=LX_NTH||!g_lx_pend[g_lx_cur_idx].used){"
" int sp=g_lx_self_pid; for(int zi=0;zi<LX_NTH;zi++){ if(g_lx_pend[zi].used&&g_lx_pend[zi].forkstyle&&(int)g_lx_pend[zi].tid==sp){ g_lx_cur_idx=zi; break; } }"
" if(g_lx_cur_idx<0){ uint64_t _c; __asm__ volatile(\"mov %%cr3,%0\":\"=r\"(_c)); _c&=0x000FFFFFFFFFF000ull;"
" for(int zi=0;zi<LX_NTH;zi++){ if(g_lx_pend[zi].used&&g_lx_pend[zi].forkstyle&&(g_lx_pend[zi].fk_cr3&0x000FFFFFFFFFF000ull)==_c){ g_lx_cur_idx=zi; break; } } }"
" }"
" if(g_lx_cur_idx>=0&&g_lx_cur_idx<LX_NTH&&g_lx_pend[g_lx_cur_idx].used&&g_lx_pend[g_lx_cur_idx].forkstyle&&g_lx_pend[g_lx_cur_idx].fk_cr3){"
" uint64_t want=g_lx_pend[g_lx_cur_idx].fk_cr3; uint64_t cur; __asm__ volatile(\"mov %%cr3,%0\":\"=r\"(cur));"
" if((cur&0x000FFFFFFFFFF000ull)!=(want&0x000FFFFFFFFFF000ull)) __asm__ volatile(\"mov %0,%%cr3\"::\"r\"(want):\"memory\");"
" }"
" } }"
)
s=s.replace(old,new,1)
lp.write_text(s,encoding="utf-8")
print("r278b: tid/self_pid rebind + CR3 force on every wine syscall")
