#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/linuxabi.c")
d=p.read_text(encoding="utf-8",errors="replace")
i=d.find("} else if(nr==0x85ull){")
j=d.find("} else if(nr==0x9cull){", i)
assert i>0 and j>i
new85=(
"} else if(nr==0x85ull){"
" uint32_t cls=(uint32_t)g_lx_a2; uint8_t* buf=(uint8_t*)(uintptr_t)g_lx_a4; uint32_t len=(uint32_t)g_lx_a5;"
" uint32_t* retlen=g_lx_guest_rsp?(uint32_t*)(uintptr_t)(g_lx_guest_rsp+0x28ull):0;"
" if(g_wine_test&&g_lx_ser){ const char* m=\"[R293-QIP cls=\"; while(*m)g_lx_ser(*m++); lxhex(cls); const char* m2=\" len=\"; while(*m2)g_lx_ser(*m2++); lxhex(len); const char* m3=\" buf=\"; while(*m3)g_lx_ser(*m3++); lxhex((uint64_t)(uintptr_t)buf); g_lx_ser(']'); }"
" if(buf&&(uint64_t)(uintptr_t)buf>=0x1000ull&&len>=8u){ uint32_t n=len>64u?64u:len; for(uint32_t zi=0;zi<n;zi++)buf[zi]=0;"
" if(cls==0u&&len>=48u){ *(uint32_t*)(void*)buf=0; *(uint64_t*)(void*)(buf+8)=0x1f0000ull; *(uint64_t*)(void*)(buf+16)=0xffffffffffffffffull; *(int32_t*)(void*)(buf+24)=8; *(uint64_t*)(void*)(buf+32)=5ull; *(uint64_t*)(void*)(buf+40)=1ull; if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=48; }"
" else if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=n;"
" g_lx_result=0; } else g_lx_result=0xC0000004ull; "
)
d=d[:i]+new85+d[j:]
# RAISE-STOP should also longjmp out of PE if possible - force park/exit harder
# Already sets g_lx_exited - also clear gsbase to stop PE re-entry
old="} else if(nr==0xa0ull){ g_lx_exited=1; g_lx_code=0xC0000005; g_lx_result=0; if(g_lx_ser){ const char* m=\"[R293-RAISE-STOP]\"; while(*m)g_lx_ser(*m++); } "
if old in d:
    d=d.replace(old, "} else if(nr==0xa0ull){ g_lx_exited=1; g_lx_code=0xC0000005; g_lx_result=0; g_lx_gsbase=0; if(g_lx_ser){ static int re=0; if(re++<4){ const char* m=\"[R293-RAISE-STOP]\"; while(*m)g_lx_ser(*m++); } } ",1)
bal=0
for c in d:
    bal+=1 if c=='{' else (-1 if c=='}' else 0)
assert bal==0, bal
p.write_text(d,encoding="utf-8")
print("r293e QIP args fixed")
