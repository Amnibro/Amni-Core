#!/usr/bin/env python3
from pathlib import Path
p = Path(__file__).resolve().parents[1] / "src" / "kernel" / "linuxabi.c"
t = p.read_text(encoding="utf-8", errors="replace")
i = t.find("static void lx_peb_ensure_ldr(void)")
if i < 0:
    raise SystemExit("no ensure")
depth = 0
started = False
k = i
while k < len(t):
    if t[k] == "{":
        depth += 1
        started = True
    elif t[k] == "}":
        depth -= 1
        if started and depth == 0:
            k += 1
            break
    k += 1
new = (
"static void lx_peb_ensure_ldr(void){"
" uint64_t teb=g_lx_gsbase; uint32_t lo=0,hi=0;"
" __asm__ volatile(\"rdmsr\":\"=a\"(lo),\"=d\"(hi):\"c\"(0xC0000101u));"
" uint64_t gst=((uint64_t)hi<<32)|lo; if(gst>=0x10000ull) teb=gst;"
" if(teb<0x10000ull) return;"
" uint64_t peb=*(uint64_t*)(uintptr_t)(teb+0x60ull);"
" if(peb<0x10000ull||peb>0x00007fffffffffull) return;"
" uint64_t ldr=*(uint64_t*)(uintptr_t)(peb+0x18ull);"
" if(!ldr||ldr<0x10000ull||ldr>0x00007fffffffffull){"
" for(int i=0;i<12;i++) g_lx_fake_ldr[i]=0;"
" *(uint32_t*)(void*)g_lx_fake_ldr=0x58u; *((uint8_t*)(void*)g_lx_fake_ldr+4)=1;"
" for(int list=0;list<3;list++){ uint64_t head=(uint64_t)(uintptr_t)g_lx_fake_ldr+0x10ull+(uint64_t)list*0x10ull;"
" uint64_t* h=(uint64_t*)(uintptr_t)head; h[0]=h[1]=head; }"
" *(uint64_t*)(uintptr_t)(peb+0x18ull)=(uint64_t)(uintptr_t)g_lx_fake_ldr;"
" if(g_lx_ser){const char* m=\"[R308-PEB-LDR-NEW]\";while(*m)g_lx_ser(*m++);}"
" return;"
" }"
" int fixed=0;"
" for(int list=0;list<3;list++){"
" uint64_t head=ldr+0x10ull+(uint64_t)list*0x10ull; uint64_t* h=(uint64_t*)(uintptr_t)head;"
" uint64_t fl=h[0], bl=h[1];"
" if(!fl||!bl||fl<0x10000ull||fl>0x00007fffffffffull||bl<0x10000ull||bl>0x00007fffffffffull){"
" h[0]=h[1]=head; fixed=1; continue;"
" }"
" uint64_t cur=fl; int steps=0;"
" while(cur&&cur!=head&&steps++<128){"
" if(cur<0x10000ull||cur>0x00007fffffffffull){ h[0]=h[1]=head; fixed=1; break; }"
" uint64_t* e=(uint64_t*)(uintptr_t)cur; uint64_t nx=e[0];"
" if(!nx||nx<0x10000ull||nx>0x00007fffffffffull){ e[0]=e[1]=head; h[0]=h[1]=head; fixed=1; break; }"
" cur=nx;"
" }"
" if(steps>=128){ h[0]=h[1]=head; fixed=1; }"
" }"
" if(fixed&&g_lx_ser){const char* m=\"[R308-LDR-FIX]\";while(*m)g_lx_ser(*m++);}"
"}"
)
t = t[:i] + new + t[k:]
# Remove USTAMP corruption of PE headers (keep unique identity via pem only)
old_ust = (
"{ static uint32_t ust=0xA11C0001u; uint32_t elp=*(uint32_t*)(uintptr_t)(rr+0x3cull); "
"if(elp+0x60u<(uint32_t)img){ *(uint32_t*)(uintptr_t)(rr+elp+8ull)=ust++; "
"*(uint32_t*)(uintptr_t)(rr+elp+24ull+64ull)=0; } if(g_lx_ser){ const char* m=\"[R299-USTAMP]\"; while(*m)g_lx_ser(*m++); } }"
)
if old_ust in t:
    t = t.replace(
        old_ust,
        "{ if(g_lx_ser){ const char* m=\"[R308-NOUSTAMP]\"; while(*m)g_lx_ser(*m++); } }",
        1,
    )
else:
    print("USTAMP needle missing")
# On map success when not at preferred base, return IMAGE_NOT_AT_BASE (still success)
# After setting g_lx_result=0, if pref and rr!=pref set 0x40000003
old_ok = "g_lx_result=0; if(g_lx_ser){ const char* m=\"[R295-MAP r=\";"
new_ok = (
"g_lx_result=(pref&&(uint64_t)rr!=(pref&~0xffffull)&&((uint64_t)rr!=(pref)))?0x40000003ull:0; "
"if(g_lx_ser){ const char* m=\"[R295-MAP r=\";"
)
if old_ok in t:
    t = t.replace(old_ok, new_ok, 1)
else:
    print("MAP ok needle missing")
# Log MZ after map
old_maplog = 'const char* m3="][R299-MAPOK]"; while(*m3)g_lx_ser(*m3++); }'
new_maplog = (
'const char* m3="][R299-MAPOK]"; while(*m3)g_lx_ser(*m3++); '
'uint8_t* mz=(uint8_t*)(uintptr_t)rr; if(g_lx_ser){ const char* m="[R308-MZ "; while(*m)g_lx_ser(*m++); '
'g_lx_ser((char)(mz[0]?mz[0]:\'?\')); g_lx_ser((char)(mz[1]?mz[1]:\'?\')); '
'const char* m2=" pe="; while(*m2)g_lx_ser(*m2++); uint32_t elx=*(uint32_t*)(void*)(mz+0x3c); '
'g_lx_ser((char)(mz[elx])); g_lx_ser((char)(mz[elx+1])); g_lx_ser(\']\'); } }'
)
if old_maplog in t:
    t = t.replace(old_maplog, new_maplog, 1)
else:
    print("maplog needle missing")
p.write_text(t, encoding="utf-8")
print("R308-PEB-LDR-NEW", t.count("R308-PEB-LDR-NEW"))
print("R308-LDR-FIX", t.count("R308-LDR-FIX"))
print("R308-NOUSTAMP", t.count("R308-NOUSTAMP"))
print("R308-MZ", t.count("R308-MZ"))
print("40000003", t.count("0x40000003ull"))
print("bal", sum(1 if c == "{" else -1 if c == "}" else 0 for c in t))
