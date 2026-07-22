#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/linuxabi.c")
d=p.read_text(encoding="utf-8",errors="replace")
# replace the PE trampoline block with direct NtAllocateVirtualMemory + stub success
# find the PE block start/end
start=d.find("if(g_lx_gsbase&&g_lx_ret_rip>=0x100000000ull)")
if start<0: raise SystemExit("PE block not found")
# find matching end: "__builtin_unreachable(); } }"
end=d.find("__builtin_unreachable(); } }", start)
if end<0: raise SystemExit("PE block end not found")
end=end+len("__builtin_unreachable(); } }")
old=d[start:end]
new=(
"if(g_lx_gsbase&&g_lx_ret_rip>=0x100000000ull){ static int psc=0; extern int g_wine_test; uint64_t nr=g_lx_nr;"
" if(g_wine_test&&g_lx_ser&&psc++<60){ const char* m=\"[R292-PE-SYS nr=\"; while(*m)g_lx_ser(*m++); lxhex(nr); const char* m2=\" rip=\"; while(*m2)g_lx_ser(*m2++); lxhex(g_lx_ret_rip); g_lx_ser(']'); }"
" if(nr==0xbull||nr==0xcull){"
" void** pbase=(void**)(uintptr_t)g_lx_a2; uint64_t* psize=(uint64_t*)(uintptr_t)g_lx_a5;"
" uint64_t at=*(uint64_t*)(uintptr_t)(g_lx_guest_rsp+0x28ull); uint64_t prot=*(uint64_t*)(uintptr_t)(g_lx_guest_rsp+0x30ull);"
" uint64_t want=psize?*psize:0x10000ull; void* hint=pbase?*pbase:0; int fl=0x22; if(at&0x2000ull)fl|=0x10;"
" int64_t rr=-1; if(g_lx_api&&g_lx_api->sys_mmap){ void* r=g_lx_api->sys_mmap(hint,want?want:0x1000ull,3,fl); rr=(int64_t)(intptr_t)r; }"
" if(rr>0||(rr<-4095)){ if(pbase)*pbase=(void*)(uintptr_t)rr; if(psize&&want)*psize=want; g_lx_result=0; }"
" else { g_lx_result=0xC0000017ull; }"
" if(g_wine_test&&g_lx_ser){ const char* m=\"[R292-NTAVM r=\"; while(*m)g_lx_ser(*m++); lxhex((uint64_t)rr); const char* m2=\" st=\"; while(*m2)g_lx_ser(*m2++); lxhex(g_lx_result); g_lx_ser(']'); }"
" } else { g_lx_result=0; }"
" { uint64_t grsp=g_lx_guest_rsp; uint64_t ret=g_lx_ret_rip, flg=g_lx_flags;"
" uint64_t rbx=*(uint64_t*)(uintptr_t)(grsp-136ull), rbp=*(uint64_t*)(uintptr_t)(grsp-144ull), r12=*(uint64_t*)(uintptr_t)(grsp-152ull), r13=*(uint64_t*)(uintptr_t)(grsp-160ull), r14=*(uint64_t*)(uintptr_t)(grsp-168ull), r15=*(uint64_t*)(uintptr_t)(grsp-176ull);"
" g_lx_pe_tr[0]=grsp; g_lx_pe_tr[1]=g_lx_result; g_lx_pe_tr[2]=ret; g_lx_pe_tr[3]=flg; g_lx_pe_tr[4]=rbx; g_lx_pe_tr[5]=rbp; g_lx_pe_tr[6]=r12; g_lx_pe_tr[7]=r13; g_lx_pe_tr[8]=r14; g_lx_pe_tr[9]=r15;"
" __asm__ volatile("
"\"movq g_lx_pe_tr+0(%%rip),%%rsp\\n\\t\""
"\"movq g_lx_pe_tr+8(%%rip),%%rax\\n\\t\""
"\"movq g_lx_pe_tr+32(%%rip),%%rbx\\n\\t\""
"\"movq g_lx_pe_tr+40(%%rip),%%rbp\\n\\t\""
"\"movq g_lx_pe_tr+48(%%rip),%%r12\\n\\t\""
"\"movq g_lx_pe_tr+56(%%rip),%%r13\\n\\t\""
"\"movq g_lx_pe_tr+64(%%rip),%%r14\\n\\t\""
"\"movq g_lx_pe_tr+72(%%rip),%%r15\\n\\t\""
"\"pushq g_lx_pe_tr+24(%%rip)\\n\\t popfq\\n\\t\""
"\"jmpq *g_lx_pe_tr+16(%%rip)\\n\\t\""
":::\"memory\",\"rax\",\"rbx\",\"rcx\",\"rdx\",\"rsi\",\"rdi\",\"r8\",\"r9\",\"r10\",\"r11\",\"r12\",\"r13\",\"r14\",\"r15\"); __builtin_unreachable(); } }"
)
d=d[:start]+new+d[end:]
bal=0
for c in d:
    bal+=1 if c=='{' else (-1 if c=='}' else 0)
assert bal==0, bal
p.write_text(d,encoding="utf-8")
print("r292b ok NTAVM", "R292-NTAVM" in d, "no jmp disp", "jmpq *g_lx_pe_tr+120" not in d)
