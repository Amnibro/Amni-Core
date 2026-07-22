#!/usr/bin/env python3
from pathlib import Path
lp=Path("src/kernel/linuxabi.c")
s=lp.read_text(encoding="utf-8",errors="replace")
start=s.find("void amni_linux_syscall0(void){")
if start<0: raise SystemExit("no syscall0")
# find the wine_test force block right after preempt
p0=s.find("{ extern volatile int g_preempt_safe; g_preempt_safe=0; }", start)
if p0<0: raise SystemExit("no preempt")
# next wine_test block
w=s.find("{ extern int g_wine_test; if(g_wine_test&&(g_lx_clone_cur", p0)
if w<0:
  w=s.find("{ extern int g_wine_test; if(g_wine_test&&g_lx_self_pid", p0)
if w<0 or w>p0+200:
  print("no r282d block near entry", w)
  print(repr(s[p0:p0+400]))
  raise SystemExit(1)
# find matching close of this block - count braces from w
i=w
depth=0
end=-1
while i<len(s) and i<w+800:
  if s[i]=='{': depth+=1
  elif s[i]=='}':
    depth-=1
    if depth==0:
      end=i+1
      break
  i+=1
if end<0: raise SystemExit("no end")
print("removing", end-w, "chars")
print(repr(s[w:w+100]))
s=s[:w]+s[end:]
# also remove any leftover g_lx_self_pid>1 block if present later at entry
lp.write_text(s,encoding="utf-8")
print("reverted entry CR3 force")
# verify
s2=lp.read_text(encoding="utf-8",errors="replace")
i=s2.find("void amni_linux_syscall0")
print(repr(s2[i:i+350]))
