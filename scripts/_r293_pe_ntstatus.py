#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/linuxabi.c")
d=p.read_text(encoding="utf-8",errors="replace")
assert "R293-PE" not in d
start=d.find("if(g_lx_gsbase&&g_lx_ret_rip>=0x100000000ull)")
if start<0: raise SystemExit("PE block missing")
end=d.find("__builtin_unreachable(); } }", start)
if end<0: raise SystemExit("PE end missing")
end=end+len("__builtin_unreachable(); } }")
# Smarter PE NT syscall surface:
# - real NtAllocateVirtualMemory / FreeVirtualMemory (munmap best-effort)
# - Close/QueueApc/AssignJob -> SUCCESS
# - Open/Query/Create key/file/volume/token/sysinfo -> safe error NTSTATUS (no empty success buffers)
# - AccessCheck -> SUCCESS with *AccessStatus=1 if pointer plausible
new=(
"if(g_lx_gsbase&&g_lx_ret_rip>=0x100000000ull){ static int psc=0; extern int g_wine_test; uint64_t nr=g_lx_nr;"
" if(g_wine_test&&g_lx_ser&&psc++<80){ const char* m=\"[R293-PE nr=\"; while(*m)g_lx_ser(*m++); lxhex(nr); const char* m2=\" rip=\"; while(*m2)g_lx_ser(*m2++); lxhex(g_lx_ret_rip); g_lx_ser(']'); }"
" g_lx_result=0;"
" if(nr==0xbull||nr==0xcull){"
" void** pbase=(void**)(uintptr_t)g_lx_a2; uint64_t* psize=(uint64_t*)(uintptr_t)g_lx_a5;"
" uint64_t at=0,prot=0; if(g_lx_guest_rsp){ at=*(uint64_t*)(uintptr_t)(g_lx_guest_rsp+0x28ull); prot=*(uint64_t*)(uintptr_t)(g_lx_guest_rsp+0x30ull); }"
" uint64_t want=psize?*psize:0x10000ull; void* hint=pbase?*pbase:0; int fl=0x22; if(at&0x2000ull)fl|=0x10;"
" int pr=3; if((prot&0x20ull)||(prot&0x40ull))pr=7; else if(prot&0x02ull)pr=1;"
" int64_t rr=-1; if(g_lx_api&&g_lx_api->sys_mmap){ void* r=g_lx_api->sys_mmap(hint,want?want:0x1000ull,pr,fl); rr=(int64_t)(intptr_t)r; }"
" if(rr>0||(uint64_t)rr>0x1000ull){ if(pbase)*pbase=(void*)(uintptr_t)rr; if(psize&&want)*psize=want; g_lx_result=0; }"
" else g_lx_result=0xC0000017ull;"
" if(g_wine_test&&g_lx_ser){ const char* m=\"[R293-NTAVM r=\"; while(*m)g_lx_ser(*m++); lxhex((uint64_t)rr); const char* m2=\" st=\"; while(*m2)g_lx_ser(*m2++); lxhex(g_lx_result); g_lx_ser(']'); }"
" } else if(nr==0x48ull){"
" void** pbase=(void**)(uintptr_t)g_lx_a2; uint64_t* psize=(uint64_t*)(uintptr_t)g_lx_a4; void* base=pbase?*pbase:0; uint64_t sz=psize?*psize:0;"
" if(base&&(uint64_t)(uintptr_t)base>0x1000ull&&g_lx_api&&g_lx_api->sys_munmap){ g_lx_api->sys_munmap(base,sz?sz:0x1000ull); if(pbase)*pbase=0; if(psize)*psize=0; }"
" g_lx_result=0;"
" } else if(nr==0x15ull||nr==0x9eull||nr==0xeull){ g_lx_result=0;"
" } else if(nr==0x1ull){"
" uint32_t* as=(uint32_t*)(uintptr_t)g_lx_a4; if(as&&(uint64_t)(uintptr_t)as>0x1000ull) *as=1u; g_lx_result=0;"
" } else if(nr==0x66ull||nr==0x22ull||nr==0x63ull){ g_lx_result=0xC0000034ull;"
" } else if(nr==0x9bull||nr==0x9dull){ g_lx_result=0xC0000034ull;"
" } else if(nr==0x96ull){"
" uint32_t cls=(uint32_t)g_lx_a3; uint8_t* buf=(uint8_t*)(uintptr_t)g_lx_a2; uint32_t len=(uint32_t)g_lx_a4; uint32_t* retlen=(uint32_t*)(uintptr_t)g_lx_a5;"
" if(cls==0u&&buf&&len>=64u){ for(uint32_t i=0;i<64;i++)buf[i]=0; *(uint32_t*)(void*)buf=1; *(uint32_t*)(void*)(buf+4)=1; *(uint64_t*)(void*)(buf+8)=0x1000ull; *(uint64_t*)(void*)(buf+16)=0x7fffffe00000ull; *(uint32_t*)(void*)(buf+32)=0x1000u; *(uint32_t*)(void*)(buf+36)=64*1024u; if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=64; g_lx_result=0; if(g_wine_test&&g_lx_ser){ const char* m=\"[R293-SYSINFO]\"; while(*m)g_lx_ser(*m++); } }"
" else g_lx_result=0xC0000003ull;"
" } else if(nr==0x87ull){ g_lx_result=0xC0000003ull;"
" } else { g_lx_result=0xC0000002ull; if(g_wine_test&&g_lx_ser&&psc<=80){ const char* m=\"[R293-PE-UNK nr=\"; while(*m)g_lx_ser(*m++); lxhex(nr); g_lx_ser(']'); } }"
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
print("r293 ok", "R293-PE" in d, "R293-NTAVM" in d, "C0000034" in d)
