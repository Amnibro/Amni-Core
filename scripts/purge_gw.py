import re
BS = chr(92)
src = open('tests/test_kernel.c', encoding='utf-8', errors='replace').read().split('\n')
out = []; i = 0; rfns = 0; rinc = 0; rcalls = 0
inc_re = re.compile(r'^#include\s+"amni_core/[A-Za-z0-9_]+_gw\.h"')
def_re = re.compile(r'^static\s+void\s+test_[A-Za-z0-9_]+_gw\(void\)')
call_re = re.compile(r'^\s*test_[A-Za-z0-9_]+_gw\(\);\s*$')
while i < len(src):
    line = src[i]
    if inc_re.match(line):
        rinc += 1; i += 1; continue
    if call_re.match(line):
        rcalls += 1; i += 1; continue
    if def_re.match(line):
        depth = line.count('{') - line.count('}'); i += 1
        while i < len(src) and depth > 0:
            depth += src[i].count('{') - src[i].count('}'); i += 1
        rfns += 1; continue
    out.append(line); i += 1
open('tests/test_kernel.c', 'w', encoding='utf-8', newline='\n').write('\n'.join(out))
print('test_kernel.c: -%d includes, -%d gw test fns, -%d calls; %d->%d lines' % (rinc, rfns, rcalls, len(src), len(out)))
mk = open('Makefile', encoding='utf-8', errors='replace').read().split('\n')
gw_line = re.compile(r'\$\(KERNEL_DIR\)/[A-Za-z0-9_]+_gw\.c')
mk2 = [l for l in mk if not gw_line.search(l)]
for j, l in enumerate(mk2):
    if l.startswith('TEST_SRCS ='):
        k = j - 1
        while k >= 0 and mk2[k].strip() == '':
            k -= 1
        t = mk2[k].rstrip()
        if t.endswith(BS):
            t = t[:-1].rstrip()
        mk2[k] = t
        break
open('Makefile', 'w', encoding='utf-8', newline='\n').write('\n'.join(mk2))
print('Makefile: %d->%d lines (removed %d gw source lines)' % (len(mk), len(mk2), len(mk) - len(mk2)))
