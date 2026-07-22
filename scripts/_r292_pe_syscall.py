#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/linuxabi.c")
d=p.read_text(encoding="utf-8",errors="replace")
# undo failed partial if present
if "R292-PE-SYS" in d:
    # restore from backup
    d=Path("backups/linuxabi.c.v292.bak").read_text(encoding="utf-8",errors="replace")
    print("restored from v292.bak")
old_gs='else if(a0==0x1001ull){ g_lx_gsbase=a1; g_lx_setgs=1; { extern int g_wine_test; if(g_wine_test&&g_lx_ser){ const char* m="[R291-SET-GS teb="; while(*m)g_lx_ser(*m++); lxhex(a1); if(a1>=0x1000ull){ uint64_t self=*(uint64_t*)(uintptr_t)(a1+0x30ull); uint64_t peb=*(uint64_t*)(uintptr_t)(a1+0x60ull); const char* m2=" self="; while(*m2)g_lx_ser(*m2++); lxhex(self); const char* m3=" peb="; while(*m3)g_lx_ser(*m3++); lxhex(peb); if(peb>=0x1000ull){ uint64_t ph=*(uint64_t*)(uintptr_t)(peb+0x30ull); const char* m4=" heap="; while(*m4)g_lx_ser(*m4++); lxhex(ph);} } g_lx_ser(\']\'); } } return 0; }'
new_gs='else if(a0==0x1001ull){ g_lx_gsbase=a1; g_lx_setgs=1; { extern int g_wine_test; if(g_wine_test&&g_lx_ser){ const char* m="[R291-SET-GS teb="; while(*m)g_lx_ser(*m++); lxhex(a1); if(a1>=0x1000ull){ uint64_t self=*(uint64_t*)(uintptr_t)(a1+0x30ull); uint64_t peb=*(uint64_t*)(uintptr_t)(a1+0x60ull); const char* m2=" self="; while(*m2)g_lx_ser(*m2++); lxhex(self); const char* m3=" peb="; while(*m3)g_lx_ser(*m3++); lxhex(peb); if(peb>=0x1000ull){ uint64_t ph=*(uint64_t*)(uintptr_t)(peb+0x30ull); const char* m4=" heap="; while(*m4)g_lx_ser(*m4++); lxhex(ph);} } uint64_t dptr=*(uint64_t*)(uintptr_t)0x7ffe1000ull; uint8_t fl=*(volatile uint8_t*)(uintptr_t)0x7ffe0308ull; const char* m5=" disp="; while(*m5)g_lx_ser(*m5++); lxhex(dptr); const char* m6=" fl="; while(*m6)g_lx_ser(*m6++); lxhex((uint64_t)fl); g_lx_ser(\']\'); } } return 0; }'
if old_gs not in d:
    raise SystemExit("SET_GS block mismatch")
d=d.replace(old_gs,new_gs,1)
# add static trampoline slot near globals
gmark="static uint64_t g_lx_gsbase; static int g_lx_setgs;"
if "g_lx_pe_tr" not in d:
    d=d.replace(gmark, gmark+" static uint64_t g_lx_pe_tr[16];",1)
old0="void amni_linux_syscall0(void){\n    { extern volatile int g_preempt_safe; g_preempt_safe=0; }"
# if already patched from failed attempt, skip
if "R292-PE-SYS" in d and "g_lx_pe_tr" in d[d.find("amni_linux_syscall0"):d.find("amni_linux_syscall0")+800]:
    print("already has tramp")
else:
    new0=(
"void amni_linux_syscall0(void){\n"
"    { extern volatile int g_preempt_safe; g_preempt_safe=0; }\n"
"    if(g_lx_gsbase&&g_lx_ret_rip>=0x100000000ull){ uint64_t disp=*(uint64_t*)(uintptr_t)0x7ffe1000ull; if(disp>=0x10000ull){ static int psc=0; extern int g_wine_test; if(g_wine_test&&g_lx_ser&&psc++<40){ const char* m=\"[R292-PE-SYS nr=\"; while(*m)g_lx_ser(*m++); lxhex(g_lx_nr); const char* m2=\" rip=\"; while(*m2)g_lx_ser(*m2++); lxhex(g_lx_ret_rip); const char* m3=\" disp=\"; while(*m3)g_lx_ser(*m3++); lxhex(disp); g_lx_ser(']'); }"
" uint64_t grsp=g_lx_guest_rsp; uint64_t nsp=grsp-8ull; *(uint64_t*)(uintptr_t)nsp=g_lx_ret_rip;"
" g_lx_pe_tr[0]=nsp; g_lx_pe_tr[1]=g_lx_nr; g_lx_pe_tr[2]=g_lx_a3; g_lx_pe_tr[3]=g_lx_a2; g_lx_pe_tr[4]=g_lx_a4; g_lx_pe_tr[5]=g_lx_a5; g_lx_pe_tr[6]=g_lx_a0; g_lx_pe_tr[7]=g_lx_a1; g_lx_pe_tr[8]=*(uint64_t*)(uintptr_t)(grsp-136ull); g_lx_pe_tr[9]=*(uint64_t*)(uintptr_t)(grsp-144ull); g_lx_pe_tr[10]=*(uint64_t*)(uintptr_t)(grsp-152ull); g_lx_pe_tr[11]=*(uint64_t*)(uintptr_t)(grsp-160ull); g_lx_pe_tr[12]=*(uint64_t*)(uintptr_t)(grsp-168ull); g_lx_pe_tr[13]=*(uint64_t*)(uintptr_t)(grsp-176ull); g_lx_pe_tr[14]=g_lx_flags; g_lx_pe_tr[15]=disp;"
" __asm__ volatile("
"\"movq g_lx_pe_tr+0(%%rip),%%rsp\\n\\t\""
"\"movq g_lx_pe_tr+8(%%rip),%%rax\\n\\t\""
"\"movq g_lx_pe_tr+16(%%rip),%%r10\\n\\t\""
"\"movq g_lx_pe_tr+24(%%rip),%%rdx\\n\\t\""
"\"movq g_lx_pe_tr+32(%%rip),%%r8\\n\\t\""
"\"movq g_lx_pe_tr+40(%%rip),%%r9\\n\\t\""
"\"movq g_lx_pe_tr+48(%%rip),%%rdi\\n\\t\""
"\"movq g_lx_pe_tr+56(%%rip),%%rsi\\n\\t\""
"\"movq g_lx_pe_tr+64(%%rip),%%rbx\\n\\t\""
"\"movq g_lx_pe_tr+72(%%rip),%%rbp\\n\\t\""
"\"movq g_lx_pe_tr+80(%%rip),%%r12\\n\\t\""
"\"movq g_lx_pe_tr+88(%%rip),%%r13\\n\\t\""
"\"movq g_lx_pe_tr+96(%%rip),%%r14\\n\\t\""
"\"movq g_lx_pe_tr+104(%%rip),%%r15\\n\\t\""
"\"pushq g_lx_pe_tr+112(%%rip)\\n\\t popfq\\n\\t\""
"\"jmpq *g_lx_pe_tr+120(%%rip)\\n\\t\""
":::\"memory\",\"rax\",\"rbx\",\"rcx\",\"rdx\",\"rsi\",\"rdi\",\"r8\",\"r9\",\"r10\",\"r11\",\"r12\",\"r13\",\"r14\",\"r15\"); __builtin_unreachable(); } }"
    )
    if old0 not in d:
        raise SystemExit("syscall0 head missing")
    d=d.replace(old0,new0,1)
bal=0
for c in d:
    bal+=1 if c=='{' else (-1 if c=='}' else 0)
assert bal==0, bal
p.write_text(d,encoding="utf-8")
print("r292 ok", "R292-PE-SYS" in d, "pe_tr", "g_lx_pe_tr" in d)
