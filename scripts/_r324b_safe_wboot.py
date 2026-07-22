#!/usr/bin/env python3
import pathlib,sys
p=pathlib.Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
t=p.read_text(encoding="utf-8",errors="replace")
i=t.find("static void lx_pe_ensure_wineboot")
j=t.find("static uint8_t g_lx_random", i)
if i<0 or j<0:
    print("FAIL",i,j); sys.exit(1)
new=("static void lx_pe_ensure_wineboot(void){"
" if(!g_lx_api||!g_lx_api->sys_mmap) return;"
" void* r=g_lx_api->sys_mmap((void*)(uintptr_t)0x140000000ull,0x7b000ull,7,0x32);"
" if((uint64_t)(uintptr_t)r!=0x140000000ull){"
" if(g_lx_ser){static int f=0;if(f++<4){const char* m=\"[R324-WBOOT-MMAP-FAIL]\";while(*m)g_lx_ser(*m++);}} return; }"
" uint8_t* b=(uint8_t*)(uintptr_t)0x140000000ull;"
" if(!(b[0]=='M'&&b[1]=='Z')){"
" uint8_t* file=0; uint32_t fsz=0;"
" if(lx_pe_load_path(\"/usr/lib/wine/x86_64-windows/wineboot.exe\",&file,&fsz)!=0){"
" if(g_lx_ser){const char* m=\"[R324-WBOOT-NOFILE]\";while(*m)g_lx_ser(*m++);} return; }"
" int img=lx_pe_map_image(file,fsz,b,0x7b000ull);"
" if(img<=0){ if(g_lx_ser){const char* m=\"[R324-WBOOT-MAPFAIL]\";while(*m)g_lx_ser(*m++);} return; }"
" lx_pem_add(0x140000000ull,(uint64_t)img);"
" if(g_lx_ser){const char* m=\"[R324-WBOOT img=\";while(*m)g_lx_ser(*m++);lxhex((uint64_t)img);g_lx_ser(']');}"
" } else { if(g_lx_ser){static int ok=0;if(ok++<4){const char* m=\"[R324-WBOOT-MZOK]\";while(*m)g_lx_ser(*m++);}} }"
" { uint64_t teb=g_lx_gsbase; uint32_t lo=0,hi=0; __asm__ volatile(\"rdmsr\":\"=a\"(lo),\"=d\"(hi):\"c\"(0xC0000101u));"
" uint64_t gst=((uint64_t)hi<<32)|lo; if(gst>=0x10000ull) teb=gst;"
" if(teb>=0x10000ull){ uint64_t peb=*(uint64_t*)(uintptr_t)(teb+0x60ull);"
" if(peb>=0x10000ull&&peb<=0x00007fffffffffull){"
" uint64_t cr0; __asm__ volatile(\"mov %%cr0,%0\":\"=r\"(cr0)); __asm__ volatile(\"mov %0,%%cr0\"::\"r\"(cr0&~0x10000ull):\"memory\");"
" *(uint64_t*)(uintptr_t)(peb+0x10ull)=0x140000000ull;"
" __asm__ volatile(\"mov %0,%%cr0\"::\"r\"(cr0):\"memory\"); } } }"
"}")
t=t[:i]+new+t[j:]
# remove ensure from SET-GS (too early / causes PF before map) - only pe entry
t=t.replace("g_lx_gsbase=a1; g_lx_setgs=1; lx_pe_ensure_wineboot();","g_lx_gsbase=a1; g_lx_setgs=1;",1)
# call ensure after NLS success too
old_nls="if(g_lx_ser){const char* m3=\"[R322-NLSGLOB]\";while(*m3)g_lx_ser(*m3++);} } }"
new_nls="if(g_lx_ser){const char* m3=\"[R322-NLSGLOB]\";while(*m3)g_lx_ser(*m3++);} lx_pe_ensure_wineboot(); } }"
if old_nls in t:
    t=t.replace(old_nls,new_nls,1)
    print("OK nls call")
else:
    print("WARN nls call")
p.write_text(t,encoding="utf-8",newline="\n")
print("OK r324b")
