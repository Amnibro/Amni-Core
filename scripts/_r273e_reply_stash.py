from pathlib import Path
ep=Path("src/kernel/efi_syscalls.c")
es=ep.read_text(encoding="utf-8",errors="replace")
if "g_reply_stash" not in es:
    # add stash state near pipes
    mark="#define EFI_PIPE_CAP 65536u"
    if mark not in es: raise SystemExit("PIPE_CAP missing")
    extra=(
"static struct { int fd; unsigned n; uint8_t b[256]; } g_reply_stash;\n"
"static void reply_stash_clear(void){ g_reply_stash.fd=-1; g_reply_stash.n=0; }\n"
"static void reply_stash_put(int fd,const uint8_t* p,unsigned n){ if(fd<0||!p||!n||n>256)return; g_reply_stash.fd=fd; g_reply_stash.n=n; for(unsigned i=0;i<n;i++)g_reply_stash.b[i]=p[i]; }\n"
"static int64_t reply_stash_take(int fd,void* buf,uint64_t len){ if(g_reply_stash.fd!=fd||!g_reply_stash.n||!buf||!len)return 0; unsigned n=g_reply_stash.n; if(n>len)n=(unsigned)len; uint8_t* d=(uint8_t*)buf; for(unsigned i=0;i<n;i++)d[i]=g_reply_stash.b[i]; if(n<g_reply_stash.n){ for(unsigned i=0;i<g_reply_stash.n-n;i++)g_reply_stash.b[i]=g_reply_stash.b[i+n]; g_reply_stash.n-=n; } else { g_reply_stash.fd=-1; g_reply_stash.n=0; } return (int64_t)n; }\n"
    )
    es=es.replace(mark, mark+"\n"+extra, 1)
    # init clear in a known init path - just static zero is fine (fd=0 bad). Force fd=-1 via first use.
    es=es.replace("static struct { int fd; unsigned n; uint8_t b[256]; } g_reply_stash;",
                   "static struct { int fd; unsigned n; uint8_t b[256]; } g_reply_stash={.fd=-1};",1)
    ep.write_text(es,encoding="utf-8")
    print("stash structs added")
else:
    print("stash exists")
# Hook efi_sys_read for pipes - need find the read function
# Actually hook in linuxabi case 0 is cleaner
lp=Path("src/kernel/linuxabi.c")
s=lp.read_text(encoding="utf-8",errors="replace")
# After RPL-AVAIL block, if av>=rs, drain rs into stash via sys_read
needle="const char* m3=\" av=\"; while(*m3)g_lx_ser(*m3++); lxhex((uint64_t)avl); g_lx_ser(']'); } } }"
if needle not in s:
    # try without escapes as in file
    needle2='const char* m3=" av="; while(*m3)g_lx_ser(*m3++); lxhex((uint64_t)avl); g_lx_ser(\']\'); } } }'
    if needle2 not in s:
        i=s.find("RPL-AVAIL")
        print(repr(s[i:i+300]) if i>=0 else "no avail")
        raise SystemExit("avail needle miss")
    needle=needle2
inject=(
'const char* m3=" av="; while(*m3)g_lx_ser(*m3++); lxhex((uint64_t)avl); g_lx_ser(\']\'); '
'if(avl>=(int64_t)rs&&rs>0&&rs<=256){ uint8_t tmp[256]; int64_t got=(g_lx_api&&g_lx_api->sys_read)?(int64_t)g_lx_api->sys_read((int)a0,tmp,rs):0; '
'if(got==(int64_t)rs){ extern void reply_stash_put(int,const uint8_t*,unsigned); reply_stash_put((int)a0,tmp,(unsigned)rs); '
'const char* ms="[RPL-STASH n="; while(*ms)g_lx_ser(*ms++); lxhex((uint64_t)rs); g_lx_ser(\']\'); } } } } }'
)
s=s.replace(needle,inject,1)
# at start of case 0, try stash take first
old0="case 0: { int64_t rr=(g_lx_api&&g_lx_api->sys_read)?(int64_t)g_lx_api->sys_read((int)a0,(void*)(uintptr_t)a1,a2):0;"
new0=("case 0: { int64_t rr=0; { extern int64_t reply_stash_take(int,void*,uint64_t); "
      "int64_t st=reply_stash_take((int)a0,(void*)(uintptr_t)a1,a2); "
      "if(st>0){ rr=st; { extern int g_wine_test; static int stl=0; if(g_wine_test&&stl++<40&&g_lx_ser){ "
      "const char* m=\"[RPL-TAKE fd=\"; while(*m)g_lx_ser(*m++); lxhex(a0); const char* m2=\" n=\"; while(*m2)g_lx_ser(*m2++); lxhex((uint64_t)st); g_lx_ser(']'); } } "
      "goto lx_read_done; } } "
      "rr=(g_lx_api&&g_lx_api->sys_read)?(int64_t)g_lx_api->sys_read((int)a0,(void*)(uintptr_t)a1,a2):0;")
if old0 not in s: raise SystemExit("case 0 miss")
s=s.replace(old0,new0,1)
# add label before return of case 0
oldret="if(g_lx_systrace==1&&g_lx_ser){ g_lx_ser(g_lx_clone_cur?'R':'r'); lxhex(a0); g_lx_ser('='); lxhex((uint64_t)(uint32_t)rr); g_lx_ser(';'); } return rr; }\n        case 60:"
# may already have been modified - find return rr for case 0
if "lx_read_done:" not in s:
    # insert label before the final systrace+return of case 0
    marker="if(g_lx_systrace==1&&g_lx_ser){ g_lx_ser(g_lx_clone_cur?'R':'r'); lxhex(a0); g_lx_ser('='); lxhex((uint64_t)(uint32_t)rr); g_lx_ser(';'); } return rr; }"
    # only first occurrence after case 0
    i=s.find("case 0:")
    j=s.find(marker, i)
    if j<0: raise SystemExit("return marker miss")
    s=s[:j]+"lx_read_done: "+s[j:]
lp=Path("src/kernel/linuxabi.c")
lp.write_text(s,encoding="utf-8")
# export stash funcs - they're in efi_syscalls.c need non-static
es=ep.read_text(encoding="utf-8",errors="replace")
es=es.replace("static void reply_stash_put","void reply_stash_put",1)
es=es.replace("static int64_t reply_stash_take","int64_t reply_stash_take",1)
ep.write_text(es,encoding="utf-8")
print("stash hook ok")
