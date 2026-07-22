#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/efi_syscalls.c")
e=p.read_text(encoding="utf-8",errors="replace")
old="s=amni_efi_accept_ensure_lgrp(s); if(s<0)return -22; if(g_unixln[s].qn<=0)return -11; int c2s=g_unixln[s].q_c2s[0],s2c=g_unixln[s].q_s2c[0]; int cgrp0=g_unixln[s].q_cgrp[0]; for(int q=1;q<g_unixln[s].qn;q++){ g_unixln[s].q_c2s[q-1]=g_unixln[s].q_c2s[q]; g_unixln[s].q_s2c[q-1]=g_unixln[s].q_s2c[q]; g_unixln[s].q_cgrp[q-1]=g_unixln[s].q_cgrp[q]; } g_unixln[s].qn--; int nf=efi_fd_alloc(); if(nf<0)return nf;"
rst="if(prev_grp!=g_cur_fdgrp&&prev_grp>=0&&prev_grp<FDTAB_NCTX&&g_fdsave_valid[prev_grp]){amni_efi_fdtab_save(g_cur_fdgrp);amni_efi_fdtab_load(prev_grp);g_cur_fdgrp=prev_grp;}"
new=("s=amni_efi_accept_ensure_lgrp(s); if(s<0){"+rst+"return -22;} if(g_unixln[s].qn<=0){"+rst+"return -11;} "
"int c2s=g_unixln[s].q_c2s[0],s2c=g_unixln[s].q_s2c[0]; int cgrp0=g_unixln[s].q_cgrp[0]; "
"for(int q=1;q<g_unixln[s].qn;q++){ g_unixln[s].q_c2s[q-1]=g_unixln[s].q_c2s[q]; g_unixln[s].q_s2c[q-1]=g_unixln[s].q_s2c[q]; g_unixln[s].q_cgrp[q-1]=g_unixln[s].q_cgrp[q]; } "
"g_unixln[s].qn--; int nf=efi_fd_alloc(); if(nf<0){"+rst+"return nf;}")
if old not in e:
 raise SystemExit("pattern missing")
e=e.replace(old,new,1)
p.write_text(e,encoding="utf-8",newline="\n")
print("ok brace", e.count("{")-e.count("}"))
