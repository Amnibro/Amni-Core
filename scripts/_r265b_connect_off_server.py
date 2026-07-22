#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/efi_syscalls.c")
s=p.read_text(encoding="utf-8",errors="replace")
# 1) Revert ALWAYS detach to log-only for same-grp; keep detach only for xgrp
old_always=(
" { int cgrp=g_unixln[s].q_cgrp[0]; "
"if(c2s>=0&&c2s<EFI_NPIPE&&g_pipes[c2s].used&&g_pipes[c2s].refs>0)g_pipes[c2s].refs--; "
"if(s2c>=0&&s2c<EFI_NPIPE&&g_pipes[s2c].used&&g_pipes[s2c].refs>0)g_pipes[s2c].refs--; "
"for(unsigned z=0;z<sizeof(g_files[li]);z++)((uint8_t*)&g_files[li])[z]=0; "
"{ extern int g_wine_test; static int pdx=0; if(g_wine_test&&pdx++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ "
"void(*pc2)(char)=g_syscall_ctx->ser_putc; const char* md=\"[PEER-DETACH-ALWAYS cli=\"; for(int z=0;md[z];z++)pc2(md[z]); "
"for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)li>>z)&0xf);pc2((char)(d<10?'0'+d:'a'+d-10));} "
"const char* mg=\" cgrp=\"; for(int z=0;mg[z];z++)pc2(mg[z]); pc2((char)('0'+((cgrp/10)%10))); pc2((char)('0'+(cgrp%10))); "
"const char* mc=\" cur=\"; for(int z=0;mc[z];z++)pc2(mc[z]); pc2((char)('0'+((g_cur_fdgrp/10)%10))); pc2((char)('0'+(g_cur_fdgrp%10))); "
"pc2(']'); } } }"
)
new_smart=(
" { int cgrp=g_unixln[s].q_cgrp[0]; "
"{ extern int g_wine_test; static int pdx=0; if(g_wine_test&&pdx++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ "
"void(*pc2)(char)=g_syscall_ctx->ser_putc; const char* md=\"[PEER-SAME-OR-X cli=\"; for(int z=0;md[z];z++)pc2(md[z]); "
"for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)li>>z)&0xf);pc2((char)(d<10?'0'+d:'a'+d-10));} "
"const char* mg=\" cgrp=\"; for(int z=0;mg[z];z++)pc2(mg[z]); pc2((char)('0'+((cgrp/10)%10))); pc2((char)('0'+(cgrp%10))); "
"const char* mc=\" cur=\"; for(int z=0;mc[z];z++)pc2(mc[z]); pc2((char)('0'+((g_cur_fdgrp/10)%10))); pc2((char)('0'+(g_cur_fdgrp%10))); "
"pc2((cgrp!=g_cur_fdgrp)?'X':'S'); pc2(']'); } } "
"if(cgrp!=g_cur_fdgrp){ "
"if(c2s>=0&&c2s<EFI_NPIPE&&g_pipes[c2s].used&&g_pipes[c2s].refs>0)g_pipes[c2s].refs--; "
"if(s2c>=0&&s2c<EFI_NPIPE&&g_pipes[s2c].used&&g_pipes[s2c].refs>0)g_pipes[s2c].refs--; "
"for(unsigned z=0;z<sizeof(g_files[li]);z++)((uint8_t*)&g_files[li])[z]=0; } }"
)
if old_always not in s:
 print("ALWAYS block missing, search")
 i=s.find("PEER-DETACH-ALWAYS")
 print("idx", i)
 if i>=0: print(repr(s[i-80:i+400]))
 raise SystemExit(1)
s=s.replace(old_always,new_smart,1)
# 2) connect: if on server's lgrp, force off to group 0 before creating client end
# Insert after we know s is the listen slot, before pipe alloc for normal connect
# Find: if(g_unixln[s].qn>=4) ... then c2s alloc. Insert before c2s alloc.
needle="if(g_unixln[s].qn>=4){ static int cd2=0; if(cd2++<3){"
# Actually look for the c2s loop after find listening
# Simpler: right before "int c2s,s2c; for(c2s=0;"
oldc="int c2s,s2c; for(c2s=0;c2s<EFI_NPIPE;c2s++)if(!g_pipes[c2s].used)break;"
newc=(
"if(g_unixln[s].lgrp==g_cur_fdgrp&&g_cur_fdgrp!=0&&g_fdsave_valid[0]){ "
"amni_efi_fdtab_save(g_cur_fdgrp); amni_efi_fdtab_load(0); g_cur_fdgrp=0; "
"{ extern int g_wine_test; static int cf=0; if(g_wine_test&&cf++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ "
"void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m=\"[CONNECT-OFF-SERVER to=0]\"; for(int z=0;m[z];z++)pc(m[z]); } } } "
"int c2s,s2c; for(c2s=0;c2s<EFI_NPIPE;c2s++)if(!g_pipes[c2s].used)break;"
)
if oldc not in s: raise SystemExit("c2s alloc missing")
s=s.replace(oldc,newc,1)
# Need fdtab save/load available at connect - they're defined later. Forward decls exist?
if "void amni_efi_fdtab_save(int ctx);" not in s:
 # add near g_cur_fdgrp early
 s=s.replace(
 "static int g_cur_fdgrp=0;",
 "static int g_cur_fdgrp=0;\nvoid amni_efi_fdtab_save(int ctx);\nvoid amni_efi_fdtab_load(int ctx);",
 1)
 print("added fdtab forward decls")
p.write_text(s,encoding="utf-8",newline="\n")
print("r265b ok")
print("CONNECT-OFF", "CONNECT-OFF-SERVER" in s)
print("PEER-SAME", "PEER-SAME-OR-X" in s)
print("ALWAYS gone", "PEER-DETACH-ALWAYS" not in s)
print("brace", s.count("{")-s.count("}"))
