#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/efi_syscalls.c")
s=p.read_text(encoding="utf-8",errors="replace")
if "FORK-FROM-0" in s and "PEER-DETACH-ALWAYS" in s:
 print("already"); raise SystemExit(0)
old="amni_efi_fdtab_save(g_cur_fdgrp); g_fdgrp_cr3[g]=cr3; g_fdgrp_idx[g]=tidx; amni_efi_fdtab_fork(g); amni_efi_fdtab_load(g); g_cur_fdgrp=g;"
new=(
"amni_efi_fdtab_save(g_cur_fdgrp); g_fdgrp_cr3[g]=cr3; g_fdgrp_idx[g]=tidx; "
"if(g_fdsave_valid[0]&&g_cur_fdgrp!=0){ amni_efi_fdtab_load(0); amni_efi_fdtab_fork(g); "
"{ extern int g_wine_test; static int ff=0; if(g_wine_test&&ff++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ "
"void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m=\"[FORK-FROM-0 g=\"; for(int z=0;m[z];z++)pc(m[z]); "
"pc((char)('0'+(g/10))); pc((char)('0'+(g%10))); pc(']'); } } } "
"else amni_efi_fdtab_fork(g); amni_efi_fdtab_load(g); g_cur_fdgrp=g;"
)
if old not in s: raise SystemExit("switch path missing: "+str(s.find("g_fdgrp_cr3[g]=cr3")))
s=s.replace(old,new,1)
# Replace PEER detach: always detach client end with ref dec
# Find the block starting at PEER-LEAK through the detach
i=s.find("PEER-LEAK-AT-ACCEPT cli=")
if i<0: raise SystemExit("peer leak missing")
# Get the full if(client) body - from "if(g_files[li].pipe_idx==c2s"
j=s.rfind("if(g_files[li].pipe_idx==c2s&&(int)g_files[li].evcount==s2c)", 0, i)
if j<0: raise SystemExit("peer if missing")
# find end of this if block - after PEER-DETACH or after log
# Look for pattern ending the for-loop body
k=s.find("PEER-DETACH-XGRP", i)
if k>=0:
 # find end of detach block - after the xgrp if closes
 end=s.find("} } } }", k)
 if end<0: end=s.find("}}}", k)
 # better: find ACCEPT-END after peer section
end=s.find("[ACCEPT-END fd=", i)
if end<0: raise SystemExit("ACCEPT-END missing")
# work backwards to the start of for(li=...
for_start=s.rfind("for(int li=3;li<EFI_NFD;li++)", 0, i)
if for_start<0: raise SystemExit("for li missing")
# find matching end of for - after ACCEPT-END block is separate
# The structure is: { for(li){ if(client){ log; detach? } } } { ACCEPT-END log }
# Replace from for_start to just before ACCEPT-END's opening brace group
acc_brace=s.rfind("{", 0, end)
# find the "{ for(int li" 
block_start=s.rfind("{ for(int li=3", 0, i)
if block_start<0:
 block_start=s.rfind("{for(int li=3", 0, i)
if block_start<0:
 # try without space
 block_start=for_start
 # include preceding {
 block_start=s.rfind("{", 0, for_start+1)
print("block_start", block_start, "for", for_start)
# Find end of peer for-loop block: after for's closing braces before ACCEPT-END
# Search for "} } }" pattern between peer and ACCEPT-END
chunk=s[for_start:end]
print("chunk head", repr(chunk[:200]))
print("chunk tail", repr(chunk[-200:]))
# Simpler approach: replace just the detach condition body
old_xgrp=(
" { int cgrp=g_unixln[s].q_cgrp[0]; if(cgrp!=g_cur_fdgrp){ "
"for(unsigned z=0;z<sizeof(g_files[li]);z++)((uint8_t*)&g_files[li])[z]=0; "
"extern int g_wine_test; static int pdx=0; if(g_wine_test&&pdx++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ "
"void(*pc2)(char)=g_syscall_ctx->ser_putc; const char* md=\"[PEER-DETACH-XGRP cli=\"; for(int z=0;md[z];z++)pc2(md[z]); "
"for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)li>>z)&0xf);pc2((char)(d<10?'0'+d:'a'+d-10));} pc2(']'); } } }"
)
new_always=(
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
if old_xgrp in s:
 s=s.replace(old_xgrp,new_always,1)
 print("replaced xgrp detach with always")
else:
 print("XGRP block not exact, trying inject after PEER log")
 j=s.find("pc(']'); }", i)
 if j<0: raise SystemExit("log end")
 # if already has detach after, skip
 after=s[j:j+400]
 print("after log", repr(after[:300]))
 if "PEER-DETACH" not in after and "cgrp" not in after[:80]:
  s=s[:j+len("pc(']'); }")]+new_always+s[j+len("pc(']'); }"):]
  print("injected always detach")
 else:
  # replace from cgrp if to end of detach
  raise SystemExit("manual inspect needed")
# Enhance PEER-LEAK log with cur fdgrp  
old_log='const char* m="[PEER-LEAK-AT-ACCEPT cli=";'
# already have cli= - add nothing if always has cgrp in detach
p.write_text(s,encoding="utf-8",newline="\n")
print("FORK-FROM-0", "FORK-FROM-0" in s)
print("PEER-DETACH-ALWAYS", "PEER-DETACH-ALWAYS" in s)
print("brace", s.count("{")-s.count("}"))
