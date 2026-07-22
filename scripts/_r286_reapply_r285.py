from pathlib import Path
p=Path(__file__).resolve().parents[1]/"src/kernel/linuxabi.c"
t=p.read_text(encoding="utf-8",errors="replace")
# ensure from v285-like base
if "case 32: if(mfs_fdok" not in t:
    t=t.replace("#define MFS_N 48","#define MFS_N 128",1)
    oldfs=("static void mfs_fillstat(int ino,uint8_t* b){ for(int i=0;i<144;i++)b[i]=0; "
           "uint32_t mode=g_mfs[ino].is_dir?(040000u|0700u):(0100000u|0600u); "
           "*(uint64_t*)(void*)(b+8)=(uint64_t)(ino+1000); *(uint64_t*)(void*)(b+16)=1; "
           "*(uint32_t*)(void*)(b+24)=mode; "
           "*(uint64_t*)(void*)(b+48)=g_mfs[ino].big?g_mfs[ino].bigsz:g_mfs[ino].size; "
           "*(uint64_t*)(void*)(b+56)=4096; }")
    newfs=("static void mfs_fillstat(int ino,uint8_t* b){ for(int i=0;i<144;i++)b[i]=0; "
           "uint32_t mode=g_mfs[ino].is_dir?(040000u|0700u):(0100000u|0755u); "
           "*(uint64_t*)(void*)(b+0)=1; *(uint64_t*)(void*)(b+8)=(uint64_t)(ino+1000); "
           "*(uint64_t*)(void*)(b+16)=1; *(uint32_t*)(void*)(b+24)=mode; "
           "*(uint64_t*)(void*)(b+48)=g_mfs[ino].big?g_mfs[ino].bigsz:g_mfs[ino].size; "
           "*(uint64_t*)(void*)(b+56)=4096; "
           "*(uint64_t*)(void*)(b+64)=((g_mfs[ino].big?g_mfs[ino].bigsz:g_mfs[ino].size)+4095ull)/4096ull; }")
    if oldfs not in t:
        print("fillstat base missing")
        raise SystemExit(1)
    t=t.replace(oldfs,newfs,1)
    oldc="        case 72: case 73: if(mfs_fdok(a0))return 0; break;\n        case 87: case 263:"
    newc=(
"        case 72: case 73: if(mfs_fdok(a0)){ if(a1==0||a1==1030){ int of=(int)(a0-MFS_FDB); for(int f=0;f<MFS_N;f++) if(!g_mfd[f].used){ g_mfd[f].used=1; g_mfd[f].ino=g_mfd[of].ino; g_mfd[f].pos=g_mfd[of].pos; int64_t rfd=MFS_FDB+f; static int fc=0; if(g_lx_ser&&fc++<40){const char* m=\"\\n[MFS-DUPFD \";while(*m)g_lx_ser(*m++);for(int sh=28;sh>=0;sh-=4){int dd=(int)(((uint32_t)a0>>sh)&0xf);g_lx_ser((char)(dd<10?'0'+dd:'a'+dd-10));}const char* m2=\" ->\";while(*m2)g_lx_ser(*m2++);for(int sh=28;sh>=0;sh-=4){int dd=(int)(((uint32_t)rfd>>sh)&0xf);g_lx_ser((char)(dd<10?'0'+dd:'a'+dd-10));}g_lx_ser(']');} return rfd; } return -24; } return 0; } break;\n"
"        case 32: if(mfs_fdok(a0)){ int of=(int)(a0-MFS_FDB); for(int f=0;f<MFS_N;f++) if(!g_mfd[f].used){ g_mfd[f].used=1; g_mfd[f].ino=g_mfd[of].ino; g_mfd[f].pos=g_mfd[of].pos; int64_t rfd=MFS_FDB+f; static int dc=0; if(g_lx_ser&&dc++<40){const char* m=\"\\n[MFS-DUP \";while(*m)g_lx_ser(*m++);for(int sh=28;sh>=0;sh-=4){int dd=(int)(((uint32_t)a0>>sh)&0xf);g_lx_ser((char)(dd<10?'0'+dd:'a'+dd-10));}const char* m2=\" ->\";while(*m2)g_lx_ser(*m2++);for(int sh=28;sh>=0;sh-=4){int dd=(int)(((uint32_t)rfd>>sh)&0xf);g_lx_ser((char)(dd<10?'0'+dd:'a'+dd-10));}g_lx_ser(']');} return rfd; } return -24; } *h=0; return 0;\n"
"        case 33: case 292: if(mfs_fdok(a0)){ int of=(int)(a0-MFS_FDB); uint64_t want=a1; if(want==(uint64_t)(int64_t)(int)a0)return (int64_t)a0; if(mfs_fdok(want))g_mfd[want-MFS_FDB].used=0; if(want>=MFS_FDB&&(want-MFS_FDB)<MFS_N){ int nf=(int)(want-MFS_FDB); g_mfd[nf].used=1; g_mfd[nf].ino=g_mfd[of].ino; g_mfd[nf].pos=g_mfd[of].pos; return (int64_t)want; } for(int f=0;f<MFS_N;f++) if(!g_mfd[f].used){ g_mfd[f].used=1; g_mfd[f].ino=g_mfd[of].ino; g_mfd[f].pos=g_mfd[of].pos; return (int64_t)(MFS_FDB+f); } return -24; } *h=0; return 0;\n"
"        case 87: case 263:"
    )
    if oldc not in t:
        print("case72 missing")
        raise SystemExit(1)
    t=t.replace(oldc,newc,1)
    print("r285 reapplied")
else:
    print("r285 already present")
# r286: raise FILL cap
if "av++<40&&g_lx_ser" in t:
    t=t.replace("av++<40&&g_lx_ser","av++<10000&&g_lx_ser",1)
    print("FILL cap 10000")
elif "av++<10000&&g_lx_ser" in t:
    print("FILL cap already 10000")
else:
    print("WARN no FILL cap found")
p.write_text(t,encoding="utf-8")
assert "case 32: if(mfs_fdok" in t
assert "MFS_N 128" in t
assert "av++<10000" in t
print("all ok", p.stat().st_size)
