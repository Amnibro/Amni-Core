from pathlib import Path
p=Path("src/kernel/linuxabi.c")
s=p.read_text(encoding="utf-8",errors="replace")
if "fk_cr3){ uint64_t want=g_lx_pend" not in s:
    old="void amni_linux_syscall0(void){\n    { extern volatile int g_preempt_safe; g_preempt_safe=0; }"
    if old not in s:
        i=s.find("void amni_linux_syscall0")
        print(repr(s[i:i+200]))
        raise SystemExit("syscall0 pattern miss")
    ins=("void amni_linux_syscall0(void){\n"
         "    { extern volatile int g_preempt_safe; g_preempt_safe=0; }\n"
         "    { if(g_lx_cur_idx>=0&&g_lx_cur_idx<LX_NTH&&g_lx_pend[g_lx_cur_idx].used&&g_lx_pend[g_lx_cur_idx].forkstyle&&g_lx_pend[g_lx_cur_idx].fk_cr3){"
         "uint64_t want=g_lx_pend[g_lx_cur_idx].fk_cr3;uint64_t cur;__asm__ volatile(\"mov %%cr3,%0\":\"=r\"(cur));"
         "if((cur&0x000FFFFFFFFFF000ull)!=(want&0x000FFFFFFFFFF000ull))__asm__ volatile(\"mov %0,%%cr3\"::\"r\"(want):\"memory\");} }")
    s=s.replace(old,ins,1)
    print("CR3 force added")
else:
    print("CR3 force already present")
# Remove RPL-RS0 if present from failed attempt; keep FILL but also log CR3
if "RPL-RS0" in s:
    s=s.replace("*(unsigned*)(void*)((char*)(uintptr_t)a1+4)=0; { unsigned* c1=(unsigned*)(void*)((char*)rd-4); unsigned* c2=(unsigned*)(void*)((char*)rd-8); *c1=2; *c2=2; } const char* mz=\"[RPL-RS0]\"; while(*mz)g_lx_ser(*mz++); ","")
    print("removed RS0 hack")
# Add CR3 log on FILL
if "RPL-CR3" not in s:
    old='const char* mf="[RPL-FILL rd="; while(*mf)g_lx_ser(*mf++); lxhex((uint64_t)(uintptr_t)rd); g_lx_ser(\']\'); }'
    if old in s:
        new=('const char* mf="[RPL-FILL rd="; while(*mf)g_lx_ser(*mf++); lxhex((uint64_t)(uintptr_t)rd); '
             'uint64_t _c3; __asm__ volatile("mov %%cr3,%0":"=r"(_c3)); '
             'const char* mc=" cr3="; while(*mc)g_lx_ser(*mc++); lxhex(_c3&0x000FFFFFFFFFF000ull); '
             'const char* mi=" idx="; while(*mi)g_lx_ser(*mi++); lxhex((uint64_t)(int64_t)g_lx_cur_idx); '
             'g_lx_ser(\']\'); }')
        s=s.replace(old,new,1)
        print("CR3 log on FILL")
p.write_text(s,encoding="utf-8")
print("done")
