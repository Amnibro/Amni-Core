from pathlib import Path
import re
p=Path("src/kernel/linuxabi.c")
s=p.read_text(encoding="utf-8",errors="replace")
# After RPL-HDR block, inject pipe avail check for reply_size path
# Find the RPL-HDR block end and append avail log
marker='g_lx_ser(\']\'); } } if(g_lx_systrace==1&&g_lx_ser)'
# current file may have different structure - find RPL-HDR section
idx=s.find("[RPL-HDR fd=")
if idx<0: raise SystemExit("no RPL-HDR")
# find end of that diagnostic block
# look for pattern after rh block
m=re.search(r"if\(g_wine_test&&rr[^;]+RPL-HDR[^;]+g_lx_ser\('\]'\); \} \}", s)
if not m:
    m=re.search(r"if\(g_wine_test&&rr==0x40&&a0<16&&a1&&rh\+\+<40&&g_lx_ser\)\{[^}]+\}\s*\}", s)
if not m:
    # show context
    j=s.find("RPL-HDR")
    print(repr(s[j-100:j+400]))
    raise SystemExit("RPL block regex miss")
# Inject after the RPL block: if rr==0x40 and a1 has reply_size at +4, log pipe avail
inject='''{ extern int g_wine_test; static int av=0; if(g_wine_test&&rr==0x40&&a0>=3&&a0<16&&a1&&av++<40&&g_lx_ser){ const uint8_t* b=(const uint8_t*)(uintptr_t)a1; unsigned rs=*(const unsigned*)(const void*)(b+4); if(rs&&rs<0x1000){ extern int64_t amni_efi_pipe_avail(int); int64_t avl=amni_efi_pipe_avail((int)a0); const char* m="[RPL-AVAIL fd="; while(*m)g_lx_ser(*m++); lxhex(a0); const char* m2=" rs="; while(*m2)g_lx_ser(*m2++); lxhex((uint64_t)rs); const char* m3=" av="; while(*m3)g_lx_ser(*m3++); lxhex((uint64_t)avl); g_lx_ser(\']\'); } } }'''
# place inject right after RPL block
s=s[:m.end()]+inject+s[m.end():]
p.write_text(s,encoding="utf-8")
print("RPL-AVAIL inject ok at", m.end())
# add amni_efi_pipe_avail helper in efi_syscalls if missing
ep=Path("src/kernel/efi_syscalls.c")
es=ep.read_text(encoding="utf-8",errors="replace")
if "amni_efi_pipe_avail" not in es:
    # add after efi_pipe_rd
    ins="static uint64_t efi_pipe_rd(int pi,uint8_t* d,uint64_t len)"
    i=es.find(ins)
    if i<0: raise SystemExit("pipe_rd not found")
    # find end of function - next static
    j=es.find("\nstatic ", i+10)
    helper="int64_t amni_efi_pipe_avail(int fd){ if(fd<0||fd>=EFI_NFD||!g_files[fd].used)return -1; int k=g_files[fd].kind; int pi=-1; if(k==FK_PIPE_R)pi=g_files[fd].pipe_idx; else if(k==FK_UNIX)pi=(int)g_files[fd].evcount; else return -2; if(pi<0||pi>=EFI_NPIPE||!g_pipes[pi].used)return -3; return (int64_t)(g_pipes[pi].wpos-g_pipes[pi].rpos); }\n"
    es=es[:j]+helper+es[j:]
    ep.write_text(es,encoding="utf-8")
    print("amni_efi_pipe_avail added")
else:
    print("avail already exists")
