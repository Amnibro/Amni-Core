#!/usr/bin/env python3
from pathlib import Path
p = Path(__file__).resolve().parents[1] / "src" / "kernel" / "linuxabi.c"
t = p.read_text(encoding="utf-8", errors="replace")
i = t.find("else if(nr==0xdull)")
if i < 0:
    raise SystemExit("amfs missing")
j = t.find("else if(nr==0xe0ull)", i)
if j < 0:
    raise SystemExit("e0 missing")
new = (
"else if(nr==0xdull){"
" static int fldr,spin,lg; static uint64_t lb;"
" uint64_t a=g_lx_a3,b=g_lx_a2; if(!a&&g_lx_a0) a=g_lx_a0; if(!b&&g_lx_a1) b=g_lx_a1;"
" if(fldr++==0) lx_peb_fix_ldr();"
" if(b&&b==lb) spin++; else { lb=b; spin=1; }"
" {"
" uint64_t teb=g_lx_gsbase; uint32_t lo=0,hi=0;"
" __asm__ volatile(\"rdmsr\":\"=a\"(lo),\"=d\"(hi):\"c\"(0xC0000101u));"
" uint64_t gst=((uint64_t)hi<<32)|lo; if(gst>=0x10000ull) teb=gst;"
" uint64_t head=0,peb=0,ldr=0,hfl=0; int nn=0;"
" if(teb>=0x10000ull){ peb=*(uint64_t*)(uintptr_t)(teb+0x60ull);"
" if(peb>=0x10000ull&&peb<=0x00007fffffffffull){ ldr=*(uint64_t*)(uintptr_t)(peb+0x18ull);"
" if(ldr>=0x10000ull&&ldr<=0x00007fffffffffull){"
" head=ldr+0x20ull; hfl=*(uint64_t*)(uintptr_t)head;"
" for(int list=0;list<3;list++){"
" uint64_t hd=ldr+0x10ull+(uint64_t)list*0x10ull; uint64_t* h=(uint64_t*)(uintptr_t)hd;"
" uint64_t cur=h[0]; int steps=0;"
" while(cur&&cur!=hd&&steps++<128){"
" if(cur<0x10000ull||cur>0x00007fffffffffull) break;"
" nn++; uint64_t* e=(uint64_t*)(uintptr_t)cur; uint64_t nx=e[0];"
" e[0]=e[1]=hd; *(uint32_t*)(uintptr_t)(cur+0x70ull)=0; cur=nx;"
" }"
" h[0]=h[1]=hd;"
" }"
" }}}"
" if(b>=0x10000ull){ uint8_t* pb=(uint8_t*)(uintptr_t)b; if(pb[0]=='M'&&pb[1]=='Z'){ uint32_t el=*(uint32_t*)(void*)(pb+0x3c);"
" if(el>=4&&el<=0x1000&&pb[el]=='P'&&pb[el+1]=='E'){ *(uint32_t*)(void*)(pb+el+8)^=0xA5A5A5A5u; } } }"
" int sf=0;"
" if(head&&g_lx_guest_rsp>=0x10000ull&&g_lx_guest_rsp<0x800000000000ull){"
" for(int si=0;si<256;si++){"
" uint64_t* sp=(uint64_t*)(uintptr_t)(g_lx_guest_rsp+(uint64_t)si*8ull);"
" uint64_t v=*sp;"
" if(v<0x10000ull||v>=0x800000000000ull||v==head) continue;"
" uint64_t db20=*(uint64_t*)(uintptr_t)(v+0x20ull);"
" uint64_t db30=*(uint64_t*)(uintptr_t)(v+0x30ull);"
" if(db20==a||db30==a||db20==0x1000ull||db30==0x1000ull||a==v){ *sp=head; sf++; continue; }"
" if(a>=0x7ffffe000000ull&&a<0x800000000000ull&&(db20==a||db30==a||(db20>=0x7ffffe000000ull&&db20<0x800000000000ull)||(db30>=0x7ffffe000000ull&&db30<0x800000000000ull))){ *sp=head; sf++; }"
" }"
" }"
" if(g_lx_ser&&(spin<=6||sf)){ const char* m=\"[R307-STK n=\"; while(*m)g_lx_ser(*m++); lxhex((uint64_t)(uint32_t)sf);"
" const char* m2=\" nn=\"; while(*m2)g_lx_ser(*m2++); lxhex((uint64_t)(uint32_t)nn);"
" const char* m3=\" hfl=\"; while(*m3)g_lx_ser(*m3++); lxhex(hfl);"
" const char* m4=\" teb=\"; while(*m4)g_lx_ser(*m4++); lxhex(teb); g_lx_ser(']'); }"
" }"
" int v1=lx_pem_find(a),v2=lx_pem_find(b);"
" if(v1>=0&&v2>=0) g_lx_result=(v1==v2)?0:0xC00000D4ull;"
" else if(v2>=0&&a>=g_lx_pem[v2].base&&a<g_lx_pem[v2].base+g_lx_pem[v2].size) g_lx_result=0;"
" else if(v1>=0&&b>=g_lx_pem[v1].base&&b<g_lx_pem[v1].base+g_lx_pem[v1].size) g_lx_result=0;"
" else if(a&&b&&a==b) g_lx_result=0;"
" else g_lx_result=0xC00000D4ull;"
" if(g_wine_test&&g_lx_ser&&lg++<20){ const char* m=\"[R307-AMFS a=\"; while(*m)g_lx_ser(*m++); lxhex(a);"
" const char* m2=\" b=\"; while(*m2)g_lx_ser(*m2++); lxhex(b);"
" const char* m3=\" r=\"; while(*m3)g_lx_ser(*m3++); lxhex(g_lx_result); g_lx_ser(']'); }"
" }"
)
t = t[:i] + new + t[j:]
p.write_text(t, encoding="utf-8")
print("R307-STK", t.count("R307-STK"))
print("bal", sum(1 if c == "{" else -1 if c == "}" else 0 for c in t))
