#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/efi_syscalls.c")
s=p.read_text(encoding="utf-8",errors="replace")
old=("if(k==FK_UNIX){ int pr=(int)e.evcount; int connected=(e.pipe_idx>=0&&e.pipe_idx<EFI_NPIPE&&pr>=0&&pr<EFI_NPIPE&&e.pipe_idx!=pr); "
"if(connected){ for(unsigned z=0;z<sizeof(e);z++)((uint8_t*)&e)[z]=0; } else { "
"(e.pipe_idx>=0&&e.pipe_idx<EFI_NPIPE)?(g_pipes[e.pipe_idx].refs++,0):0; (pr>=0&&pr<EFI_NPIPE)?(g_pipes[pr].refs++,0):0; } }")
new=("if(k==FK_UNIX){ int pr=(int)e.evcount; int connected=(e.pipe_idx>=0&&e.pipe_idx<EFI_NPIPE&&pr>=0&&pr<EFI_NPIPE&&e.pipe_idx!=pr); "
"if(connected){ int pair=0; for(int j=0;j<EFI_NFD;j++){ if(j==i||!g_files[j].used||g_files[j].kind!=FK_UNIX)continue; "
"if(g_files[j].pipe_idx==pr&&(int)g_files[j].evcount==e.pipe_idx){ pair=1; break; } } "
"if(pair){ (e.pipe_idx>=0&&e.pipe_idx<EFI_NPIPE)?(g_pipes[e.pipe_idx].refs++,0):0; "
"(pr>=0&&pr<EFI_NPIPE)?(g_pipes[pr].refs++,0):0; "
"{ extern int g_wine_test; static int sp=0; if(g_wine_test&&sp++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ "
"void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m=\"[FORK-KEEP-PAIR fd=\"; for(int z=0;m[z];z++)pc(m[z]); "
"for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)i>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); } } "
"} else { for(unsigned z=0;z<sizeof(e);z++)((uint8_t*)&e)[z]=0; } "
"} else { (e.pipe_idx>=0&&e.pipe_idx<EFI_NPIPE)?(g_pipes[e.pipe_idx].refs++,0):0; "
"(pr>=0&&pr<EFI_NPIPE)?(g_pipes[pr].refs++,0):0; } }")
if old not in s:
 raise SystemExit("fdtab_fork FK_UNIX pattern missing")
s=s.replace(old,new,1)
old2=("if(of<0||of>=EFI_NFD||!g_files[of].used)continue;")
new2=("if(of>=0&&of<3&&!g_files[of].used){ g_files[of].used=1; g_files[of].kind=FK_FILE; g_files[of].data=0; "
"g_files[of].size=0; g_files[of].cap=0; g_files[of].pipe_idx=-1; g_files[of].evcount=0; g_files[of].cloexec=0; "
"{ extern int g_wine_test; static int st=0; if(g_wine_test&&st++<20&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ "
"void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m=\"[SCM-STDIO-MAT fd=\"; for(int z=0;m[z];z++)pc(m[z]); "
"pc((char)('0'+of)); pc(']'); } } } if(of<0||of>=EFI_NFD||!g_files[of].used)continue;")
if old2 not in s:
 raise SystemExit("scm ofd skip pattern missing")
s=s.replace(old2,new2,1)
p.write_text(s,encoding="utf-8",newline="\n")
print("brace", s.count("{")-s.count("}"))
print("FORK-KEEP-PAIR", "FORK-KEEP-PAIR" in s)
print("SCM-STDIO-MAT", "SCM-STDIO-MAT" in s)
