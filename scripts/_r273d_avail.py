from pathlib import Path
p=Path("src/kernel/linuxabi.c")
s=p.read_text(encoding="utf-8",errors="replace")
needle="g_lx_ser(']'); } } if(g_lx_systrace==1&&g_lx_ser){ g_lx_ser(g_lx_clone_cur?'R':'r');"
if needle not in s:
    i=s.find("RPL-HDR")
    print(repr(s[i:i+500]))
    raise SystemExit("needle miss")
inject=(
"g_lx_ser(']'); } } "
"{ extern int g_wine_test; static int av=0; if(g_wine_test&&rr==0x40&&a0>=3&&a0<16&&a1&&av++<40&&g_lx_ser){ "
"const uint8_t* b=(const uint8_t*)(uintptr_t)a1; unsigned rs=*(const unsigned*)(const void*)(b+4); "
"if(rs&&rs<0x1000u){ extern int64_t amni_efi_pipe_avail(int); int64_t avl=amni_efi_pipe_avail((int)a0); "
"const char* m=\"[RPL-AVAIL fd=\"; while(*m)g_lx_ser(*m++); lxhex(a0); "
"const char* m2=\" rs=\"; while(*m2)g_lx_ser(*m2++); lxhex((uint64_t)rs); "
"const char* m3=\" av=\"; while(*m3)g_lx_ser(*m3++); lxhex((uint64_t)avl); g_lx_ser(']'); } } } "
"if(g_lx_systrace==1&&g_lx_ser){ g_lx_ser(g_lx_clone_cur?'R':'r');"
)
s=s.replace(needle,inject,1)
p.write_text(s,encoding="utf-8")
print("RPL-AVAIL injected")
ep=Path("src/kernel/efi_syscalls.c")
es=ep.read_text(encoding="utf-8",errors="replace")
if "amni_efi_pipe_avail" not in es:
    j=es.find("\nstatic ", es.find("static uint64_t efi_pipe_rd"))
    if j<0: raise SystemExit("no insert point")
    helper=("int64_t amni_efi_pipe_avail(int fd){ if(fd<0||fd>=EFI_NFD||!g_files[fd].used)return -1; "
            "int k=g_files[fd].kind; int pi=-1; if(k==FK_PIPE_R)pi=g_files[fd].pipe_idx; "
            "else if(k==FK_UNIX)pi=(int)g_files[fd].evcount; else return -2; "
            "if(pi<0||pi>=EFI_NPIPE||!g_pipes[pi].used)return -3; "
            "return (int64_t)(g_pipes[pi].wpos-g_pipes[pi].rpos); }\n")
    es=es[:j]+"\n"+helper+es[j:]
    ep.write_text(es,encoding="utf-8")
    print("avail helper added")
else:
    print("avail exists")
