#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/efi_syscalls.c")
s=p.read_text(encoding="utf-8",errors="replace")
# Find PEER-REHOME block and replace with log-only
if "PEER-REHOME-G0" not in s:
 print("no rehome")
else:
 # from { int cgrp=... through rehome end, keep log only + close if(client)
 start=s.find("{ int cgrp=g_unixln[s].q_cgrp[0];")
 # there might be multiple - find one near PEER-REHOME
 rh=s.find("PEER-REHOME-G0")
 start=s.rfind("{ int cgrp=g_unixln[s].q_cgrp[0];", 0, rh)
 if start<0: raise SystemExit("cgrp start")
 # end at ACCEPT-END outer brace - the pattern ends with } } } { extern ae
 end=s.find("{ extern int g_wine_test; static int ae=0;", rh)
 if end<0: raise SystemExit("ae missing")
 # replace [start, end) with log-only if(client) body + closes for if and for-loop structure
 # Original structure inside accept after role=3:
 # { for(li){ if(client){ REHOME_BLOCK } } } { ae ACCEPT-END
 # REHOME_BLOCK is what we're replacing; need if(client){ log } only
 # Looking at what comes before start - should be if(client){
 before=s[start-80:start]
 print("before", repr(before))
 log_only=(
 "{ int cgrp=g_unixln[s].q_cgrp[0]; "
 "{ extern int g_wine_test; static int pdx=0; if(g_wine_test&&pdx++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ "
 "void(*pc2)(char)=g_syscall_ctx->ser_putc; const char* md=\"[PEER-SAME-OR-X cli=\"; for(int z=0;md[z];z++)pc2(md[z]); "
 "for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)li>>z)&0xf);pc2((char)(d<10?'0'+d:'a'+d-10));} "
 "const char* mg=\" cgrp=\"; for(int z=0;mg[z];z++)pc2(mg[z]); pc2((char)('0'+((cgrp/10)%10))); pc2((char)('0'+(cgrp%10))); "
 "const char* mc=\" cur=\"; for(int z=0;mc[z];z++)pc2(mc[z]); pc2((char)('0'+((g_cur_fdgrp/10)%10))); pc2((char)('0'+(g_cur_fdgrp%10))); "
 "pc2((cgrp!=g_cur_fdgrp)?'X':'S'); pc2(']'); } } }"
 )
 # Need to include closing braces for if(client) and for and outer that were in the old block
 # Old block ended with } } } before { ae
 # log_only ends with } for int cgrp. Need } for if(client), } for for, } for outer {
 # Check how many braces between start and end in original
 chunk=s[start:end]
 print("old opens", chunk.count("{"), "closes", chunk.count("}"))
 # The if(client){ starts before our start. Our start is inside if(client).
 # Structure: if(client){  START...END  }  } } {ae
 # Looking at end- before ae should be closing braces
 print("tail", repr(s[end-30:end+10]))
 # Replace including needed closes: log_only closes cgrp block; still need } for if(client)
 # From the original PEER-LEAK structure in r264:
 # if(g_files[li]...){ log; detach } } } { ACCEPT
 # So after our log_only which ends with }, we need } }  for if and for? 
 # log_only = { cgrp; { log } }  = 2 opens 2 closes self-contained
 # if(client){ log_only } needs one more } after log_only
 # for{ if } needs }
 # outer{ for } needs }
 # So after log_only: } } }
 s=s[:start]+log_only+" } } } "+s[end:]
 print("rehome removed, log-only")
p.write_text(s,encoding="utf-8",newline="\n")
print("REHOME gone", "PEER-REHOME" not in s)
print("SAME kept", "PEER-SAME-OR-X" in s)
print("brace", s.count("{")-s.count("}"))
