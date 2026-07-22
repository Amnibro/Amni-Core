#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/efi_syscalls.c")
s=p.read_text(encoding="utf-8",errors="replace")
old="static int pipe_live(int pi,uint32_t gen){ return pi>=0&&pi<EFI_NPIPE&&g_pipes[pi].used&&gen!=0&&g_pipes[pi].gen==gen; }"
new=(
"static int pipe_live(int pi,uint32_t gen){ if(pi<0||pi>=EFI_NPIPE||!g_pipes[pi].used)return 0; "
"if(gen!=0&&g_pipes[pi].gen!=gen){ extern int g_wine_test; static int pgo=0; "
"if(g_wine_test&&pgo++<80&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; "
"const char* m=\"[PIPE-GEN-MISMATCH pi=\"; for(int z=0;m[z];z++)pc(m[z]); "
"for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)pi>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} "
"const char* m2=\" want=\"; for(int z=0;m2[z];z++)pc(m2[z]); "
"for(int z=12;z>=0;z-=4){int d=(int)((gen>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} "
"const char* m3=\" got=\"; for(int z=0;m3[z];z++)pc(m3[z]); "
"for(int z=12;z>=0;z-=4){int d=(int)((g_pipes[pi].gen>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); } "
"return 1; } return 1; }"
)
if old not in s:
 if "PIPE-GEN-MISMATCH" in s:
  print("already observe mode")
  raise SystemExit(0)
 raise SystemExit("pipe_live pattern missing")
s=s.replace(old,new,1)
p.write_text(s,encoding="utf-8",newline="\n")
print("r261b observe mode ok")
