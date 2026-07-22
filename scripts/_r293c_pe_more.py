#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/linuxabi.c")
d=p.read_text(encoding="utf-8",errors="replace")
assert "R293-NTAVM" in d
# Replace the PE block's alloc + unknown handling with improved logic
# Find from if(nr==0xbull through else UNK
start=d.find("if(nr==0xbull||nr==0xcull){")
if start<0: raise SystemExit("alloc block missing")
# end just before the return trampoline " { uint64_t grsp=g_lx_guest_rsp"
end=d.find(" { uint64_t grsp=g_lx_guest_rsp", start)
if end<0: raise SystemExit("ret tramp missing")
new=(
"if(nr==0xbull||nr==0xcull){"
" void** pbase=(void**)(uintptr_t)g_lx_a2; uint64_t* psize=(uint64_t*)(uintptr_t)g_lx_a5;"
" uint64_t at=0,prot=0; if(g_lx_guest_rsp){ at=*(uint64_t*)(uintptr_t)(g_lx_guest_rsp+0x28ull); prot=*(uint64_t*)(uintptr_t)(g_lx_guest_rsp+0x30ull); }"
" uint64_t want=psize?*psize:0x10000ull; void* hint=pbase?*pbase:0;"
" if(want==0||want>0x10000000ull){ g_lx_result=0xC00000F0ull; }"
" else if((at&0x1000ull)&&!(at&0x2000ull)&&hint&&(uint64_t)(uintptr_t)hint>=0x10000ull){"
" g_lx_result=0; if(psize)*psize=want;"
" if(g_wine_test&&g_lx_ser){ const char* m=\"[R293-COMMIT va=\"; while(*m)g_lx_ser(*m++); lxhex((uint64_t)(uintptr_t)hint); g_lx_ser(']'); }"
" } else {"
" int fl=0x22; if((at&0x2000ull)&&hint)fl|=0x10;"
" int pr=3; if((prot&0x20ull)||(prot&0x40ull))pr=7; else if(prot&0x02ull)pr=1;"
" int64_t rr=-1; if(g_lx_api&&g_lx_api->sys_mmap){ void* r=g_lx_api->sys_mmap(hint,want?want:0x1000ull,pr,fl); rr=(int64_t)(intptr_t)r;"
" if(rr<0x1000ll&&hint&&(fl&0x10)){ r=g_lx_api->sys_mmap(0,want?want:0x1000ull,pr,0x22); rr=(int64_t)(intptr_t)r; } }"
" if(rr>=0x1000ll){ if(pbase)*pbase=(void*)(uintptr_t)rr; if(psize)*psize=want; g_lx_result=0; } else g_lx_result=0xC0000017ull;"
" if(g_wine_test&&g_lx_ser){ const char* m=\"[R293-NTAVM r=\"; while(*m)g_lx_ser(*m++); lxhex((uint64_t)rr); const char* m2=\" want=\"; while(*m2)g_lx_ser(*m2++); lxhex(want); const char* m3=\" st=\"; while(*m3)g_lx_ser(*m3++); lxhex(g_lx_result); g_lx_ser(']'); }"
" }"
" } else if(nr==0x48ull){"
" void** pbase=(void**)(uintptr_t)g_lx_a2; uint64_t* psize=(uint64_t*)(uintptr_t)g_lx_a4; void* base=pbase?*pbase:0; uint64_t sz=psize?*psize:0;"
" if(base&&(uint64_t)(uintptr_t)base>0x1000ull&&g_lx_api&&g_lx_api->sys_munmap){ g_lx_api->sys_munmap(base,sz?sz:0x1000ull); if(pbase)*pbase=0; if(psize)*psize=0; }"
" g_lx_result=0;"
" } else if(nr==0x15ull||nr==0x9eull||nr==0xeull){ g_lx_result=0;"
" } else if(nr==0x1ull){"
" uint32_t* as=(uint32_t*)(uintptr_t)g_lx_a4; if(as&&(uint64_t)(uintptr_t)as>0x1000ull) *as=1u; g_lx_result=0;"
" } else if(nr==0x66ull||nr==0x22ull||nr==0x63ull||nr==0x9bull||nr==0x9dull){ g_lx_result=0xC0000034ull;"
" } else if(nr==0x96ull){"
" uint32_t cls=(uint32_t)g_lx_a3; uint8_t* buf=(uint8_t*)(uintptr_t)g_lx_a2; uint32_t len=(uint32_t)g_lx_a4; uint32_t* retlen=(uint32_t*)(uintptr_t)g_lx_a5;"
" if(cls==0u&&buf&&len>=64u){ for(uint32_t i=0;i<64;i++)buf[i]=0; *(uint32_t*)(void*)buf=1; *(uint32_t*)(void*)(buf+4)=1; *(uint64_t*)(void*)(buf+8)=0x1000ull; *(uint64_t*)(void*)(buf+16)=0x7fffffe00000ull; *(uint32_t*)(void*)(buf+32)=0x1000u; *(uint32_t*)(void*)(buf+36)=64*1024u; if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=64; g_lx_result=0; if(g_wine_test&&g_lx_ser){ const char* m=\"[R293-SYSINFO]\"; while(*m)g_lx_ser(*m++); } }"
" else g_lx_result=0xC0000003ull;"
" } else if(nr==0x85ull){"
" uint32_t cls=(uint32_t)g_lx_a3; uint8_t* buf=(uint8_t*)(uintptr_t)g_lx_a2; uint32_t len=(uint32_t)g_lx_a4; uint32_t* retlen=(uint32_t*)(uintptr_t)g_lx_a5;"
" if(cls==0u&&buf&&len>=48u){ for(uint32_t i=0;i<48;i++)buf[i]=0; *(uint64_t*)(void*)(buf+8)=0x1f0000ull; *(uint64_t*)(void*)(buf+32)=5ull; if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=48; g_lx_result=0; if(g_wine_test&&g_lx_ser){ const char* m=\"[R293-QIP]\"; while(*m)g_lx_ser(*m++); } }"
" else g_lx_result=0xC0000003ull;"
" } else if(nr==0x9cull){"
" uint64_t base=g_lx_a2; uint32_t cls=(uint32_t)g_lx_a4; uint8_t* buf=(uint8_t*)(uintptr_t)g_lx_a5; uint32_t len=g_lx_guest_rsp?*(uint32_t*)(uintptr_t)(g_lx_guest_rsp+0x28ull):0;"
" if(cls==0u&&buf&&len>=48u){ for(uint32_t i=0;i<48;i++)buf[i]=0; *(uint64_t*)(void*)buf=base&~0xfffull; *(uint64_t*)(void*)(buf+8)=0x1000ull; *(uint32_t*)(void*)(buf+16)=0x1000u; *(uint32_t*)(void*)(buf+20)=0x02u; g_lx_result=0; if(g_wine_test&&g_lx_ser){ const char* m=\"[R293-QVM]\"; while(*m)g_lx_ser(*m++); } }"
" else g_lx_result=0xC0000003ull;"
" } else if(nr==0xa0ull){"
" g_lx_result=0; if(g_wine_test&&g_lx_ser){ static int re=0; if(re++<8){ const char* m=\"[R293-RAISE]\"; while(*m)g_lx_ser(*m++); } }"
" } else if(nr==0xd8ull){"
" g_lx_exited=1; g_lx_code=(int)g_lx_a2; g_lx_result=0; if(g_lx_ser){ const char* m=\"[R293-TERM]\"; while(*m)g_lx_ser(*m++); }"
" } else if(nr==0x87ull){ g_lx_result=0xC0000003ull;"
" } else { g_lx_result=0xC0000002ull; if(g_wine_test&&g_lx_ser&&psc<=80){ const char* m=\"[R293-PE-UNK nr=\"; while(*m)g_lx_ser(*m++); lxhex(nr); g_lx_ser(']'); } }"
)
d=d[:start]+new+d[end:]
bal=0
for c in d:
    bal+=1 if c=='{' else (-1 if c=='}' else 0)
assert bal==0, bal
p.write_text(d,encoding="utf-8")
print("r293c ok", "R293-COMMIT" in d, "R293-RAISE" in d, "R293-QIP" in d, "R293-QVM" in d)
