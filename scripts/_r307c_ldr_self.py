#!/usr/bin/env python3
from pathlib import Path
p = Path(__file__).resolve().parents[1] / "src" / "kernel" / "linuxabi.c"
t = p.read_text(encoding="utf-8", errors="replace")
i = t.find("else if(nr==0xdull)")
j = t.find("else if(nr==0xe0ull)", i)
if i < 0 or j < 0:
    raise SystemExit(f"bounds {i} {j}")
new = r"""else if(nr==0xdull){ static int fldr,spin,lg; static uint64_t lb; uint64_t a=g_lx_a3,b=g_lx_a2; if(!a&&g_lx_a0) a=g_lx_a0; if(!b&&g_lx_a1) b=g_lx_a1; if(fldr++==0) lx_peb_fix_ldr(); if(b&&b==lb) spin++; else { lb=b; spin=1; } { uint64_t teb=g_lx_gsbase; uint32_t lo=0,hi=0; __asm__ volatile("rdmsr":"=a"(lo),"=d"(hi):"c"(0xC0000101u)); uint64_t gst=((uint64_t)hi<<32)|lo; if(gst>=0x10000ull) teb=gst; int fixed=0; if(teb>=0x10000ull){ uint64_t peb=*(uint64_t*)(uintptr_t)(teb+0x60ull); if(peb>=0x10000ull&&peb<=0x00007fffffffffull){ uint64_t ldr=*(uint64_t*)(uintptr_t)(peb+0x18ull); if(ldr>=0x10000ull&&ldr<=0x00007fffffffffull){ for(int list=0;list<3;list++){ uint64_t head=ldr+0x10ull+(uint64_t)list*0x10ull; uint64_t* h=(uint64_t*)(uintptr_t)head; uint64_t fl=h[0], bl=h[1]; if(!fl||!bl||fl<0x10000ull||fl>0x00007fffffffffull||bl<0x10000ull||bl>0x00007fffffffffull){ h[0]=h[1]=head; fixed=1; } else { uint64_t cur=fl; int steps=0; while(cur&&cur!=head&&steps++<128){ if(cur<0x10000ull||cur>0x00007fffffffffull){ h[0]=h[1]=head; fixed=1; break; } uint64_t* e=(uint64_t*)(uintptr_t)cur; uint64_t nx=e[0]; if(!nx||nx<0x10000ull||nx>0x00007fffffffffull){ e[0]=e[1]=head; h[0]=h[1]=head; fixed=1; break; } cur=nx; } if(steps>=128){ h[0]=h[1]=head; fixed=1; } } } } } } if(fixed&&g_lx_ser){ const char* m="[R307-LDR-SELF]"; while(*m)g_lx_ser(*m++); } } int v1=lx_pem_find(a),v2=lx_pem_find(b); if(v1>=0&&v2>=0) g_lx_result=(v1==v2)?0:0xC00000D4ull; else if(v2>=0&&a>=g_lx_pem[v2].base&&a<g_lx_pem[v2].base+g_lx_pem[v2].size) g_lx_result=0; else if(v1>=0&&b>=g_lx_pem[v1].base&&b<g_lx_pem[v1].base+g_lx_pem[v1].size) g_lx_result=0; else if(a&&b&&a==b) g_lx_result=0; else g_lx_result=0xC00000D4ull; if(g_wine_test&&g_lx_ser&&lg++<16){ const char* m="[R307-AMFS a="; while(*m)g_lx_ser(*m++); lxhex(a); const char* m2=" b="; while(*m2)g_lx_ser(*m2++); lxhex(b); const char* m3=" r="; while(*m3)g_lx_ser(*m3++); lxhex(g_lx_result); g_lx_ser(']'); } }"""
t = t[:i] + new + t[j:]
# also self-link on MAP after fix_ldr
old_map = "} lx_peb_fix_ldr();"
if old_map in t and "R307-LDR-SELF" in new:
    # ensure PEB LDR self-link also at MAP time via clear + self
    pass
# Call self-link helper earlier: on first PE activity when gs set - piggyback MAP path
oldm = 'const char* m3="][R299-MAPOK]"; while(*m3)g_lx_ser(*m3++); } lx_peb_fix_ldr();'
if oldm in t:
    t = t.replace(
        oldm,
        'const char* m3="][R299-MAPOK]"; while(*m3)g_lx_ser(*m3++); } lx_peb_fix_ldr(); '
        '{ uint64_t teb=g_lx_gsbase; uint32_t lo=0,hi=0; __asm__ volatile("rdmsr":"=a"(lo),"=d"(hi):"c"(0xC0000101u)); '
        'uint64_t gst=((uint64_t)hi<<32)|lo; if(gst>=0x10000ull) teb=gst; '
        'if(teb>=0x10000ull){ uint64_t peb=*(uint64_t*)(uintptr_t)(teb+0x60ull); '
        'if(peb>=0x10000ull&&peb<=0x00007fffffffffull){ uint64_t ldr=*(uint64_t*)(uintptr_t)(peb+0x18ull); '
        'if(ldr>=0x10000ull&&ldr<=0x00007fffffffffull){ for(int list=0;list<3;list++){ '
        'uint64_t head=ldr+0x10ull+(uint64_t)list*0x10ull; uint64_t* h=(uint64_t*)(uintptr_t)head; '
        'uint64_t fl=h[0]; if(!fl||fl<0x10000ull||fl>0x00007fffffffffull){ h[0]=h[1]=head; } } '
        'if(g_lx_ser){const char* m="[R307-MAP-SELF]";while(*m)g_lx_ser(*m++);} } } } }',
        1,
    )
p.write_text(t, encoding="utf-8")
print("R307-LDR-SELF", t.count("R307-LDR-SELF"))
print("R307-MAP-SELF", t.count("R307-MAP-SELF"))
print("bal", sum(1 if c == "{" else -1 if c == "}" else 0 for c in t))
