#!/usr/bin/env python3
from pathlib import Path
p = Path(__file__).resolve().parents[1] / "src" / "kernel" / "linuxabi.c"
t = p.read_text(encoding="utf-8", errors="replace")
i = t.find("static void lx_peb_fix_ldr(void)")
if i < 0:
    raise SystemExit("no lx_peb_fix_ldr")
j = t.find("enum { LX_PEF", i)
if j < 0:
    raise SystemExit("no LX_PEF after ldr")
new_ldr = (
"static void lx_peb_fix_ldr(void){"
" uint64_t teb=g_lx_gsbase; uint32_t lo=0,hi=0;"
" __asm__ volatile(\"rdmsr\":\"=a\"(lo),\"=d\"(hi):\"c\"(0xC0000101u));"
" uint64_t gst=((uint64_t)hi<<32)|lo; if(gst>=0x10000ull) teb=gst; if(teb<0x10000ull) return;"
" uint64_t peb=*(uint64_t*)(uintptr_t)(teb+0x60ull); if(peb<0x10000ull||peb>0x00007fffffffffull) return;"
" uint64_t ldr=*(uint64_t*)(uintptr_t)(peb+0x18ull); if(ldr<0x10000ull||ldr>0x00007fffffffffull) return;"
" for(int list=0;list<2;list++){"
" uint64_t head=ldr+(list?0x20ull:0x10ull); uint64_t* h=(uint64_t*)(uintptr_t)head;"
" if(h[0]<0x10000ull||h[0]>0x00007fffffffffull){ h[0]=h[1]=head; continue; }"
" uint64_t seen[48]; int ns=0; uint64_t cur=h[0]; int steps=0;"
" uint64_t boff=list?0x20ull:0x30ull;"
" while(cur&&cur!=head&&steps++<96){"
" if(cur<0x10000ull||cur>0x00007fffffffffull){ h[0]=h[1]=head; break; }"
" int rep=0; for(int zi=0;zi<ns;zi++) if(seen[zi]==cur){rep=1;break;}"
" if(rep){ uint64_t* e=(uint64_t*)(uintptr_t)cur; e[0]=head; h[1]=cur; break; }"
" if(ns<48) seen[ns++]=cur;"
" uint64_t* e=(uint64_t*)(uintptr_t)cur; uint64_t base=*(uint64_t*)(uintptr_t)(cur+boff);"
" uint64_t fl=e[0], bl=e[1];"
" if(base<0x10000ull||base>0x00007fffffffffull){"
" if(bl>=0x10000ull&&bl<=0x00007fffffffffull) *(uint64_t*)(uintptr_t)bl=fl;"
" if(fl>=0x10000ull&&fl<=0x00007fffffffffull) *(uint64_t*)(uintptr_t)(fl+8ull)=bl;"
" if(h[0]==cur) h[0]=fl; if(h[1]==cur) h[1]=bl; cur=fl; continue; }"
" cur=fl;"
" }"
" }"
" if(g_lx_ser){static int lf=0;if(lf++<8){const char* m=\"[R306-LDR]\";while(*m)g_lx_ser(*m++);}}"
" }"
)
t = t[:i] + new_ldr + t[j:]
old_amfs = (
"else if(nr==0xdull){ static int fldr,spin,lg; static uint64_t lb; uint64_t a=g_lx_a3,b=g_lx_a2; "
"if(fldr++==0) lx_peb_fix_ldr(); if(b&&b==lb) spin++; else { lb=b; spin=1; } "
"if(spin==6){ lx_peb_fix_ldr(); if(g_lx_ser){ const char* m=\"[R299-LDR-FIX]\"; while(*m)g_lx_ser(*m++); } spin=7; } "
"int v1=lx_pem_find(a),v2=lx_pem_find(b); if(v1<0||v2<0) g_lx_result=0xC0000141ull; else if(v1==v2) g_lx_result=0; else g_lx_result=0xC00000D4ull; "
"if(g_wine_test&&g_lx_ser&&lg++<6){ const char* m=\"[R299-AMFS a=\"; while(*m)g_lx_ser(*m++); lxhex(a); "
"const char* m2=\" b=\"; while(*m2)g_lx_ser(*m2++); lxhex(b); const char* m3=\" r=\"; while(*m3)g_lx_ser(*m3++); lxhex(g_lx_result); g_lx_ser(']'); } }"
)
new_amfs = (
"else if(nr==0xdull){ static int fldr,spin,lg; static uint64_t lb; uint64_t a=g_lx_a3,b=g_lx_a2; "
"if(!a&&g_lx_a0) a=g_lx_a0; if(!b&&g_lx_a1) b=g_lx_a1; "
"if(fldr++==0) lx_peb_fix_ldr(); if(b&&b==lb) spin++; else { lb=b; spin=1; } "
"if(spin==6||spin==12){ lx_peb_fix_ldr(); if(g_lx_ser){ const char* m=\"[R306-LDR-FIX]\"; while(*m)g_lx_ser(*m++); } } "
"int v1=lx_pem_find(a),v2=lx_pem_find(b); "
"if(v1<0&&a){ for(int i=0;i<LX_PEM;i++) if(g_lx_pem[i].used&&a+0x1000ull>=g_lx_pem[i].base&&a<g_lx_pem[i].base+g_lx_pem[i].size){v1=i;break;} } "
"if(v2<0&&b){ for(int i=0;i<LX_PEM;i++) if(g_lx_pem[i].used&&b+0x1000ull>=g_lx_pem[i].base&&b<g_lx_pem[i].base+g_lx_pem[i].size){v2=i;break;} } "
"if(v1>=0&&v2>=0) g_lx_result=(v1==v2)?0:0xC00000D4ull; "
"else if(v2>=0&&a>=g_lx_pem[v2].base&&a<g_lx_pem[v2].base+g_lx_pem[v2].size) g_lx_result=0; "
"else if(v1>=0&&b>=g_lx_pem[v1].base&&b<g_lx_pem[v1].base+g_lx_pem[v1].size) g_lx_result=0; "
"else if(v1>=0||v2>=0) g_lx_result=0xC00000D4ull; "
"else if(a&&b&&a==b) g_lx_result=0; "
"else g_lx_result=0xC00000D4ull; "
"if(g_wine_test&&g_lx_ser&&lg++<12){ const char* m=\"[R306-AMFS a=\"; while(*m)g_lx_ser(*m++); lxhex(a); "
"const char* m2=\" b=\"; while(*m2)g_lx_ser(*m2++); lxhex(b); const char* m3=\" r=\"; while(*m3)g_lx_ser(*m3++); lxhex(g_lx_result); g_lx_ser(']'); } }"
)
if old_amfs not in t:
    k = t.find("else if(nr==0xdull)")
    raise SystemExit("amfs missing near " + repr(t[k:k+400]))
t = t.replace(old_amfs, new_amfs, 1)
old_try = "uint64_t tryva=(pref>=0x10000ull)?(pref&~0xffffull):((g_lx_pe_low+0xffffull)&~0xffffull);"
new_try = "uint64_t tryva=(pref>=0x10000ull)?(pref&~0xffffull):((g_lx_pe_low<0x7ffffe000000ull)?0x7ffffe000000ull:((g_lx_pe_low+0xffffull)&~0xffffull));"
if old_try not in t:
    raise SystemExit("tryva missing")
t = t.replace(old_try, new_try, 1)

p.write_text(t, encoding="utf-8")
print("R306-AMFS", t.count("R306-AMFS"))
print("R306-LDR", t.count("R306-LDR"))
print("R299-AMFS", t.count("R299-AMFS"))
print("bal", sum(1 if c == "{" else -1 if c == "}" else 0 for c in t))
