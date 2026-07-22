#!/usr/bin/env python3
import pathlib,sys
p=pathlib.Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
t=p.read_text(encoding="utf-8",errors="replace")
orig=t
old_clear="if(g_lx_ser){const char* m=\"[R307-MAP-SELF]\";while(*m)g_lx_ser(*m++);} } } } } lx_peb_clear_ldr(); { uint64_t teb=g_lx_gsbase; uint32_t lo=0,hi=0; __asm__ volatile(\"rdmsr\":\"=a\"(lo),\"=d\"(hi):\"c\"(0xC0000101u)); uint64_t gst=((uint64_t)hi<<32)|lo; if(gst>=0x10000ull) teb=gst; if(teb>=0x10000ull){ uint64_t peb=*(uint64_t*)(uintptr_t)(teb+0x60ull); if(peb>=0x10000ull&&peb<=0x00007fffffffffull){ uint64_t ldr=*(uint64_t*)(uintptr_t)(peb+0x18ull); if(ldr>=0x10000ull&&ldr<=0x00007fffffffffull){ uint64_t head=ldr+0x20ull; uint64_t* h=(uint64_t*)(uintptr_t)head; uint64_t cur=h[0]; int st=0; while(cur&&cur!=head&&st++<64){ if(cur<0x10000ull||cur>0x00007fffffffffull)break; *(uint32_t*)(uintptr_t)(cur+0x70ull)=0; cur=*(uint64_t*)(uintptr_t)cur; } } } } if(g_lx_ser){const char* m=\"[R306-TS0]\";while(*m)g_lx_ser(*m++);} }"
new_clear="if(g_lx_ser){const char* m=\"[R307-MAP-SELF]\";while(*m)g_lx_ser(*m++);} } } } } if(g_lx_ser){const char* m=\"[R309-NOCLR]\";while(*m)g_lx_ser(*m++);}"
if old_clear not in t:
    print("FAIL: clear_ldr block not found")
    # try softer match
    i=t.find("[R307-MAP-SELF]")
    j=t.find("[R306-TS0]")
    print("MAP-SELF",i,"TS0",j)
    if i>0 and j>i:
        print(repr(t[i:j+80]))
    sys.exit(1)
t=t.replace(old_clear,new_clear,1)
old_init="*((uint8_t*)(void*)g_lx_fake_ldr+4)=1;"
new_init="*((uint8_t*)(void*)g_lx_fake_ldr+4)=0;"
if old_init not in t:
    print("WARN: Initialized=1 not found")
else:
    t=t.replace(old_init,new_init,1)
    print("OK: fake LDR Initialized=0")
old_new="[R308-PEB-LDR-NEW]"
new_new="[R309-PEB-LDR-NEW]"
if old_new in t:
    t=t.replace(old_new,new_new,1)
    print("OK: renamed PEB-LDR-NEW marker")
if t==orig:
    print("FAIL: no changes")
    sys.exit(1)
p.write_text(t,encoding="utf-8",newline="\n")
print("OK: r309 patched",p,"delta",len(t)-len(orig))
