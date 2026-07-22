#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/linuxabi.c")
d=p.read_text(encoding="utf-8",errors="replace")
idx=d.find("g_lx_result=0xC0000002ull")
assert idx>0
start=d.rfind("} else {", 0, idx)
end=d.find(" { uint64_t grsp=g_lx_guest_rsp", idx)
assert start>0 and end>start
old=d[start:end]
print("OLD bal", sum(1 if c=="{" else -1 if c=="}" else 0 for c in old))
print("OLD", repr(old[:100]), "...", repr(old[-60:]))
new=(
"} else {"
" uint64_t disp=*(uint64_t*)(uintptr_t)0x7ffe1000ull;"
" if(disp>=0x10000ull){"
" if(g_wine_test&&g_lx_ser&&psc<=100){ const char* m=\"[R294-DISP nr=\"; while(*m)g_lx_ser(*m++); lxhex(nr); g_lx_ser(']'); }"
" uint64_t grsp2=g_lx_guest_rsp; uint64_t nsp=grsp2-8ull; *(uint64_t*)(uintptr_t)nsp=g_lx_ret_rip;"
" g_lx_pe_tr[0]=nsp; g_lx_pe_tr[1]=g_lx_nr; g_lx_pe_tr[2]=g_lx_a3; g_lx_pe_tr[3]=g_lx_a2; g_lx_pe_tr[4]=g_lx_a4; g_lx_pe_tr[5]=g_lx_a5;"
" g_lx_pe_tr[6]=g_lx_a0; g_lx_pe_tr[7]=g_lx_a1;"
" g_lx_pe_tr[8]=*(uint64_t*)(uintptr_t)(grsp2-136ull); g_lx_pe_tr[9]=*(uint64_t*)(uintptr_t)(grsp2-144ull);"
" g_lx_pe_tr[10]=*(uint64_t*)(uintptr_t)(grsp2-152ull); g_lx_pe_tr[11]=*(uint64_t*)(uintptr_t)(grsp2-160ull);"
" g_lx_pe_tr[12]=*(uint64_t*)(uintptr_t)(grsp2-168ull); g_lx_pe_tr[13]=*(uint64_t*)(uintptr_t)(grsp2-176ull);"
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
" } else { g_lx_result=0xC0000002ull; if(g_wine_test&&g_lx_ser){ const char* m=\"[R294-NODISP]\"; while(*m)g_lx_ser(*m++); } }"
" }"
)
print("NEW bal", sum(1 if c=="{" else -1 if c=="}" else 0 for c in new))
# delta: old bal + (new bal - old bal) applied to file
d2=d[:start]+new+d[end:]
bal=sum(1 if c=="{" else -1 if c=="}" else 0 for c in d2)
print("file bal", bal)
if bal!=0:
    # try without leading } on new - maybe start already has context
    # start points at "} else {" of the UNK - the leading } closes prior if
    # If old bal is 0, new bal should be 0
    print("OLD full", old)
    raise SystemExit("still bad")
# remove OpenFile exclusive NOT_FOUND if any
d2=d2.replace("} else if(nr==0x63ull){ g_lx_result=0xC0000034ull; }","",1)
# if 63 still in combined list with 9b
d2=d2.replace("||nr==0x63ull","")
bal=sum(1 if c=="{" else -1 if c=="}" else 0 for c in d2)
assert bal==0, bal
p.write_text(d2,encoding="utf-8")
print("written R294-DISP", "R294-DISP" in d2)
