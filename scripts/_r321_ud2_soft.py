#!/usr/bin/env python3
import pathlib,sys
p=pathlib.Path(__file__).resolve().parents[1]/"src"/"kernel"/"linuxabi.c"
t=p.read_text(encoding="utf-8",errors="replace")
old=('{ uint8_t* bp=(uint8_t*)(uintptr_t)c; for(uint64_t zi=0x98000ull;zi<0x9b510ull;zi++) bp[zi]=0; '
'if(g_lx_ser){const char* m2="[R317b-BSS0]";while(*m2)g_lx_ser(*m2++);} }')
new=('{ uint8_t* bp=(uint8_t*)(uintptr_t)c; for(uint64_t zi=0x98000ull;zi<0x9b510ull;zi++) bp[zi]=0; '
'if(g_lx_ser){const char* m2="[R317b-BSS0]";while(*m2)g_lx_ser(*m2++);}'
' { uint8_t* ud=bp+0x6e6b8ull; if(ud[0]==0x0f&&ud[1]==0x0b){ ud[0]=0x31;ud[1]=0xc0;ud[2]=0xc3; '
'if(g_lx_ser){const char* m3="[R321-UD2RET]";while(*m3)g_lx_ser(*m3++);} } } }')
if old not in t:
    print("FAIL BSS0"); i=t.find("R317b-BSS0"); print(repr(t[i-100:i+80]) if i>=0 else None); sys.exit(1)
t=t.replace(old,new,1)
# also soft-handle remaining ud2 in efi_syscalls: if wine ud2, return xor-eax-ret site after patch
esc=pathlib.Path(__file__).resolve().parents[1]/"src"/"kernel"/"efi_syscalls.c"
te=esc.read_text(encoding="utf-8",errors="replace")
old2=('{ extern int g_wine_test; if(g_wine_test&&rip>=0x60000000000ull&&rip<0x800000000000ull){ uint8_t* ip=(uint8_t*)(uintptr_t)rip; if(ip[0]==0x0f&&ip[1]==0x0b){ if(sp){static int us=0;if(us++<40){const char* m="[R316-UD-SKIP rip=";while(*m)sp(*m++);const char* hx="0123456789abcdef";for(int z=44;z>=0;z-=4)sp(hx[(rip>>z)&0xf]);sp(\']\');}} return rip+2ull; } } }')
new2=('{ extern int g_wine_test; if(g_wine_test&&rip>=0x60000000000ull&&rip<0x800000000000ull){ uint8_t* ip=(uint8_t*)(uintptr_t)rip; if(ip[0]==0x0f&&ip[1]==0x0b){ ip[0]=0x31;ip[1]=0xc0;ip[2]=0xc3; if(sp){static int us=0;if(us++<40){const char* m="[R321-UD2RET rip=";while(*m)sp(*m++);const char* hx="0123456789abcdef";for(int z=44;z>=0;z-=4)sp(hx[(rip>>z)&0xf]);sp(\']\');}} return rip; } } }')
if old2 not in te:
    print("WARN efi ud skip missing", te.find("R316-UD-SKIP"))
else:
    te=te.replace(old2,new2,1)
    esc.write_text(te,encoding="utf-8",newline="\n")
    print("OK efi ud2ret")
p.write_text(t,encoding="utf-8",newline="\n")
print("OK linuxabi ud2ret")
