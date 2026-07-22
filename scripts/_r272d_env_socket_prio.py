#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/linuxabi.c")
s=p.read_text(encoding="utf-8",errors="replace")
old=("uint64_t envp[32]; int en=0;\n"
"    for(en=0;env[en]&&en<24;en++)envp[en]=(uint64_t)(uintptr_t)env[en];\n"
"    if(xenv){ for(int k=0;xenv[k]&&en<31;k++)envp[en++]=(uint64_t)(uintptr_t)xenv[k]; }")
new=("uint64_t envp[64]; int en=0;\n"
"    for(en=0;env[en]&&en<16;en++)envp[en]=(uint64_t)(uintptr_t)env[en];\n"
"    if(xenv){ for(int k=0;xenv[k]&&en<62;k++){ const char* xe=xenv[k]; int prio=0; "
"const char* a=\"WINESERVERSOCKET=\"; const char* b=\"WINEPRELOADRESERVE=\"; "
"int ia=1,ib=1; for(int z=0;a[z];z++)if(xe[z]!=a[z]){ia=0;break;} for(int z=0;b[z];z++)if(xe[z]!=b[z]){ib=0;break;} "
"if(ia||ib){ for(int j=en;j>0;j--)envp[j]=envp[j-1]; envp[0]=(uint64_t)(uintptr_t)xe; en++; prio=1; } "
"if(!prio)envp[en++]=(uint64_t)(uintptr_t)xe; } }")
n=s.count(old)
if n==0:
 raise SystemExit("envp pattern missing")
s=s.replace(old,new)
p.write_text(s,encoding="utf-8",newline="\n")
print("replaced", n, "brace", s.count("{")-s.count("}"))
print("prio", "WINESERVERSOCKET=" in s)
