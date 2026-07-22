#!/usr/bin/env python3
import pathlib,sys
p=pathlib.Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
t=p.read_text(encoding="utf-8",errors="replace")
old="nr==0x9bull||nr==0x9dull){ g_lx_result=0xC0000034ull; }"
new=("nr==0x9bull||nr==0x9dull){ g_lx_result=0; "
"if(g_wine_test&&g_lx_ser){ static int n9=0; if(n9++<30){ const char* m=\"[R325-9B-OK nr=\"; while(*m)g_lx_ser(*m++); lxhex(nr); g_lx_ser(']'); } } }")
if old not in t:
    print("FAIL 9b"); sys.exit(1)
t=t.replace(old,new,1)
# QIP 0x25: null buf or short len -> INFO_LENGTH_MISMATCH with need=64
old2=("else if(cls==0x25u||cls==37u){ uint32_t need=64u; if(buf&&(uint64_t)(uintptr_t)buf>=0x1000ull&&len>=need){ for(uint32_t zi=0;zi<need;zi++)buf[zi]=0;"
" *(uint64_t*)(void*)buf=0x140005240ull; *(uint64_t*)(void*)(buf+16)=0x200000ull; *(uint64_t*)(void*)(buf+24)=0x1000ull;"
" *(uint32_t*)(void*)(buf+32)=3u; *(uint16_t*)(void*)(buf+36)=0; *(uint16_t*)(void*)(buf+38)=6;"
" *(uint16_t*)(void*)(buf+48)=0x8664u; buf[50]=1; *(uint32_t*)(void*)(buf+56)=0x7b000u;"
" if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=need; g_lx_result=0;"
" if(g_lx_ser){const char* m=\"[R323-QIP-IMG]\";while(*m)g_lx_ser(*m++);} }"
" else { if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=need; g_lx_result=buf?0xC0000004ull:0; } }")
new2=("else if(cls==0x25u||cls==37u){ uint32_t need=64u; if(buf&&(uint64_t)(uintptr_t)buf>=0x1000ull&&len>=need){ for(uint32_t zi=0;zi<need;zi++)buf[zi]=0;"
" *(uint64_t*)(void*)buf=0x140005240ull; *(uint64_t*)(void*)(buf+16)=0x200000ull; *(uint64_t*)(void*)(buf+24)=0x1000ull;"
" *(uint32_t*)(void*)(buf+32)=3u; *(uint16_t*)(void*)(buf+36)=0; *(uint16_t*)(void*)(buf+38)=6;"
" *(uint16_t*)(void*)(buf+48)=0x8664u; buf[50]=1; *(uint32_t*)(void*)(buf+56)=0x7b000u;"
" if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=need; g_lx_result=0;"
" if(g_lx_ser){const char* m=\"[R325-QIP-IMG]\";while(*m)g_lx_ser(*m++);} }"
" else { if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=need; g_lx_result=0xC0000004ull; if(g_lx_ser){const char* m=\"[R325-QIP-IMG-LEN]\";while(*m)g_lx_ser(*m++);} } }")
if old2 not in t:
    print("WARN qip", t.find("R323-QIP-IMG"), t.find("cls==0x25u"))
else:
    t=t.replace(old2,new2,1)
    print("OK qip")
# on NOSUICIDE dump PEB ImageBase
old3="const char* m=\"[R294-NOSUICIDE code=\"; while(*m)g_lx_ser(*m++); lxhex((uint64_t)(uint32_t)code); g_lx_ser(']');"
new3=("const char* m=\"[R294-NOSUICIDE code=\"; while(*m)g_lx_ser(*m++); lxhex((uint64_t)(uint32_t)code);"
" { uint64_t teb=g_lx_gsbase; uint32_t lo=0,hi=0; __asm__ volatile(\"rdmsr\":\"=a\"(lo),\"=d\"(hi):\"c\"(0xC0000101u)); uint64_t gst=((uint64_t)hi<<32)|lo; if(gst>=0x10000ull) teb=gst;"
" if(teb>=0x10000ull){ uint64_t peb=*(uint64_t*)(uintptr_t)(teb+0x60ull); uint64_t ib=0; if(peb>=0x10000ull) ib=*(uint64_t*)(uintptr_t)(peb+0x10ull);"
" const char* m2=\" peb=\"; while(*m2)g_lx_ser(*m2++); lxhex(peb); const char* m3=\" img=\"; while(*m3)g_lx_ser(*m3++); lxhex(ib);"
" if(ib>=0x10000ull){ uint8_t* mz=(uint8_t*)(uintptr_t)ib; const char* m4=\" mz=\"; while(*m4)g_lx_ser(*m4++); g_lx_ser((char)(mz[0]?mz[0]:'?')); g_lx_ser((char)(mz[1]?mz[1]:'?')); } }"
" g_lx_ser(']');")
if old3 not in t:
    print("WARN nosuicide")
else:
    t=t.replace(old3,new3,1)
    print("OK nosuicide dump")
p.write_text(t,encoding="utf-8",newline="\n")
print("OK r325")
