#!/usr/bin/env python3
import pathlib,sys
p=pathlib.Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
t=p.read_text(encoding="utf-8",errors="replace")
# add ensure_wineboot after lx_pe_map_image function ends (before g_lx_random)
anchor="static uint8_t g_lx_random[16];"
helper=("static void lx_pe_ensure_wineboot(void){"
" uint8_t* b=(uint8_t*)(uintptr_t)0x140000000ull;"
" if(b[0]=='M'&&b[1]=='Z'){"
" uint64_t teb=g_lx_gsbase; uint32_t lo=0,hi=0; __asm__ volatile(\"rdmsr\":\"=a\"(lo),\"=d\"(hi):\"c\"(0xC0000101u));"
" uint64_t gst=((uint64_t)hi<<32)|lo; if(gst>=0x10000ull) teb=gst;"
" if(teb>=0x10000ull){ uint64_t peb=*(uint64_t*)(uintptr_t)(teb+0x60ull);"
" if(peb>=0x10000ull&&peb<=0x00007fffffffffull){ *(uint64_t*)(uintptr_t)(peb+0x10ull)=0x140000000ull; } }"
" return; }"
" uint8_t* file=0; uint32_t fsz=0;"
" if(lx_pe_load_path(\"/usr/lib/wine/x86_64-windows/wineboot.exe\",&file,&fsz)!=0) return;"
" if(g_lx_api&&g_lx_api->sys_mmap){ void* r=g_lx_api->sys_mmap((void*)(uintptr_t)0x140000000ull,0x7b000ull,7,0x32);"
" if((uint64_t)(uintptr_t)r!=0x140000000ull) return; }"
" int img=lx_pe_map_image(file,fsz,b,0x7b000ull);"
" if(img>0){ lx_pem_add(0x140000000ull,(uint64_t)img);"
" uint64_t teb=g_lx_gsbase; uint32_t lo=0,hi=0; __asm__ volatile(\"rdmsr\":\"=a\"(lo),\"=d\"(hi):\"c\"(0xC0000101u));"
" uint64_t gst=((uint64_t)hi<<32)|lo; if(gst>=0x10000ull) teb=gst;"
" if(teb>=0x10000ull){ uint64_t peb=*(uint64_t*)(uintptr_t)(teb+0x60ull);"
" if(peb>=0x10000ull&&peb<=0x00007fffffffffull){ *(uint64_t*)(uintptr_t)(peb+0x10ull)=0x140000000ull; } }"
" if(g_lx_ser){const char* m=\"[R324-WBOOT img=\";while(*m)g_lx_ser(*m++);lxhex((uint64_t)img);g_lx_ser(']');} } }"
"static uint8_t g_lx_random[16];")
if anchor not in t:
    print("FAIL anchor"); sys.exit(1)
if "R324-WBOOT" in t:
    print("already")
else:
    t=t.replace(anchor,helper,1)
    print("OK helper")
# call ensure on SET-GS after log
old_gs="if(g_wine_test&&g_lx_ser){ const char* m=\"[R291-SET-GS teb=\"; while(*m)g_lx_ser(*m++); lxhex(a1);"
# find end of SET-GS block - call ensure after g_lx_setgs=1
old_set="g_lx_gsbase=a1; g_lx_setgs=1;"
new_set="g_lx_gsbase=a1; g_lx_setgs=1; lx_pe_ensure_wineboot();"
if old_set not in t:
    print("FAIL setgs"); sys.exit(1)
t=t.replace(old_set,new_set,1)
# also on PE entry every 64
old_pe="if((psc&0x3f)==0) lx_peb_ensure_ldr();"
new_pe="if((psc&0x3f)==0){ lx_peb_ensure_ldr(); lx_pe_ensure_wineboot(); }"
if old_pe in t:
    t=t.replace(old_pe,new_pe,1)
    print("OK pe entry")
# QIP ProcessBasic: live PEB from GS
old_qip=("if(cls==0u){ if(buf&&(uint64_t)(uintptr_t)buf>=0x1000ull&&len>=48u){ for(uint32_t zi=0;zi<48;zi++)buf[zi]=0; *(uint32_t*)(void*)buf=0; *(uint64_t*)(void*)(buf+8)=0x1fff0000ull;")
new_qip=("if(cls==0u){ if(buf&&(uint64_t)(uintptr_t)buf>=0x1000ull&&len>=48u){ for(uint32_t zi=0;zi<48;zi++)buf[zi]=0; *(uint32_t*)(void*)buf=0;"
" { uint64_t teb=g_lx_gsbase; uint32_t lo=0,hi=0; __asm__ volatile(\"rdmsr\":\"=a\"(lo),\"=d\"(hi):\"c\"(0xC0000101u)); uint64_t gst=((uint64_t)hi<<32)|lo; if(gst>=0x10000ull) teb=gst;"
" uint64_t pba=0x1fff0000ull; if(teb>=0x10000ull){ uint64_t pb=*(uint64_t*)(uintptr_t)(teb+0x60ull); if(pb>=0x10000ull) pba=pb; } *(uint64_t*)(void*)(buf+8)=pba; }")
if old_qip not in t:
    print("WARN qip peb", t.find("0x1fff0000ull"))
else:
    t=t.replace(old_qip,new_qip,1)
    print("OK qip live peb")
p.write_text(t,encoding="utf-8",newline="\n")
print("OK r324")
