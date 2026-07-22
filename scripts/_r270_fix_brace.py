#!/usr/bin/env python3
from pathlib import Path
s=Path("src/kernel/linuxabi.c").read_text(encoding="utf-8",errors="replace")
old="return (int64_t)cpid; } } if(g_lx_execve&&p){ if(g_lx_cur_idx<0)"
new="return (int64_t)cpid; } } } if(g_lx_execve&&p){ if(g_lx_cur_idx<0)"
if old not in s:
 raise SystemExit("pattern missing: "+repr(s[s.find("return (int64_t)cpid"):s.find("return (int64_t)cpid")+80]))
s=s.replace(old,new,1)
print("brace", s.count("{")-s.count("}"))
Path("src/kernel/linuxabi.c").write_text(s,encoding="utf-8",newline="\n")
