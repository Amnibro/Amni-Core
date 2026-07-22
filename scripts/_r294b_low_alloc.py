#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/linuxabi.c")
d=p.read_text(encoding="utf-8",errors="replace")
assert "R294-LOW" not in d
# add low bump global
if "g_lx_pe_low" not in d:
    d=d.replace("static uint64_t g_lx_pe_hnext=0x180ull;","static uint64_t g_lx_pe_hnext=0x180ull; static uint64_t g_lx_pe_low=0x4000000ull;",1)
    if "g_lx_pe_low" not in d:
        d=d.replace("uint64_t g_lx_pe_tr[16];","uint64_t g_lx_pe_tr[16]; static uint64_t g_lx_pe_hnext=0x180ull; static uint64_t g_lx_pe_low=0x4000000ull;",1)
# replace the NTAVM else branch (reserve/mmap path)
old=(
" } else {"
" int fl=0x22; if((at&0x2000ull)&&hint)fl|=0x10;"
" int pr=3; if((prot&0x20ull)||(prot&0x40ull))pr=7; else if(prot&0x02ull)pr=1;"
" int64_t rr=-1; if(g_lx_api&&g_lx_api->sys_mmap){ void* r=g_lx_api->sys_mmap(hint,want?want:0x1000ull,pr,fl); rr=(int64_t)(intptr_t)r;"
" if(rr<0x1000ll&&hint&&(fl&0x10)){ r=g_lx_api->sys_mmap(0,want?want:0x1000ull,pr,0x22); rr=(int64_t)(intptr_t)r; } }"
" if(rr>=0x10000ll){ if(pbase)*pbase=(void*)(uintptr_t)rr; if(psize)*psize=want; g_lx_result=0; } else g_lx_result=0xC0000017ull;"
" if(g_wine_test&&g_lx_ser){ const char* m=\"[R293-NTAVM r=\"; while(*m)g_lx_ser(*m++); lxhex((uint64_t)rr); const char* m2=\" want=\"; while(*m2)g_lx_ser(*m2++); lxhex(want); const char* m3=\" st=\"; while(*m3)g_lx_ser(*m3++); lxhex(g_lx_result); g_lx_ser(']'); }"
" }"
)
new=(
" } else {"
" int fl=0x22; int pr=3; if((prot&0x20ull)||(prot&0x40ull))pr=7; else if(prot&0x02ull)pr=1;"
" int64_t rr=-1; uint64_t minok=0x10000ull;"
" if(hint&&(uint64_t)(uintptr_t)hint<0x110000ull){ fl|=0x10; minok=0x1000ull; }"
" else if((at&0x2000ull)&&hint) fl|=0x10;"
" else if(!hint){ uint64_t tryva=(g_lx_pe_low+0xffffull)&~0xffffull; if(tryva+want<0x70000000ull){ hint=(void*)(uintptr_t)tryva; fl|=0x10; } }"
" if(g_lx_api&&g_lx_api->sys_mmap){ void* r=g_lx_api->sys_mmap(hint,want?want:0x1000ull,pr,fl); rr=(int64_t)(intptr_t)r;"
" if(rr<(int64_t)minok){ r=g_lx_api->sys_mmap(0,want?want:0x1000ull,pr,0x22); rr=(int64_t)(intptr_t)r; } }"
" if(rr>=(int64_t)minok){ if(pbase)*pbase=(void*)(uintptr_t)rr; if(psize)*psize=want; g_lx_result=0;"
" if(!((at&0x2000ull)&&hint)||(uint64_t)(uintptr_t)rr<0x70000000ull){ uint64_t top=(uint64_t)(uintptr_t)rr+want; if(top>g_lx_pe_low&&top<0x70000000ull)g_lx_pe_low=top; }"
" if(g_wine_test&&g_lx_ser){ const char* m=\"[R294-LOW r=\"; while(*m)g_lx_ser(*m++); lxhex((uint64_t)rr); const char* m2=\" want=\"; while(*m2)g_lx_ser(*m2++); lxhex(want); g_lx_ser(']'); }"
" } else { g_lx_result=0xC0000017ull; if(g_wine_test&&g_lx_ser){ const char* m=\"[R294-NOMEM want=\"; while(*m)g_lx_ser(*m++); lxhex(want); const char* m2=\" hint=\"; while(*m2)g_lx_ser(*m2++); lxhex((uint64_t)(uintptr_t)hint); g_lx_ser(']'); } }"
" }"
)
if old not in d:
    # show nearby for debug
    i=d.find("int fl=0x22; if((at&0x2000ull)&&hint)fl|=0x10;")
    print("old not found, near", i)
    print(repr(d[i:i+400]) if i>=0 else "no")
    raise SystemExit(1)
d=d.replace(old,new,1)
bal=0
for c in d:
    bal+=1 if c=='{' else (-1 if c=='}' else 0)
assert bal==0, bal
p.write_text(d,encoding="utf-8")
print("r294b ok LOW", "R294-LOW" in d, "R294-NOMEM" in d, "g_lx_pe_low" in d)
