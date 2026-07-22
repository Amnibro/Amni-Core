#!/usr/bin/env python3
import pathlib,sys
p=pathlib.Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
t=p.read_text(encoding="utf-8",errors="replace")
orig=t
# Revert pem skip - always allow NEW when Ldr null
old_skip=('if(!ldr||ldr<0x10000ull||ldr>0x00007fffffffffull){'
' int pem_n=0; for(int pi=0;pi<LX_PEM;pi++) if(g_lx_pem[pi].used) pem_n++;'
' if(pem_n>0){ if(g_lx_ser){const char* m="[R313-SKIP-NEW]";while(*m)g_lx_ser(*m++);} return; }'
' for(int i=0;i<12;i++) g_lx_fake_ldr[i]=0;')
new_skip=('if(!ldr||ldr<0x10000ull||ldr>0x00007fffffffffull){'
' for(int i=0;i<12;i++) g_lx_fake_ldr[i]=0;')
if old_skip not in t:
    print("WARN skip block missing or already reverted")
else:
    t=t.replace(old_skip,new_skip,1)
    print("OK reverted SKIP-NEW")
# Add LDR link helper after ensure_ldr function ends (before lx_pe_load_path)
anchor='static int lx_pe_load_path'
helper=('static uint64_t g_lx_ldent[8][28]; static uint16_t g_lx_ldnm[8][40]; static int g_lx_ldn;'
'static void lx_peb_link_mod(uint64_t base,uint32_t soi,const char* name){'
' if(base<0x10000ull||!name||g_lx_ldn>=8) return;'
' lx_peb_ensure_ldr();'
' uint64_t teb=g_lx_gsbase; uint32_t lo=0,hi=0; __asm__ volatile("rdmsr":"=a"(lo),"=d"(hi):"c"(0xC0000101u)); uint64_t gst=((uint64_t)hi<<32)|lo; if(gst>=0x10000ull) teb=gst;'
' if(teb<0x10000ull) return; uint64_t peb=*(uint64_t*)(uintptr_t)(teb+0x60ull); if(peb<0x10000ull||peb>0x00007fffffffffull) return;'
' uint64_t ldr=*(uint64_t*)(uintptr_t)(peb+0x18ull); if(ldr<0x10000ull||ldr>0x00007fffffffffull) return;'
' int id=g_lx_ldn++; uint64_t* e=g_lx_ldent[id]; for(int i=0;i<28;i++) e[i]=0;'
' uint16_t* nm=g_lx_ldnm[id]; int nl=0; for(;name[nl]&&nl<38;nl++) nm[nl]=(uint16_t)(uint8_t)name[nl]; nm[nl]=0;'
' uint64_t ent=(uint64_t)(uintptr_t)e;'
' e[6]=base; e[8]=(uint64_t)soi;'
' { uint8_t* bp=(uint8_t*)(uintptr_t)base; if(bp[0]==\'M\'&&bp[1]==\'Z\'){ uint32_t el=*(uint32_t*)(void*)(bp+0x3c); if(el+0x30u<soi){ uint32_t ep=*(uint32_t*)(void*)(bp+el+24+16); e[7]=base+(uint64_t)ep; } } }'
' e[9]=((uint64_t)(nl*2))|(((uint64_t)(nl*2+2))<<16); e[10]=(uint64_t)(uintptr_t)nm;'
' e[11]=e[9]; e[12]=(uint64_t)(uintptr_t)nm;'
' for(int list=0;list<2;list++){ uint64_t head=ldr+0x10ull+(uint64_t)list*0x10ull; uint64_t* h=(uint64_t*)(uintptr_t)head;'
' uint64_t fl=h[0]; if(!fl||fl<0x10000ull){ fl=head; h[0]=h[1]=head; }'
' uint64_t off=(uint64_t)list*0x10ull; uint64_t* le=(uint64_t*)(uintptr_t)(ent+off);'
' le[0]=fl; le[1]=head; if(fl!=head){ uint64_t* fe=(uint64_t*)(uintptr_t)fl; fe[1]=ent+off; } h[0]=ent+off; if(h[1]==head) h[1]=ent+off; }'
' if(g_lx_ser){const char* m="[R313b-LDR ";while(*m)g_lx_ser(*m++);for(int i=0;name[i]&&i<20;i++)g_lx_ser(name[i]);const char* m2=" b=";while(*m2)g_lx_ser(*m2++);lxhex(base);g_lx_ser(\']\');} }'
'static int lx_pe_load_path')
if anchor not in t:
    print("FAIL anchor load_path"); sys.exit(1)
if "lx_peb_link_mod" not in t:
    t=t.replace(anchor,helper,1)
    print("OK link helper")
else:
    print("helper exists")
# Call after MAP success - after NOCLR marker
old_noclr='if(g_lx_ser){const char* m="[R309-NOCLR]";while(*m)g_lx_ser(*m++);}'
new_noclr=('if(g_lx_ser){const char* m="[R309-NOCLR]";while(*m)g_lx_ser(*m++);}'
' { const char* nm="module.dll"; if(img==0x63000) nm="kernel32.dll"; else if(img==0x295000) nm="kernelbase.dll"; else if(img==0xaa000) nm="ntdll.dll";'
' else if(img==0xce000) nm="ucrtbase.dll"; lx_peb_link_mod((uint64_t)rr,(uint32_t)img,nm); }')
if old_noclr not in t:
    print("FAIL NOCLR"); sys.exit(1)
t=t.replace(old_noclr,new_noclr,1)
# Also restore ensure on MAP path before fix
old_ms='lx_peb_fix_ldr(); { uint64_t teb=g_lx_gsbase;'
new_ms='lx_peb_ensure_ldr(); lx_peb_fix_ldr(); { uint64_t teb=g_lx_gsbase;'
if 'lx_peb_ensure_ldr(); lx_peb_fix_ldr(); { uint64_t teb=g_lx_gsbase;' not in t and old_ms in t:
    t=t.replace(old_ms,new_ms,1)
    print("OK restored ensure on MAP")
p.write_text(t,encoding="utf-8",newline="\n")
print("OK r313b",p,"delta",len(t)-len(orig))
