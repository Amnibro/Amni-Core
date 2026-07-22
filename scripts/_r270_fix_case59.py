#!/usr/bin/env python3
from pathlib import Path
s=Path("src/kernel/linuxabi.c").read_text(encoding="utf-8",errors="replace")
i=s.find("case 59:")
j=s.find("case 269:", i)
chunk=s[i:j]
print("before", chunk.count("{"), chunk.count("}"))
# case 59 should end with return -13; }\n
# currently missing one } inside - add before final return -13 of case
# End pattern from cur:
old="return (int64_t)r; } return -13; }\n        case 269:"
new="return (int64_t)r; } return -13; }\n        case 269:"
# Actually need an extra } - maybe after cpid block we need one more for outer se/wine if
# Look at: return cpid; } } } if(g_lx_execve
# bak had return cpid; } } } if(g_lx_execve
# After adding { int cpid block, we need return cpid; } } } }  ? 
# bak: if(wine_vfork){ if(fi){ ... return; } } }
# Wait bak end of return: `return ...; } } }` then `if(g_lx_execve`
# So after return: close fi, close wine_vfork, and one more?
# Looking at bak structure more carefully
b=Path("backups/linuxabi.c.v270.bak").read_text(encoding="utf-8",errors="replace")
bi=b.find("case 59:")
bj=b.find("case 269:", bi)
bc=b[bi:bj]
# find nested structure of the se/vfork section
k=bc.find("g_wine_test&&g_lx_vfork_pending>0")
print("bak from vfork:", repr(bc[k:k+100]))
print("bak from return vf:", repr(bc[bc.find("g_lx_vf_cpid[d]"):bc.find("g_lx_vf_cpid[d]")+80]))
# For cur, add one } before if(g_lx_execve after cpid
old2="return (int64_t)cpid; } } } if(g_lx_execve&&p){ if(g_lx_cur_idx<0)"
new2="return (int64_t)cpid; } } } } if(g_lx_execve&&p){ if(g_lx_cur_idx<0)"
if old2 not in s:
 print("cpid pattern missing", repr(s[s.find("return (int64_t)cpid"):s.find("return (int64_t)cpid")+90]))
else:
 s=s.replace(old2,new2,1)
 i=s.find("case 59:")
 j=s.find("case 269:", i)
 chunk=s[i:j]
 print("after", chunk.count("{"), chunk.count("}"))
 print("file brace", s.count("{")-s.count("}"))
 Path("src/kernel/linuxabi.c").write_text(s,encoding="utf-8",newline="\n")
