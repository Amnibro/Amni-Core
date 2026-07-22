#!/usr/bin/env python3
import pathlib,sys
p=pathlib.Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
t=p.read_text(encoding="utf-8",errors="replace")
i=t.find("static uint8_t g_lx_ldent[8][0xc0]")
j=t.find("static int lx_pe_load_path")
if i<0 or j<=i:
    print("FAIL",i,j); sys.exit(1)
new=('static uint8_t g_lx_ldent[8][0xc0]; static uint16_t g_lx_ldnm[8][40]; static int g_lx_ldn;'
'static void lx_peb_link_mod(uint64_t base,uint32_t soi,const char* name){'
' if(base<0x10000ull||!name||g_lx_ldn>=8) return;'
' lx_peb_ensure_ldr();'
' uint64_t teb=g_lx_gsbase; uint32_t lo=0,hi=0; __asm__ volatile("rdmsr":"=a"(lo),"=d"(hi):"c"(0xC0000101u)); uint64_t gst=((uint64_t)hi<<32)|lo; if(gst>=0x10000ull) teb=gst;'
' if(teb<0x10000ull) return; uint64_t peb=*(uint64_t*)(uintptr_t)(teb+0x60ull); if(peb<0x10000ull||peb>0x00007fffffffffull) return;'
' uint64_t ldr=*(uint64_t*)(uintptr_t)(peb+0x18ull); if(ldr<0x10000ull||ldr>0x00007fffffffffull) return;'
' int id=g_lx_ldn; g_lx_ldn++; uint8_t* e=g_lx_ldent[id]; for(int z=0;z<0xc0;z++) e[z]=0;'
' uint16_t* nm=g_lx_ldnm[id]; int nl=0; for(;name[nl]&&nl<38;nl++) nm[nl]=(uint16_t)(uint8_t)name[nl]; nm[nl]=0;'
' uint64_t ent=(uint64_t)(uintptr_t)e; uint32_t ep=0; uint32_t ts=0;'
' { uint8_t* bp=(uint8_t*)(uintptr_t)base; if(bp[0]==\'M\'&&bp[1]==\'Z\'){ uint32_t el=*(uint32_t*)(void*)(bp+0x3c); if(el+40u<soi){ ep=*(uint32_t*)(void*)(bp+el+24+16); ts=*(uint32_t*)(void*)(bp+el+8); } } }'
' *(uint64_t*)(void*)(e+0x30)=base; *(uint64_t*)(void*)(e+0x38)=base+(uint64_t)ep; *(uint32_t*)(void*)(e+0x40)=soi;'
' *(uint16_t*)(void*)(e+0x48)=(uint16_t)(nl*2); *(uint16_t*)(void*)(e+0x4a)=(uint16_t)(nl*2+2); *(uint64_t*)(void*)(e+0x50)=(uint64_t)(uintptr_t)nm;'
' *(uint16_t*)(void*)(e+0x58)=(uint16_t)(nl*2); *(uint16_t*)(void*)(e+0x5a)=(uint16_t)(nl*2+2); *(uint64_t*)(void*)(e+0x60)=(uint64_t)(uintptr_t)nm;'
' *(uint32_t*)(void*)(e+0x80)=ts;'
' *(uint64_t*)(void*)(e+0x20)=ent+0x20ull; *(uint64_t*)(void*)(e+0x28)=ent+0x20ull;'
' *(uint64_t*)(void*)(e+0x70)=ent+0x70ull; *(uint64_t*)(void*)(e+0x78)=ent+0x70ull;'
' for(int list=0;list<3;list++){ uint64_t head=ldr+0x10ull+(uint64_t)list*0x10ull; uint64_t* h=(uint64_t*)(uintptr_t)head;'
' uint64_t fl=h[0]; if(!fl||fl<0x10000ull||fl>0x00007fffffffffull){ fl=head; h[0]=h[1]=head; }'
' uint64_t link=ent+(uint64_t)list*0x10ull; uint64_t* le=(uint64_t*)(uintptr_t)link;'
' le[0]=fl; le[1]=head; if(fl!=head&&fl>=0x10000ull&&fl<=0x00007fffffffffull){ uint64_t* fe=(uint64_t*)(uintptr_t)fl; fe[1]=link; } h[0]=link; if(h[1]==head) h[1]=link; }'
' if(g_lx_ser){const char* m="[R313d-LDR ";while(*m)g_lx_ser(*m++);for(int z=0;name[z]&&z<20;z++)g_lx_ser(name[z]);const char* m2=" b=";while(*m2)g_lx_ser(*m2++);lxhex(base);g_lx_ser(\']\');} }'
)
t=t[:i]+new+t[j:]
# rename call marker
t=t.replace("[R313b-LDR ","[R313d-LDR ",1) if "[R313b-LDR " in t else t
# also in the call site string in link - the helper already prints R313d
# fix the call site that still says R313b-LDR in format - already in helper
# Update NOCLR call still uses lx_peb_link_mod - good
p.write_text(t,encoding="utf-8",newline="\n")
print("OK r313d selflink all lists")
