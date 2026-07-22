#!/usr/bin/env python3
import pathlib,sys
p=pathlib.Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
t=p.read_text(encoding="utf-8",errors="replace")
old=("else if(cls==0x25u||cls==37u){ if(buf&&(uint64_t)(uintptr_t)buf>=0x1000ull&&len>=4u){ *(uint32_t*)(void*)buf=0xA11C0C00u; if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=4; g_lx_result=0; } else { if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=4; g_lx_result=0; } }")
new=("else if(cls==0x24u||cls==36u){ if(buf&&(uint64_t)(uintptr_t)buf>=0x1000ull&&len>=4u){ *(uint32_t*)(void*)buf=0xA11C0C00u; if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=4; g_lx_result=0; } else { if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=4; g_lx_result=0; } }"
" else if(cls==0x25u||cls==37u){ uint32_t need=64u; if(buf&&(uint64_t)(uintptr_t)buf>=0x1000ull&&len>=need){ for(uint32_t zi=0;zi<need;zi++)buf[zi]=0;"
" *(uint64_t*)(void*)buf=0x140005240ull; *(uint64_t*)(void*)(buf+16)=0x200000ull; *(uint64_t*)(void*)(buf+24)=0x1000ull;"
" *(uint32_t*)(void*)(buf+32)=3u; *(uint16_t*)(void*)(buf+36)=0; *(uint16_t*)(void*)(buf+38)=6;"
" *(uint16_t*)(void*)(buf+48)=0x8664u; buf[50]=1; *(uint32_t*)(void*)(buf+56)=0x7b000u;"
" if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=need; g_lx_result=0;"
" if(g_lx_ser){const char* m=\"[R323-QIP-IMG]\";while(*m)g_lx_ser(*m++);} }"
" else { if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=need; g_lx_result=buf?0xC0000004ull:0; } }")
if old not in t:
    print("FAIL qip"); i=t.find("cls==0x25u"); print(repr(t[i:i+200]) if i>=0 else None); sys.exit(1)
t=t.replace(old,new,1)
# uncap PE log after NLS: always log key nrs post nls
old2="if(g_wine_test&&g_lx_ser&&nr!=0xdull&&psc++<200){ const char* m=\"[R294-PE nr=\"; while(*m)g_lx_ser(*m++); lxhex(nr); const char* m2=\" rip=\"; while(*m2)g_lx_ser(*m2++); lxhex(g_lx_ret_rip); g_lx_ser(']'); }"
new2="if(g_wine_test&&g_lx_ser&&nr!=0xdull&&(psc++<200||g_lx_nls_base)){ if(psc<=400||nr==0x50ull||nr==0xe0ull||nr==0x5cull||nr==0x78ull||nr==0x85ull||nr==0xa0ull||nr==0xd8ull){ const char* m=\"[R294-PE nr=\"; while(*m)g_lx_ser(*m++); lxhex(nr); const char* m2=\" rip=\"; while(*m2)g_lx_ser(*m2++); lxhex(g_lx_ret_rip); g_lx_ser(']'); } }"
if old2 not in t:
    print("WARN pe log", t.find("R294-PE nr="))
else:
    t=t.replace(old2,new2,1)
    print("OK pe log")
p.write_text(t,encoding="utf-8",newline="\n")
print("OK r323 QIP image")
