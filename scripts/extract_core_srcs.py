import re
import sys
txt=open('Makefile').read()
m=re.search(r'CORE_SRCS = \\\n(.*?)\nTEST_SRCS', txt, re.S)
if not m:
    sys.exit('no match')
lines=m.group(1).splitlines()
out=[]
for l in lines:
    l=l.strip()
    if l.endswith('\\'):
        l=l[:-1].strip()
    if not l: continue
    l=l.replace('$(KERNEL_DIR)','src/kernel').replace('$(DRIVERS_DIR)','src/drivers').replace('$(FS_DIR)','src/filesystem').replace('$(NET_DIR)','src/networking')
    out.append(l)
print(' '.join(out))
