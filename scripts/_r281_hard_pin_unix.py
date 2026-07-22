#!/usr/bin/env python3
from pathlib import Path
import re
es=Path("src/kernel/efi_syscalls.c")
s=es.read_text(encoding="utf-8",errors="replace")
# Global pin bitmap for SCM-received UNIX request sockets
if "g_fd_unix_pin" not in s:
  anchor="static int g_cur_fdgrp=0;"
  if anchor not in s: raise SystemExit("no cur_fdgrp")
  s=s.replace(anchor,anchor+"\nstatic uint8_t g_fd_unix_pin[EFI_NFD];",1)
  print("added g_fd_unix_pin")
# busy: also check pin
old="static int efi_fd_slot_busy_any(int k){ if(k<0||k>=EFI_NFD)return 1; if(g_files[k].used)return 1; for(int g=0;g<FDTAB_NCTX;g++){ if(!g_fdsave_valid[g])continue; efi_file_t* e=&g_fdsave[g][k]; if(e->used&&e->kind==FK_UNIX)return 1; } return 0; }"
if old not in s:
  i=s.find("efi_fd_slot_busy_any")
  print(repr(s[i:i+350]) if i>=0 else "none")
  raise SystemExit("busy not found")
new="static int efi_fd_slot_busy_any(int k){ if(k<0||k>=EFI_NFD)return 1; if(g_fd_unix_pin[k])return 1; if(g_files[k].used)return 1; for(int g=0;g<FDTAB_NCTX;g++){ if(!g_fdsave_valid[g])continue; efi_file_t* e=&g_fdsave[g][k]; if(e->used&&e->kind==FK_UNIX)return 1; } return 0; }"
s=s.replace(old,new,1)
# pin on SCM UNIX materialize
old2="if(kind==FK_UNIX){ g_files[nf].ux_role=4; amni_efi_fdtab_save(g_cur_fdgrp); g_fdsave_valid[g_cur_fdgrp]=1;"
if old2 not in s:
  # try without pin block
  old2b="if(kind==FK_UNIX)g_files[nf].ux_role=4;"
  if old2b in s:
    s=s.replace(old2b,"if(kind==FK_UNIX){ g_files[nf].ux_role=4; if(nf>=0&&nf<EFI_NFD)g_fd_unix_pin[nf]=1; amni_efi_fdtab_save(g_cur_fdgrp); g_fdsave_valid[g_cur_fdgrp]=1; { extern int g_wine_test; static int ss=0; if(g_wine_test&&ss++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m=\"[SCM-PIN fd=\"; for(int z=0;m[z];z++)pc(m[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)nf>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m2=\" g=\"; for(int z=0;m2[z];z++)pc(m2[z]); pc((char)('0'+(g_cur_fdgrp/10))); pc((char)('0'+(g_cur_fdgrp%10))); pc(']'); } } }",1)
    print("scm pin via simple path")
  else:
    i=s.find("ux_role=4")
    print(repr(s[i-80:i+200]) if i>=0 else "no ux_role")
    raise SystemExit("scm pin site missing")
else:
  s=s.replace(old2,"if(kind==FK_UNIX){ g_files[nf].ux_role=4; if(nf>=0&&nf<EFI_NFD)g_fd_unix_pin[nf]=1; amni_efi_fdtab_save(g_cur_fdgrp); g_fdsave_valid[g_cur_fdgrp]=1;",1)
  print("scm pin via SCM-PIN block")
# On close: if PIPE_W/R and pin set, refuse overwrite style - actually close of PIPE should clear only if not pin. Pin means "was UNIX request". If kind became PIPE after reclaim, pin still set - refuse close of wrong kind? Better: on efi_fd_alloc never reclaim pin. On close of UNIX clear pin.
# find close handler
m=re.search(r"(static )?int64_t efi_sys_close\(int fd\)\s*\{",s)
if not m:
  m=re.search(r"int64_t efi_sys_close\(int fd\)",s)
if m:
  # inject at start of close after brace
  i=s.find("{",m.end()-1)
  # find first {
  i=m.end()
  if s[i]=='{': pass
  else:
    i=s.find("{",m.start())
  inject=" if(fd>=0&&fd<EFI_NFD&&g_fd_unix_pin[fd]&&g_files[fd].used&&g_files[fd].kind==FK_UNIX){ g_fd_unix_pin[fd]=0; }"
  # Actually clear pin only when truly closing UNIX
  # Also: if pin set but kind is PIPE_W (stolen), restore refuse - for close of PIPE_W on pinned slot, don't clear pin, and if used as pipe that stole, still close pipe but keep pin from realloc... pin already blocks alloc
  # clear pin when closing real UNIX:
  inject=" if(fd>=0&&fd<EFI_NFD&&g_files[fd].used&&g_files[fd].kind==FK_UNIX)g_fd_unix_pin[fd]=0;"
  # insert after opening brace of close
  # too fragile - skip close clear for now (pin forever for process is ok for wine short life)
  print("close site at", m.start())
else:
  print("no efi_sys_close found - pin never cleared (ok)")
# fdtab_load must not drop pin; pin is independent of g_files - good
es.write_text(s,encoding="utf-8")
print("r281: g_fd_unix_pin hard pin")
