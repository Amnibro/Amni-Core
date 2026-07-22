#!/usr/bin/env python3
import pathlib,subprocess,sys
root=pathlib.Path(__file__).resolve().parents[1]
# start from known good v324.bak + r324b + r324d
src=root/"src"/"kernel"/"linuxabi.c"
bak=root/"backups"/"linuxabi.c.v324.bak"
src.write_bytes(bak.read_bytes())
# run existing scripts
for s in ["_r324b_safe_wboot.py","_r324d_no_ldr_link.py"]:
    r=subprocess.run([sys.executable,str(root/"scripts"/s)],cwd=str(root),capture_output=True,text=True)
    print(s, r.stdout.strip(), r.stderr.strip()[:200] if r.stderr else "")
t=src.read_text(encoding="utf-8",errors="replace")
old="nr==0x9bull||nr==0x9dull){ g_lx_result=0xC0000034ull; }"
new="nr==0x9bull||nr==0x9dull){ g_lx_result=0; if(g_wine_test&&g_lx_ser){ static int n9=0; if(n9++<30){ const char* m=\"[R325-9B-OK]\"; while(*m)g_lx_ser(*m++); } } }"
if old not in t:
    print("FAIL 9b"); sys.exit(1)
t=t.replace(old,new,1)
# QIP img else branch - force LENGTH_MISMATCH always when not full fill
o2="if(g_lx_ser){const char* m=\"[R323-QIP-IMG]\";while(*m)g_lx_ser(*m++);} } else { if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=need; g_lx_result=buf?0xC0000004ull:0; } }"
n2="if(g_lx_ser){const char* m=\"[R325-QIP-IMG]\";while(*m)g_lx_ser(*m++);} } else { if(retlen&&(uint64_t)(uintptr_t)retlen>0x1000ull)*retlen=need; g_lx_result=0xC0000004ull; if(g_lx_ser){const char* m2=\"[R325-QIP-IMG-LEN]\";while(*m2)g_lx_ser(*m2++);} } }"
if o2 in t:
    t=t.replace(o2,n2,1); print("OK qip")
else:
    print("WARN qip")
# NOSUICIDE: only append dump before closing bracket of ser message - single block
o3="const char* m=\"[R294-NOSUICIDE code=\"; while(*m)g_lx_ser(*m++); lxhex((uint64_t)(uint32_t)code); g_lx_ser(']');"
n3=("const char* m=\"[R325-NOSUICIDE code=\"; while(*m)g_lx_ser(*m++); lxhex((uint64_t)(uint32_t)code);"
" uint64_t teb=g_lx_gsbase; uint32_t lo=0,hi=0; __asm__ volatile(\"rdmsr\":\"=a\"(lo),\"=d\"(hi):\"c\"(0xC0000101u));"
" uint64_t gst=((uint64_t)hi<<32)|lo; if(gst>=0x10000ull) teb=gst;"
" uint64_t peb=0,ib=0; if(teb>=0x10000ull){ peb=*(uint64_t*)(uintptr_t)(teb+0x60ull); if(peb>=0x10000ull) ib=*(uint64_t*)(uintptr_t)(peb+0x10ull); }"
" const char* m2=\" peb=\"; while(*m2)g_lx_ser(*m2++); lxhex(peb); const char* m3=\" img=\"; while(*m3)g_lx_ser(*m3++); lxhex(ib);"
" if(ib>=0x10000ull){ uint8_t* mz=(uint8_t*)(uintptr_t)ib; g_lx_ser(' '); g_lx_ser((char)(mz[0]?mz[0]:'?')); g_lx_ser((char)(mz[1]?mz[1]:'?')); }"
" g_lx_ser(']');")
if o3 not in t:
    print("FAIL nosuicide"); sys.exit(1)
t=t.replace(o3,n3,1)
src.write_text(t,encoding="utf-8",newline="\n")
# syntax check
r=subprocess.run(["clang","-fsyntax-only","-target","x86_64-unknown-windows","-ffreestanding","-fshort-wchar","-Iinclude",str(src)],capture_output=True,text=True)
errs=[l for l in r.stderr.splitlines() if "error:" in l]
print("errors", len(errs))
for e in errs[:8]: print(e)
if errs: sys.exit(1)
print("OK r325 clean syntax")
