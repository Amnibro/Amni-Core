#!/usr/bin/env python3
from pathlib import Path
p = Path(__file__).resolve().parents[1] / "src" / "kernel" / "linuxabi.c"
t = p.read_text(encoding="utf-8", errors="replace")
i = t.find("else if(nr==0xdull)")
if i < 0:
    raise SystemExit("amfs missing")
j = t.find("else if(nr==0xe0ull)", i)
if j < 0:
    raise SystemExit("e0 missing after amfs")
new = (
"else if(nr==0xdull){"
" static int fldr,spin,lg; static uint64_t lb,g_amfs_head,g_amfs_nodes[48]; static int g_amfs_nn;"
" uint64_t a=g_lx_a3,b=g_lx_a2; if(!a&&g_lx_a0) a=g_lx_a0; if(!b&&g_lx_a1) b=g_lx_a1;"
" if(fldr++==0) lx_peb_fix_ldr();"
" if(b&&b==lb) spin++; else { lb=b; spin=1; g_amfs_nn=0; }"
" {"
" uint64_t teb=g_lx_gsbase; uint32_t lo=0,hi=0;"
" __asm__ volatile(\"rdmsr\":\"=a\"(lo),\"=d\"(hi):\"c\"(0xC0000101u));"
" uint64_t gst=((uint64_t)hi<<32)|lo; if(gst>=0x10000ull) teb=gst;"
" if(teb>=0x10000ull){ uint64_t peb=*(uint64_t*)(uintptr_t)(teb+0x60ull);"
" if(peb>=0x10000ull&&peb<=0x00007fffffffffull){ uint64_t ldr=*(uint64_t*)(uintptr_t)(peb+0x18ull);"
" if(ldr>=0x10000ull&&ldr<=0x00007fffffffffull){"
" g_amfs_head=ldr+0x20ull;"
" for(int list=0;list<3;list++){"
" uint64_t head=ldr+0x10ull+(uint64_t)list*0x10ull; uint64_t* h=(uint64_t*)(uintptr_t)head;"
" uint64_t cur=h[0]; int steps=0;"
" while(cur&&cur!=head&&steps++<128){"
" if(cur<0x10000ull||cur>0x00007fffffffffull) break;"
" int seen=0; for(int zi=0;zi<g_amfs_nn;zi++) if(g_amfs_nodes[zi]==cur){seen=1;break;}"
" if(!seen&&g_amfs_nn<48) g_amfs_nodes[g_amfs_nn++]=cur;"
" uint64_t* e=(uint64_t*)(uintptr_t)cur; uint64_t nx=e[0];"
" e[0]=e[1]=head; *(uint32_t*)(uintptr_t)(cur+0x70ull)=0; cur=nx;"
" }"
" h[0]=h[1]=head;"
" }"
" }}}"
" if(g_amfs_head&&g_amfs_nn>0&&g_lx_guest_rsp>=0x10000ull&&g_lx_guest_rsp<0x800000000000ull){"
" int sf=0;"
" for(int si=0;si<256;si++){"
" uint64_t* sp=(uint64_t*)(uintptr_t)(g_lx_guest_rsp+(uint64_t)si*8ull);"
" uint64_t v=*sp; int hit=0;"
" for(int ni=0;ni<g_amfs_nn;ni++) if(v==g_amfs_nodes[ni]){ hit=1; break; }"
" if(hit){ *sp=g_amfs_head; sf++; }"
" }"
" if(g_lx_ser&&(sf||spin<=3)){ const char* m=\"[R307-STK n=\"; while(*m)g_lx_ser(*m++); lxhex((uint64_t)(uint32_t)sf);"
" const char* m2=\" nn=\"; while(*m2)g_lx_ser(*m2++); lxhex((uint64_t)(uint32_t)g_amfs_nn); g_lx_ser(']'); }"
" } else if(spin<=3&&g_lx_ser){ const char* m=\"[R307-CLR nn=\"; while(*m)g_lx_ser(*m++); lxhex((uint64_t)(uint32_t)g_amfs_nn); g_lx_ser(']'); }"
" }"
" int v1=lx_pem_find(a),v2=lx_pem_find(b);"
" if(v1<0&&a){ for(int i=0;i<LX_PEM;i++) if(g_lx_pem[i].used&&a>=g_lx_pem[i].base&&a<g_lx_pem[i].base+g_lx_pem[i].size){v1=i;break;} }"
" if(v2<0&&b){ for(int i=0;i<LX_PEM;i++) if(g_lx_pem[i].used&&b>=g_lx_pem[i].base&&b<g_lx_pem[i].base+g_lx_pem[i].size){v2=i;break;} }"
" if(v1>=0&&v2>=0) g_lx_result=(v1==v2)?0:0xC00000D4ull;"
" else if(v2>=0&&a>=g_lx_pem[v2].base&&a<g_lx_pem[v2].base+g_lx_pem[v2].size) g_lx_result=0;"
" else if(v1>=0&&b>=g_lx_pem[v1].base&&b<g_lx_pem[v1].base+g_lx_pem[v1].size) g_lx_result=0;"
" else if(a&&b&&a==b) g_lx_result=0;"
" else g_lx_result=0xC00000D4ull;"
" if(g_wine_test&&g_lx_ser&&lg++<16){ const char* m=\"[R307-AMFS a=\"; while(*m)g_lx_ser(*m++); lxhex(a);"
" const char* m2=\" b=\"; while(*m2)g_lx_ser(*m2++); lxhex(b);"
" const char* m3=\" r=\"; while(*m3)g_lx_ser(*m3++); lxhex(g_lx_result); g_lx_ser(']'); }"
" }"
)
t = t[:i] + new + t[j:]
p.write_text(t, encoding="utf-8")
print("R307-AMFS", t.count("R307-AMFS"))
print("R307-STK", t.count("R307-STK"))
print("bal", sum(1 if c == "{" else -1 if c == "}" else 0 for c in t))
