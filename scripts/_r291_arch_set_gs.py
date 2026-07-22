#!/usr/bin/env python3
import pathlib
p=pathlib.Path("src/kernel/linuxabi.c")
d=p.read_text(encoding="utf-8",errors="replace")
assert "R291-SET-GS" not in d,"already patched"
old_g="static uint64_t g_lx_fsbase; static int g_lx_setfs; static uint8_t g_lx_random[16];"
new_g="static uint64_t g_lx_fsbase; static int g_lx_setfs; static uint64_t g_lx_gsbase; static int g_lx_setgs; static uint8_t g_lx_random[16];"
assert old_g in d
d=d.replace(old_g,new_g,1)
old_apply="if(g_lx_setfs){ wrmsr(0xC0000100u,g_lx_fsbase); g_lx_setfs=0; }"
new_apply="if(g_lx_setfs){ wrmsr(0xC0000100u,g_lx_fsbase); g_lx_setfs=0; } if(g_lx_setgs){ wrmsr(0xC0000101u,g_lx_gsbase); g_lx_setgs=0; } else if(g_lx_gsbase){ wrmsr(0xC0000101u,g_lx_gsbase); }"
assert d.count(old_apply)==1
d=d.replace(old_apply,new_apply,1)
marker="case 158: if(a0==0x1002ull){"
assert marker in d
i=d.find(marker)
j=d.find("return 0;", i)
assert j>i
# case 158 body ends at first return 0 after marker; need the LAST return 0 of the if-block
# structure: case 158: if(a0==0x1002ull){ ... } return 0;
# find matching: the return 0; immediately after the closing of the if
k=d.find("case 218:", i)
chunk=d[i:k]
# the case ends with "} return 0;\n        case 218"
end=chunk.rfind("return 0;")
assert end>0
# replace from case 158 start through that return 0
old_case=d[i:i+end+len("return 0;")]
# keep existing SET_FS body, change to if/else chain
assert old_case.startswith("case 158: if(a0==0x1002ull){")
assert old_case.endswith("return 0;")
# strip trailing return 0; and outer if already has body
# Reconstruct: case 158: if SET_FS {body without final issues} else if SET_GS ... return 0
body_start=len("case 158: if(a0==0x1002ull){")
# find the closing brace of the if(a0==0x1002) - it's the brace before " return 0;"
inner=old_case[body_start:]
# last "} return 0;" 
rb=inner.rfind("} return 0;")
if rb<0:
    rb=inner.rfind("}\n        return 0;")
    assert False, "unexpected case158 ending: "+repr(inner[-80:])
setfs_body=inner[:rb]  # content inside SET_FS if, without closing brace
new_case=(
"case 158: if(a0==0x1002ull){"+setfs_body+"}"
" else if(a0==0x1001ull){ g_lx_gsbase=a1; g_lx_setgs=1; { extern int g_wine_test; if(g_wine_test&&g_lx_ser){ const char* m=\"[R291-SET-GS teb=\"; while(*m)g_lx_ser(*m++); lxhex(a1); g_lx_ser(']'); } } return 0; }"
" else if(a0==0x1003ull){ if(a1){ uint64_t v=rdmsr(0xC0000100u); if(!v)v=g_lx_fsbase; *(uint64_t*)(uintptr_t)a1=v; { extern int g_wine_test; if(g_wine_test&&g_lx_ser){ const char* m=\"[R291-GET-FS v=\"; while(*m)g_lx_ser(*m++); lxhex(v); g_lx_ser(']'); } } } return 0; }"
" else if(a0==0x1004ull){ if(a1){ uint64_t v=g_lx_gsbase?g_lx_gsbase:rdmsr(0xC0000101u); *(uint64_t*)(uintptr_t)a1=v; } return 0; }"
" return 0;"
)
d=d[:i]+new_case+d[i+len(old_case):]
# brace balance
bal=0
for c in d:
    if c=='{': bal+=1
    elif c=='}': bal-=1
assert bal==0, f"brace balance {bal}"
p.write_text(d,encoding="utf-8")
print("r291 ok SET_GS", "R291-SET-GS" in d, "GET_FS", "R291-GET-FS" in d, "gsbase", "g_lx_gsbase" in d, "setgs apply", "g_lx_setgs" in d)
print("case158 sample:", d[d.find("case 158:"):d.find("case 158:")+200])
