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
" uint32_t* retlen=0; if(g_lx_guest_rsp){ uint64_t rp=*(uint64_t*)(uintptr_t)(g_lx_guest_rsp+0x28ull); if(rp>=0x1000ull) retlen=(uint32_t*)(uintptr_t)rp; }"
" if(g_wine_test&&g_lx_ser){ const char* m=\"[R293-QIP cls=\"; while(*m)g_lx_ser(*m++); lxhex(cls); const char* m2=\" len=\"; while(*m2)g_lx_ser(*m2++); lxhex(len); const char* m3=\" buf=\"; while(*m3)g_lx_ser(*m3++); lxhex((uint64_t)(uintptr_t)buf); g_lx_ser(']'); }"
" if(cls==0u){ if(buf&&(uint64_t)(uintptr_t)buf>=0x1000ull&&len>=48u){ for(uint32_t zi=0;zi<48;zi++)buf[zi]=0; *(uint32_t*)(void*)buf=0; *(uint64_t*)(void*)(buf+8)=0x1f0000ull; *(uint64_t*)(void*)(buf+16)=0xffffffffffffffffull; *(int32_t*)(void*)(buf+24)=8; *(uint64_t*)(void*)(buf+32)=5ull; *(uint64_t*)(void*)(buf+40)=1ull; if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=48; g_lx_result=0; } else { if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=48; g_lx_result=buf?0xC0000004ull:0; } }"
" else if(cls==0x25u||cls==37u){ if(buf&&(uint64_t)(uintptr_t)buf>=0x1000ull&&len>=4u){ *(uint32_t*)(void*)buf=0xA11C0C00u; if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=4; g_lx_result=0; } else { if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=4; g_lx_result=0; } }"
" else if(buf&&(uint64_t)(uintptr_t)buf>=0x1000ull&&len>=4u){ uint32_t n=len>64u?64u:len; for(uint32_t zi=0;zi<n;zi++)buf[zi]=0; if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=n; g_lx_result=0; }"
" else { if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=len?len:4; g_lx_result=0; } "
)
d=d[:i]+new85+d[j:]
bal=0
for c in d:
    bal+=1 if c=='{' else (-1 if c=='}' else 0)
assert bal==0, bal
p.write_text(d,encoding="utf-8")
print("r293f QIP null/cls25 ok")
