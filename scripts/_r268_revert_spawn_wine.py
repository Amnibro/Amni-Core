#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/efi_main.c")
m=p.read_text(encoding="utf-8",errors="replace")
old=('{extern int g_lx_spawned_wine;const char* pl="/usr/bin/wine64-preloader";int pm=1;for(int i=0;;i++){if(pl[i]!=path[i]){pm=0;break;}if(!pl[i])break;}'
'const char* w64="/usr/bin/wine64";int w64m=1;for(int i=0;;i++){if(w64[i]!=path[i]){w64m=0;break;}if(!w64[i])break;}'
'const char* w32="/usr/bin/wine";int w32m=1;for(int i=0;;i++){if(w32[i]!=path[i]){w32m=0;break;}if(!w32[i])break;}'
'if(pm||w64m||w32m){g_lx_spawned_wine=1;if(pm&&argv&&argv[1]&&argv[1][0]==\'/\'){ser_puts("\\n[SKIP-PRELOADER -> ");ser_puts(argv[1]);ser_puts("]\\n");path=argv[1];argv=argv+1;}else if(pm)ser_puts("\\n[SPAWNED-WINE on]\\n");else ser_puts("\\n[SPAWNED-WINE wine64]\\n");}}')
new=('{extern int g_lx_spawned_wine;const char* pl="/usr/bin/wine64-preloader";int pm=1;for(int i=0;;i++){if(pl[i]!=path[i]){pm=0;break;}if(!pl[i])break;}'
'if(pm){g_lx_spawned_wine=1;if(argv&&argv[1]&&argv[1][0]==\'/\'){ser_puts("\\n[SKIP-PRELOADER -> ");ser_puts(argv[1]);ser_puts("]\\n");path=argv[1];argv=argv+1;}else ser_puts("\\n[SPAWNED-WINE on]\\n");}}')
if old not in m:
 raise SystemExit("old block missing: "+str(m.find("SPAWNED-WINE wine64")))
m=m.replace(old,new,1)
p.write_text(m,encoding="utf-8",newline="\n")
print("reverted spawn-on-wine64/wine")
print("wine64 marker gone", "SPAWNED-WINE wine64" not in m)
print("preloader kept", "wine64-preloader" in m)
print("brace", m.count("{")-m.count("}"))
# widen #UD recovery to high wine image so nested crashes reexec instead of halt
e=Path("src/kernel/efi_syscalls.c")
s=e.read_text(encoding="utf-8",errors="replace")
old_ud="else { extern int g_wine_test; if(g_wine_test&&rip&&rip>0x10000ull&&rip<0x140000000ull){ extern int amni_linux_kill_current_spawn(int); extern int amni_linux_reexec_on_crash(void); if(!amni_linux_kill_current_spawn(139)) amni_linux_reexec_on_crash(); } }"
new_ud="else { extern int g_wine_test; if(g_wine_test&&rip&&((rip>0x10000ull&&rip<0x140000000ull)||(rip>=0x18000000000ull&&rip<0x19000000000ull))){ extern int amni_linux_kill_current_spawn(int); extern int amni_linux_reexec_on_crash(void); if(!amni_linux_kill_current_spawn(139)) amni_linux_reexec_on_crash(); } }"
if old_ud not in s:
 print("UD widen skip, found=", s.find("rip>0x10000ull&&rip<0x140000000ull"))
else:
 s=s.replace(old_ud,new_ud,1)
 e.write_text(s,encoding="utf-8",newline="\n")
 print("UD high-wine recovery widened")
 print("brace efi", s.count("{")-s.count("}"))
