#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/linuxabi.c")
d=p.read_text(encoding="utf-8",errors="replace")
# 1) Guard PE path: if nr looks like NTSTATUS (high bits), return it as status without DISP
old='if(g_lx_gsbase&&g_lx_ret_rip>=0x100000000ull){ static int psc=0; extern int g_wine_test; uint64_t nr=g_lx_nr;'
new='if(g_lx_gsbase&&g_lx_ret_rip>=0x100000000ull){ static int psc=0; extern int g_wine_test; uint64_t nr=g_lx_nr; if(nr>0x300ull){ g_lx_result=(nr&0xC0000000ull)?nr:0xC000001Cull; goto pe_ret_tramp; }'
if old not in d:
    raise SystemExit("PE head missing")
d=d.replace(old,new,1)
# label the existing return trampoline
old_tr=' { uint64_t grsp=g_lx_guest_rsp; uint64_t ret=g_lx_ret_rip, flg=g_lx_flags;'
# only the one inside PE block - find after pe handlers
pe=d.find("if(g_lx_gsbase&&g_lx_ret_rip>=0x100000000ull)")
tr=d.find(old_tr, pe)
assert tr>0
d=d[:tr]+" pe_ret_tramp:"+d[tr+1:]  # pe_ret_tramp: { uint64...
# careful: old_tr starts with space+{, we want pe_ret_tramp: {
# Fix if broken
d=d.replace("pe_ret_tramp: { uint64_t grsp=g_lx_guest_rsp","pe_ret_tramp:; { uint64_t grsp=g_lx_guest_rsp",1)
# 2) Disable DISP for now - replace DISP body with NOT_IMPLEMENTED to stop spin; keep log
# Actually keep DISP but guard high nr already done. Also limit DISP count
old_disp='if(disp>=0x10000ull){ if(g_wine_test&&g_lx_ser&&psc<=100){ const char* m="[R294-DISP nr="; while(*m)g_lx_ser(*m++); lxhex(nr); g_lx_ser(\']\'); }'
if old_disp in d:
    d=d.replace(old_disp,
        'if(disp>=0x10000ull&&nr<=0x200ull){ static int dc=0; if(dc++>30){ g_lx_result=0xC0000017ull; if(g_wine_test&&g_lx_ser){ const char* m="[R294-DISP-CAP]"; while(*m)g_lx_ser(*m++); } } else if(g_wine_test&&g_lx_ser&&psc<=100){ const char* m="[R294-DISP nr="; while(*m)g_lx_ser(*m++); lxhex(nr); g_lx_ser(\']\'); } if(dc<=30){',
        1)
    # need extra closing brace for if(dc<=30) - messy
    print("disp cap attempted")
# Simpler: disable DISP entirely - return NOT_IMPLEMENTED for unhandled
i=d.find("[R294-DISP nr=")
if i>0:
    # find the else { disp= block
    start=d.rfind("} else { uint64_t disp=", 0, i)
    if start<0:
        start=d.rfind("} else {", 0, i)
    end=d.find(" pe_ret_tramp:", start)
    if start>0 and end>start:
        # replace entire else DISP with simple notimpl
        d=d[:start]+"} else { g_lx_result=0xC0000002ull; if(g_wine_test&&g_lx_ser&&psc<=80){ const char* m=\"[R294-PE-UNK nr=\"; while(*m)g_lx_ser(*m++); lxhex(nr); g_lx_ser(']'); } }"+d[end:]
        print("DISP disabled -> UNK")
# 3) For OpenFile/CreateFile/CreateSection/MapView - return fake handles / success map
# Inject before pe_ret_tramp handlers for 0x63, 0x1f, 0x2b, 0x5c, 0x78
inj_at=d.find("pe_ret_tramp:")
# insert before pe_ret_tramp a few more else if - actually they need to be in the if-else chain
# Find token handler end and inject before final else
mark="} else if(nr==0x87ull){"
if mark in d and "nr==0x63ull" not in d[d.find("g_lx_gsbase&&g_lx_ret_rip"):d.find("pe_ret_tramp:")]:
    # inject openfile/section before 0x87 or after keys
    pass
# Add after KEY block
old_key_end="} else if(nr==0x9bull||nr==0x9dull){ g_lx_result=0xC0000034ull; }"
if old_key_end in d:
    extra=(
"} else if(nr==0x9bull||nr==0x9dull){ g_lx_result=0xC0000034ull; }"
" else if(nr==0x63ull||nr==0x1full){"
" uint64_t* ph=(uint64_t*)(uintptr_t)g_lx_a3; if(ph&&(uint64_t)(uintptr_t)ph>=0x1000ull){ *ph=g_lx_pe_hnext++; g_lx_result=0; if(g_wine_test&&g_lx_ser){ const char* m=\"[R294-FILE h=\"; while(*m)g_lx_ser(*m++); lxhex(*ph); g_lx_ser(']'); } } else g_lx_result=0xC0000005ull;"
" } else if(nr==0x2bull||nr==0x6full){"
" uint64_t* ph=(uint64_t*)(uintptr_t)g_lx_a3; if(ph&&(uint64_t)(uintptr_t)ph>=0x1000ull){ *ph=g_lx_pe_hnext++; g_lx_result=0; if(g_wine_test&&g_lx_ser){ const char* m=\"[R294-SECT h=\"; while(*m)g_lx_ser(*m++); lxhex(*ph); g_lx_ser(']'); } } else g_lx_result=0;"
" } else if(nr==0x5cull){"
" void** pbase=(void**)(uintptr_t)g_lx_a4; uint64_t* psize=(uint64_t*)(uintptr_t)g_lx_a5; uint64_t want=psize&&*psize?*psize:0x10000ull; if(want>0x1000000ull)want=0x1000000ull;"
" int64_t rr=-1; if(g_lx_api&&g_lx_api->sys_mmap){ uint64_t tryva=(g_lx_pe_low+0xffffull)&~0xffffull; void* r=g_lx_api->sys_mmap((void*)(uintptr_t)tryva,want,3,0x32); rr=(int64_t)(intptr_t)r; if(rr<0x10000ll){ r=g_lx_api->sys_mmap(0,want,3,0x22); rr=(int64_t)(intptr_t)r; } }"
" if(rr>=0x10000ll){ if(pbase)*pbase=(void*)(uintptr_t)rr; if(psize)*psize=want; g_lx_pe_low=(uint64_t)rr+want; g_lx_result=0; if(g_wine_test&&g_lx_ser){ const char* m=\"[R294-MAPVIEW r=\"; while(*m)g_lx_ser(*m++); lxhex((uint64_t)rr); g_lx_ser(']'); } } else g_lx_result=0xC0000017ull;"
" } else if(nr==0x78ull){ g_lx_result=0;"
)
    d=d.replace(old_key_end, extra, 1)
    print("file/section stubs added")
bal=0
for c in d:
    bal+=1 if c=="{" else (-1 if c=="}" else 0)
print("bal", bal)
if bal!=0:
    Path("src/kernel/linuxabi.c.bad").write_text(d,encoding="utf-8")
    raise SystemExit("brace fail")
p.write_text(d,encoding="utf-8")
print("r294d ok", "pe_ret_tramp" in d, "R294-FILE" in d, "R294-MAPVIEW" in d, "R294-DISP" in d)
