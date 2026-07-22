#!/usr/bin/env python3
from pathlib import Path
p = Path(__file__).resolve().parents[1] / "src" / "kernel" / "linuxabi.c"
t = p.read_text(encoding="utf-8", errors="replace")
# Add static fake LDR + ensure function near lx_peb_clear_ldr
if "lx_peb_ensure_ldr" not in t:
    needle = "static void lx_peb_clear_ldr(void)"
    if needle not in t:
        # insert before lx_peb_fix_ldr
        needle = "static void lx_peb_fix_ldr(void)"
    ensure = (
        "static uint64_t g_lx_fake_ldr[12];"
        "static void lx_peb_ensure_ldr(void){"
        " uint64_t teb=g_lx_gsbase; uint32_t lo=0,hi=0;"
        " __asm__ volatile(\"rdmsr\":\"=a\"(lo),\"=d\"(hi):\"c\"(0xC0000101u));"
        " uint64_t gst=((uint64_t)hi<<32)|lo; if(gst>=0x10000ull) teb=gst;"
        " if(teb<0x10000ull) return;"
        " uint64_t peb=*(uint64_t*)(uintptr_t)(teb+0x60ull);"
        " if(peb<0x10000ull||peb>0x00007fffffffffull) return;"
        " uint64_t ldr=*(uint64_t*)(uintptr_t)(peb+0x18ull);"
        " int need=0;"
        " if(!ldr||ldr<0x10000ull||ldr>0x00007fffffffffull) need=1;"
        " else { for(int list=0;list<3;list++){ uint64_t head=ldr+0x10ull+(uint64_t)list*0x10ull; uint64_t fl=*(uint64_t*)(uintptr_t)head;"
        " if(!fl||fl<0x10000ull||fl>0x00007fffffffffull){ need=1; break; } } }"
        " if(need){"
        " for(int i=0;i<12;i++) g_lx_fake_ldr[i]=0;"
        " *(uint32_t*)(void*)g_lx_fake_ldr=0x58u;"
        " *((uint8_t*)(void*)g_lx_fake_ldr+4)=1;"
        " for(int list=0;list<3;list++){ uint64_t head=(uint64_t)(uintptr_t)g_lx_fake_ldr+0x10ull+(uint64_t)list*0x10ull;"
        " uint64_t* h=(uint64_t*)(uintptr_t)head; h[0]=h[1]=head; }"
        " *(uint64_t*)(uintptr_t)(peb+0x18ull)=(uint64_t)(uintptr_t)g_lx_fake_ldr;"
        " if(g_lx_ser){const char* m=\"[R307-PEB-LDR]\";while(*m)g_lx_ser(*m++);}"
        " } else {"
        " for(int list=0;list<3;list++){ uint64_t head=ldr+0x10ull+(uint64_t)list*0x10ull; uint64_t* h=(uint64_t*)(uintptr_t)head;"
        " uint64_t fl=h[0],bl=h[1];"
        " if(!fl||!bl||fl<0x10000ull||fl>0x00007fffffffffull||bl<0x10000ull||bl>0x00007fffffffffull){ h[0]=h[1]=head; }"
        " }"
        " }"
        " }"
    )
    # g_lx_ser may not be declared yet if we put before fix_ldr - check order
    # put ensure AFTER g_lx_ser declaration
    ser = t.find("static void(*g_lx_ser)(char)")
    if ser < 0:
        raise SystemExit("no g_lx_ser")
    # insert after the line containing g_lx_ser - find next semicolon block end
    # find end of lxhex or nearby functions - insert before PE dispatch is fine
    # simplest: insert right after "static void lxhex(uint64_t);"
    ins_at = t.find("static void lxhex(uint64_t)")
    if ins_at < 0:
        ins_at = ser
        # skip to end of statement
        ins_at = t.find(";", ser) + 1
    else:
        ins_at = t.find(";", ins_at) + 1
    t = t[:ins_at] + ensure + t[ins_at:]
# Call ensure on AMFS and on MAP
if "lx_peb_ensure_ldr()" not in t[t.find("else if(nr==0xdull") : t.find("else if(nr==0xe0ull")]:
    t = t.replace(
        "else if(nr==0xdull){ static int fldr,spin,lg; static uint64_t lb; uint64_t a=g_lx_a3,b=g_lx_a2;",
        "else if(nr==0xdull){ static int fldr,spin,lg; static uint64_t lb; lx_peb_ensure_ldr(); uint64_t a=g_lx_a3,b=g_lx_a2;",
        1,
    )
if "lx_peb_ensure_ldr();" not in t[t.find("R299-MAPOK") : t.find("R299-MAPOK") + 200]:
    t = t.replace(
        'const char* m3="][R299-MAPOK]"; while(*m3)g_lx_ser(*m3++); } lx_peb_fix_ldr();',
        'const char* m3="][R299-MAPOK]"; while(*m3)g_lx_ser(*m3++); } lx_peb_ensure_ldr(); lx_peb_fix_ldr();',
        1,
    )
# Also call on first PE path entry when gs set - after psc log
old_pe = "if(g_lx_gsbase&&g_lx_ret_rip>=0x100000000ull){ static int psc=0; extern int g_wine_test; uint64_t nr=g_lx_nr;"
new_pe = "if(g_lx_gsbase&&g_lx_ret_rip>=0x100000000ull){ static int psc=0; extern int g_wine_test; uint64_t nr=g_lx_nr; if((psc&0x3f)==0) lx_peb_ensure_ldr();"
if old_pe in t and "if((psc&0x3f)==0) lx_peb_ensure_ldr()" not in t:
    t = t.replace(old_pe, new_pe, 1)
p.write_text(t, encoding="utf-8")
print("ensure", t.count("lx_peb_ensure_ldr"))
print("PEB-LDR", t.count("R307-PEB-LDR"))
print("bal", sum(1 if c == "{" else -1 if c == "}" else 0 for c in t))
# verify g_lx_ser used after declaration
ser = t.find("static void(*g_lx_ser)(char)")
ens = t.find("lx_peb_ensure_ldr")
print("ser", ser, "ensure", ens, "ok" if ens > ser else "BAD ORDER")
