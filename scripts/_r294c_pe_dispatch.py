#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/linuxabi.c")
d=p.read_text(encoding="utf-8",errors="replace")
assert "R294-DISP" not in d
# Replace the final else UNK and the return trampoline section to:
# - for unimplemented: trampoline to wine dispatcher at 0x7ffe1000
# - keep handled syscalls as-is
# Find else UNK block
old_unk='} else { g_lx_result=0xC0000002ull; if(g_wine_test&&g_lx_ser&&psc<=80){ const char* m="[R293-PE-UNK nr="; while(*m)g_lx_ser(*m++); lxhex(nr); g_lx_ser(\']\'); } }'
if old_unk not in d:
    i=d.find("R293-PE-UNK")
    print(repr(d[i-80:i+120]) if i>=0 else "no unk")
    # try alternate
    i=d.find("else { g_lx_result=0xC0000002ull")
    print("alt", repr(d[i:i+200]) if i>=0 else "none")
    raise SystemExit("unk missing")
# After UNK block comes return trampoline. We'll change UNK to set a flag and jump dispatcher instead of returning stub status.
new_unk=(
"} else {"
" uint64_t disp=*(uint64_t*)(uintptr_t)0x7ffe1000ull;"
" if(disp>=0x10000ull){"
" if(g_wine_test&&g_lx_ser&&psc<=80){ const char* m=\"[R294-DISP nr=\"; while(*m)g_lx_ser(*m++); lxhex(nr); const char* m2=\" d=\"; while(*m2)g_lx_ser(*m2++); lxhex(disp); g_lx_ser(']'); }"
" uint64_t grsp=g_lx_guest_rsp; uint64_t nsp=grsp-8ull; *(uint64_t*)(uintptr_t)nsp=g_lx_ret_rip;"
" g_lx_pe_tr[0]=nsp; g_lx_pe_tr[1]=g_lx_nr; g_lx_pe_tr[2]=g_lx_a3; g_lx_pe_tr[3]=g_lx_a2; g_lx_pe_tr[4]=g_lx_a4; g_lx_pe_tr[5]=g_lx_a5;"
" g_lx_pe_tr[6]=g_lx_a0; g_lx_pe_tr[7]=g_lx_a1;"
" g_lx_pe_tr[8]=*(uint64_t*)(uintptr_t)(grsp-136ull); g_lx_pe_tr[9]=*(uint64_t*)(uintptr_t)(grsp-144ull);"
" g_lx_pe_tr[10]=*(uint64_t*)(uintptr_t)(grsp-152ull); g_lx_pe_tr[11]=*(uint64_t*)(uintptr_t)(grsp-160ull);"
" g_lx_pe_tr[12]=*(uint64_t*)(uintptr_t)(grsp-168ull); g_lx_pe_tr[13]=*(uint64_t*)(uintptr_t)(grsp-176ull);"
" g_lx_pe_tr[14]=g_lx_flags; g_lx_pe_tr[15]=disp;"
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
":::\"memory\",\"rax\",\"rbx\",\"rcx\",\"rdx\",\"rsi\",\"rdi\",\"r8\",\"r9\",\"r10\",\"r11\",\"r12\",\"r13\",\"r14\",\"r15\"); __builtin_unreachable();"
" } else { g_lx_result=0xC0000002ull; if(g_wine_test&&g_lx_ser&&psc<=80){ const char* m=\"[R294-NODISP nr=\"; while(*m)g_lx_ser(*m++); lxhex(nr); g_lx_ser(']'); } }"
" }"
)
d=d.replace(old_unk,new_unk,1)
# Also route OpenFile (0x63) to dispatcher instead of NOT_FOUND - remove 0x63 from NOT_FOUND list
d=d.replace(
"} else if(nr==0x63ull){ g_lx_result=0xC0000034ull; }",
"} else if(nr==0x63ull){ /* fall through via restructure - handled below by forcing unk path */ g_lx_result=0xDEADULL; }",
1)
# Actually 0xDEAD will hit else if chain wrong. Better: remove 63 from early handlers and let it fall to else DISP.
# Find 63 handling
if "nr==0x63ull){ g_lx_result=0xDEADULL" in d:
    # replace dead with jump to disp by using a label pattern - simpler to duplicate disp call
    pass
# Cleaner: change 63 block to set nr handling into else - just delete 63 special case
d=d.replace("} else if(nr==0x63ull){ /* fall through via restructure - handled below by forcing unk path */ g_lx_result=0xDEADULL; }","",1)
bal=0
for c in d:
    bal+=1 if c=='{' else (-1 if c=='}' else 0)
assert bal==0, bal
p.write_text(d,encoding="utf-8")
print("r294c ok DISP", "R294-DISP" in d, "0x63 special", "0x63ull" in d[d.find("g_lx_gsbase&&g_lx_ret_rip"):d.find("g_lx_gsbase&&g_lx_ret_rip")+3000])
