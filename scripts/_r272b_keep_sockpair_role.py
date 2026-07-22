#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/efi_syscalls.c")
s=p.read_text(encoding="utf-8",errors="replace")
old=("if(connected){ int pair=0; for(int j=0;j<EFI_NFD;j++){ if(j==i||!g_files[j].used||g_files[j].kind!=FK_UNIX)continue; "
"if(g_files[j].pipe_idx==pr&&(int)g_files[j].evcount==e.pipe_idx){ pair=1; break; } } "
"if(pair){ (e.pipe_idx>=0&&e.pipe_idx<EFI_NPIPE)?(g_pipes[e.pipe_idx].refs++,0):0; "
"(pr>=0&&pr<EFI_NPIPE)?(g_pipes[pr].refs++,0):0; "
"{ extern int g_wine_test; static int sp=0; if(g_wine_test&&sp++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ "
"void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m=\"[FORK-KEEP-PAIR fd=\"; for(int z=0;m[z];z++)pc(m[z]); "
"for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)i>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); } } "
"} else { for(unsigned z=0;z<sizeof(e);z++)((uint8_t*)&e)[z]=0; } ")
new=("if(connected){ int pair=0; for(int j=0;j<EFI_NFD;j++){ if(j==i||!g_files[j].used||g_files[j].kind!=FK_UNIX)continue; "
"if(g_files[j].pipe_idx==pr&&(int)g_files[j].evcount==e.pipe_idx){ pair=1; break; } } "
"if(!pair&&e.ux_role==1)pair=1; "
"if(pair){ (e.pipe_idx>=0&&e.pipe_idx<EFI_NPIPE)?(g_pipes[e.pipe_idx].refs++,0):0; "
"(pr>=0&&pr<EFI_NPIPE)?(g_pipes[pr].refs++,0):0; "
"{ extern int g_wine_test; static int sp=0; if(g_wine_test&&sp++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ "
"void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m=\"[FORK-KEEP-PAIR fd=\"; for(int z=0;m[z];z++)pc(m[z]); "
"for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)i>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} "
"pc('r'); pc((char)('0'+(e.ux_role%10))); pc(']'); } } "
"} else { for(unsigned z=0;z<sizeof(e);z++)((uint8_t*)&e)[z]=0; } ")
if old not in s:
 raise SystemExit("pattern missing")
s=s.replace(old,new,1)
p.write_text(s,encoding="utf-8",newline="\n")
print("brace", s.count("{")-s.count("}"))
print("ux_role", "ux_role==1" in s)
