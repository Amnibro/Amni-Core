#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/linuxabi.c")
d=p.read_text(encoding="utf-8",errors="replace")
# Replace SYSINFO block
import re
# find 0x96 block
m=re.search(r'\} else if\(nr==0x96ull\)\{.*?\n" else g_lx_result=0xC0000003ull;', d)
# it's all on one line mostly - search without newlines
i=d.find("} else if(nr==0x96ull){")
j=d.find("} else if(nr==0x85ull){", i)
assert i>0 and j>i, (i,j)
new96=(
"} else if(nr==0x96ull){"
" uint32_t cls=(uint32_t)g_lx_a3; uint8_t* buf=(uint8_t*)(uintptr_t)g_lx_a2; uint32_t len=(uint32_t)g_lx_a4; uint32_t* retlen=(uint32_t*)(uintptr_t)g_lx_a5;"
" if(g_wine_test&&g_lx_ser){ const char* m=\"[R293-SYSINFO cls=\"; while(*m)g_lx_ser(*m++); lxhex(cls); const char* m2=\" len=\"; while(*m2)g_lx_ser(*m2++); lxhex(len); g_lx_ser(']'); }"
" if(buf&&len>=8u){ uint32_t n=len>256u?256u:len; for(uint32_t i=0;i<n;i++)buf[i]=0;"
" if(cls==0u&&len>=64u){ *(uint32_t*)(void*)buf=1; *(uint32_t*)(void*)(buf+4)=1; *(uint64_t*)(void*)(buf+8)=0x1000ull; *(uint64_t*)(void*)(buf+16)=0x7fffffe00000ull; *(uint32_t*)(void*)(buf+32)=0x1000u; *(uint32_t*)(void*)(buf+36)=64*1024u; if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=64; }"
" else if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=n;"
" g_lx_result=0; } else g_lx_result=0xC0000004ull; "
)
d=d[:i]+new96+d[j:]
i=d.find("} else if(nr==0x85ull){")
j=d.find("} else if(nr==0x9cull){", i)
assert i>0 and j>i
new85=(
"} else if(nr==0x85ull){"
" uint32_t cls=(uint32_t)g_lx_a3; uint8_t* buf=(uint8_t*)(uintptr_t)g_lx_a2; uint32_t len=(uint32_t)g_lx_a4; uint32_t* retlen=(uint32_t*)(uintptr_t)g_lx_a5;"
" if(g_wine_test&&g_lx_ser){ const char* m=\"[R293-QIP cls=\"; while(*m)g_lx_ser(*m++); lxhex(cls); const char* m2=\" len=\"; while(*m2)g_lx_ser(*m2++); lxhex(len); g_lx_ser(']'); }"
" if(buf&&len>=8u){ uint32_t n=len>64u?64u:len; for(uint32_t i=0;i<n;i++)buf[i]=0;"
" if(cls==0u&&len>=48u){ *(uint32_t*)(void*)buf=0; *(uint64_t*)(void*)(buf+8)=0x1f0000ull; *(uint64_t*)(void*)(buf+16)=0xffffffffffffffffull; *(uint32_t*)(void*)(buf+24)=8; *(uint64_t*)(void*)(buf+32)=5ull; *(uint64_t*)(void*)(buf+40)=1ull; if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=48; }"
" else if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=n;"
" g_lx_result=0; } else g_lx_result=0xC0000004ull; "
)
d=d[:i]+new85+d[j:]
# RAISE should terminate not spin
old_raise="} else if(nr==0xa0ull){ g_lx_result=0; if(g_wine_test&&g_lx_ser){ static int re=0; if(re++<8){ const char* m=\"[R293-RAISE]\"; while(*m)g_lx_ser(*m++); } }"
# find actual raise
ir=d.find("} else if(nr==0xa0ull){")
assert ir>0
jr=d.find("} else if(nr==0xd8ull){", ir)
new_raise="} else if(nr==0xa0ull){ g_lx_exited=1; g_lx_code=0xC0000005; g_lx_result=0; if(g_lx_ser){ const char* m=\"[R293-RAISE-STOP]\"; while(*m)g_lx_ser(*m++); } "
d=d[:ir]+new_raise+d[jr:]
bal=0
for c in d:
    bal+=1 if c=='{' else (-1 if c=='}' else 0)
assert bal==0, bal
p.write_text(d,encoding="utf-8")
print("r293d ok SYSINFO/QIP permissive + RAISE-STOP")
