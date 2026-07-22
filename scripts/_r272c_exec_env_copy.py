#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/linuxabi.c")
s=p.read_text(encoding="utf-8",errors="replace")
old=("int amni_linux_build_stack(uint64_t* sp, int argc, const uint64_t* argv, int envc, const uint64_t* envp, const amni_linux_auxv_t* aux, const uint8_t* rnd){\n"
"    int i=0; sp[i++]=(uint64_t)argc;\n"
"    for(int k=0;k<argc;k++)sp[i++]=argv[k];\n"
"    sp[i++]=0;\n"
"    for(int k=0;k<envc;k++)sp[i++]=envp[k];\n"
"    sp[i++]=0;\n")
new=("static char g_lx_exec_strpool[8192]; static int g_lx_exec_strpos;\n"
"static const char* lx_exec_strdup(const char* s){ if(!s)return \"\"; int n=0; while(s[n])n++; if(g_lx_exec_strpos+n+1>=8192)g_lx_exec_strpos=0; char* d=g_lx_exec_strpool+g_lx_exec_strpos; for(int i=0;i<=n;i++)d[i]=s[i]; g_lx_exec_strpos+=n+1; return d; }\n"
"int amni_linux_build_stack(uint64_t* sp, int argc, const uint64_t* argv, int envc, const uint64_t* envp, const amni_linux_auxv_t* aux, const uint8_t* rnd){\n"
"    g_lx_exec_strpos=0; int i=0; sp[i++]=(uint64_t)argc;\n"
"    for(int k=0;k<argc;k++)sp[i++]=(uint64_t)(uintptr_t)lx_exec_strdup((const char*)(uintptr_t)argv[k]);\n"
"    sp[i++]=0;\n"
"    for(int k=0;k<envc;k++){ const char* e=(const char*)(uintptr_t)envp[k]; const char* c=lx_exec_strdup(e); sp[i++]=(uint64_t)(uintptr_t)c; "
"{ extern int g_wine_test; if(g_wine_test&&g_lx_ser&&e&&e[0]=='W'&&e[1]=='I'&&e[2]=='N'&&e[3]=='E'&&e[4]=='S'){ const char* m=\"[EXEC-ENV \"; while(*m)g_lx_ser(*m++); for(int z=0;c[z]&&z<40;z++)g_lx_ser(c[z]); g_lx_ser(']'); } } }\n"
"    sp[i++]=0;\n")
if old not in s:
 raise SystemExit("build_stack pattern missing")
s=s.replace(old,new,1)
p.write_text(s,encoding="utf-8",newline="\n")
print("brace", s.count("{")-s.count("}"))
print("strpool", "g_lx_exec_strpool" in s)
print("EXEC-ENV", "EXEC-ENV" in s)
