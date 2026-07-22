#!/usr/bin/env python3
from pathlib import Path
import sys
p=Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
t=p.read_text(encoding="utf-8",errors="replace")
if "lx_peb_ensure_params" in t and "R331-PARAMS" in t:
    print("already"); sys.exit(0)
fn=(
"static void lx_peb_ensure_params(void){"
" uint64_t teb=g_lx_gsbase; uint32_t lo=0,hi=0; __asm__ volatile(\"rdmsr\":\"=a\"(lo),\"=d\"(hi):\"c\"(0xC0000101u));"
" uint64_t gst=((uint64_t)hi<<32)|lo; if(gst>=0x10000ull) teb=gst; if(teb<0x10000ull) return;"
" uint64_t peb=*(uint64_t*)(uintptr_t)(teb+0x60ull); if(peb<0x10000ull||peb>0x00007fffffffffull) return;"
" uint64_t* ppp=(uint64_t*)(uintptr_t)(peb+0x20ull); uint64_t pp=*ppp;"
" if(pp<0x10000ull||pp>0x00007fffffffffull){ pp=peb+0x400ull; *ppp=pp; }"
" uint8_t* p=(uint8_t*)(uintptr_t)pp;"
" uint64_t cr0; __asm__ volatile(\"mov %%cr0,%0\":\"=r\"(cr0)); __asm__ volatile(\"mov %0,%%cr0\"::\"r\"(cr0&~0x10000ull):\"memory\");"
" if(*(uint32_t*)(void*)p==0){ for(int i=0;i<0x300;i++)p[i]=0; *(uint32_t*)(void*)p=0x800u; *(uint32_t*)(void*)(p+4)=0x800u; }"
" uint16_t* path=(uint16_t*)(uintptr_t)(pp+0x200ull);"
" static const char* aps=\"C:\\\\windows\\\\system32\\\\wineboot.exe\";"
" int n=0; for(;aps[n]&&n<80;n++){ path[n]=(uint16_t)(uint8_t)aps[n]; } path[n]=0;"
" uint16_t nbytes=(uint16_t)(n*2);"
" *(uint16_t*)(void*)(p+0x60)=nbytes; *(uint16_t*)(void*)(p+0x62)=(uint16_t)(nbytes+2);"
" *(uint64_t*)(void*)(p+0x68)=(uint64_t)(uintptr_t)path;"
" *(uint16_t*)(void*)(p+0x70)=nbytes; *(uint16_t*)(void*)(p+0x72)=(uint16_t)(nbytes+2);"
" *(uint64_t*)(void*)(p+0x78)=(uint64_t)(uintptr_t)path;"
" *(uint16_t*)(void*)(p+0x50)=2; *(uint16_t*)(void*)(p+0x52)=4; *(uint64_t*)(void*)(p+0x58)=(uint64_t)(uintptr_t)path;"
" __asm__ volatile(\"mov %0,%%cr0\"::\"r\"(cr0):\"memory\");"
" if(g_lx_ser){ static int pe=0; if(pe++<6){ const char* m=\"[R331-PARAMS pp=\"; while(*m)g_lx_ser(*m++); lxhex(pp); const char* m2=\" path=\"; while(*m2)g_lx_ser(*m2++); lxhex((uint64_t)(uintptr_t)path); g_lx_ser(']'); } }"
"}"
)
marker="static uint8_t g_lx_random[16];"
if marker not in t:
    print("FAIL marker"); sys.exit(1)
if "lx_peb_ensure_params" not in t:
    t=t.replace(marker, fn+marker, 1)
old="if((psc&0x3f)==0){ lx_peb_ensure_ldr(); lx_pe_ensure_wineboot(); }"
new="if((psc&0x3f)==0){ lx_peb_ensure_ldr(); lx_pe_ensure_wineboot(); lx_peb_ensure_params(); }"
if old not in t:
    print("FAIL call"); sys.exit(1)
t=t.replace(old,new,1)
old2='if(g_lx_ser){const char* m="[R330-QIP-IMG]";while(*m)g_lx_ser(*m++);}'
if old2 in t:
    t=t.replace(old2, "lx_peb_ensure_params();"+old2, 1)
p.write_text(t,encoding="utf-8",newline="\n")
print("OK r331", t.count("R331-PARAMS"), t.count("lx_peb_ensure_params("))
