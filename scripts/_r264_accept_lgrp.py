#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/efi_syscalls.c")
s=p.read_text(encoding="utf-8",errors="replace")
if "ACCEPT-FORCE-GRP" in s:
 print("already"); raise SystemExit(0)
# 1) early g_cur_fdgrp only
mark="static efi_file_t g_files[EFI_NFD];"
if mark not in s: raise SystemExit("g_files")
s=s.replace(mark,mark+"\nstatic int g_cur_fdgrp=0;",1)
s=s.replace(
"static uint64_t g_fdgrp_cr3[FDTAB_NCTX]; static int g_fdgrp_idx[FDTAB_NCTX]; static int g_cur_fdgrp=0;",
"static uint64_t g_fdgrp_cr3[FDTAB_NCTX]; static int g_fdgrp_idx[FDTAB_NCTX];",1)
# 2) unixln lgrp/q_cgrp
old="static struct { int used,listening,lfd,qn; char path[108]; int q_c2s[4],q_s2c[4]; } g_unixln[EFI_NUNIX];"
new="static struct { int used,listening,lfd,qn,lgrp; char path[108]; int q_c2s[4],q_s2c[4],q_cgrp[4]; } g_unixln[EFI_NUNIX];"
if old not in s: raise SystemExit("unixln")
s=s.replace(old,new,1)
s=s.replace(
"g_unixln[s].used=1; g_unixln[s].listening=0; g_unixln[s].lfd=fd; g_unixln[s].qn=0;",
"g_unixln[s].used=1; g_unixln[s].listening=0; g_unixln[s].lfd=fd; g_unixln[s].qn=0; g_unixln[s].lgrp=g_cur_fdgrp;",1)
s=s.replace(
"for(int i=0;i<EFI_NUNIX;i++)if(g_unixln[i].used&&g_unixln[i].lfd==fd){ g_unixln[i].listening=1; return 0; }",
"for(int i=0;i<EFI_NUNIX;i++)if(g_unixln[i].used&&g_unixln[i].lfd==fd){ g_unixln[i].listening=1; g_unixln[i].lgrp=g_cur_fdgrp; return 0; }",1)
s=s.replace(
"int q=g_unixln[s].qn++; g_unixln[s].q_c2s[q]=c2s; g_unixln[s].q_s2c[q]=s2c;",
"int q=g_unixln[s].qn++; g_unixln[s].q_c2s[q]=c2s; g_unixln[s].q_s2c[q]=s2c; g_unixln[s].q_cgrp[q]=g_cur_fdgrp;",1)
s=s.replace(
"void amni_efi_unix_reset_all(void){ for(int i=0;i<EFI_NUNIX;i++){ g_unixln[i].used=0; g_unixln[i].listening=0; g_unixln[i].lfd=0; g_unixln[i].qn=0; } }",
"void amni_efi_unix_reset_all(void){ for(int i=0;i<EFI_NUNIX;i++){ g_unixln[i].used=0; g_unixln[i].listening=0; g_unixln[i].lfd=0; g_unixln[i].qn=0; g_unixln[i].lgrp=0; } }",1)
# 3) forward decl + accept call
fwd="static int amni_efi_accept_ensure_lgrp(int s);\n"
acc="static int64_t efi_sys_accept(int fd){"
if fwd not in s:
 s=s.replace(acc,fwd+acc,1)
old_acc="static int64_t efi_sys_accept(int fd){ int s=-1; for(int i=0;i<EFI_NUNIX;i++)if(g_unixln[i].used&&g_unixln[i].lfd==fd){ s=i; break; } if(s<0)return -22; if(g_unixln[s].qn<=0)return -11;"
new_acc="static int64_t efi_sys_accept(int fd){ int s=-1; for(int i=0;i<EFI_NUNIX;i++)if(g_unixln[i].used&&g_unixln[i].lfd==fd){ s=i; break; } if(s<0)return -22; s=amni_efi_accept_ensure_lgrp(s); if(s<0)return -22; if(g_unixln[s].qn<=0)return -11;"
if old_acc not in s: raise SystemExit("accept head")
s=s.replace(old_acc,new_acc,1)
# 4) PEER-LEAK detach when xgrp
pl=s.find("PEER-LEAK-AT-ACCEPT cli=")
if pl<0: raise SystemExit("peer leak")
j=s.find("pc(']'); }", pl)
if j<0: raise SystemExit("peer end")
ins=j+len("pc(']'); }")
det=(
" { int cgrp=g_unixln[s].q_cgrp[0]; if(cgrp!=g_cur_fdgrp){ "
"for(unsigned z=0;z<sizeof(g_files[li]);z++)((uint8_t*)&g_files[li])[z]=0; "
"extern int g_wine_test; static int pdx=0; if(g_wine_test&&pdx++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ "
"void(*pc2)(char)=g_syscall_ctx->ser_putc; const char* md=\"[PEER-DETACH-XGRP cli=\"; for(int z=0;md[z];z++)pc2(md[z]); "
"for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)li>>z)&0xf);pc2((char)(d<10?'0'+d:'a'+d-10));} pc2(']'); } } }"
)
s=s[:ins]+det+s[ins:]
# 5) implement ensure after fdtab_load body
load="void amni_efi_fdtab_load(int ctx){ if(ctx<0||ctx>=FDTAB_NCTX||!g_fdsave_valid[ctx])return; for(int i=0;i<EFI_NFD;i++)g_files[i]=g_fdsave[ctx][i]; }"
if load not in s:
 # try multiline-ish single line version
 idx=s.find("void amni_efi_fdtab_load(int ctx)")
 print(repr(s[idx:idx+200]))
 raise SystemExit("load def")
impl=(
"\nstatic int amni_efi_accept_ensure_lgrp(int s){ if(s<0||s>=EFI_NUNIX||!g_unixln[s].used)return s; "
"int want=g_unixln[s].lgrp; if(want<0||want>=FDTAB_NCTX||want==g_cur_fdgrp||!g_fdsave_valid[want])return s; "
"amni_efi_fdtab_save(g_cur_fdgrp); amni_efi_fdtab_load(want); g_cur_fdgrp=want; "
"{ extern int g_wine_test; static int af=0; if(g_wine_test&&af++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ "
"void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m=\"[ACCEPT-FORCE-GRP to=\"; for(int z=0;m[z];z++)pc(m[z]); "
"pc((char)('0'+(want/10))); pc((char)('0'+(want%10))); pc(']'); } } "
"int ns=-1; for(int i=0;i<EFI_NUNIX;i++)if(g_unixln[i].used&&g_unixln[i].listening&&g_unixln[i].lgrp==want&&g_unixln[i].qn>0){ ns=i; break; } "
"if(ns<0){ for(int i=0;i<EFI_NUNIX;i++)if(g_unixln[i].used&&g_unixln[i].lgrp==want){ ns=i; break; } } "
"return ns>=0?ns:s; }\n"
)
s=s.replace(load,load+impl,1)
p.write_text(s,encoding="utf-8",newline="\n")
print("r264 ok")
print("FORCE", "ACCEPT-FORCE-GRP" in s)
print("DETACH", "PEER-DETACH-XGRP" in s)
print("brace", s.count("{")-s.count("}"))
print("g_cur_fdgrp decls", s.count("g_cur_fdgrp=0"))
