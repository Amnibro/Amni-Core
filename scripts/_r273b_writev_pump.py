from pathlib import Path
import re
p=Path("src/kernel/linuxabi.c")
s=p.read_text(encoding="utf-8",errors="replace")
old="if(g_lx_api&&g_lx_api->sys_write&&a1){ uint64_t* iov=(uint64_t*)(uintptr_t)a1; int64_t tot=0; for(uint64_t i=0;i<a2;i++){ uint64_t base=iov[2*i],len=iov[2*i+1]; if(!len)continue; int64_t wr=(int64_t)g_lx_api->sys_write((int)a0,(const void*)(uintptr_t)base,len); if(wr<0){ if(tot>0)return tot; return wr; } tot+=wr; if((uint64_t)wr<len)return tot; }"
new="if(g_lx_api&&g_lx_api->sys_write&&a1){ uint64_t* iov=(uint64_t*)(uintptr_t)a1; int64_t tot=0; for(uint64_t i=0;i<a2;i++){ uint64_t base=iov[2*i],len=iov[2*i+1]; if(!len)continue; uint64_t off=0; while(off<len){ int64_t wr=(int64_t)g_lx_api->sys_write((int)a0,(const void*)(uintptr_t)(base+off),len-off); if(wr==-11){ int wit=0; while(wr==-11&&wit++<2000){ if(g_lx_clone_cur){ for(int pz=0;pz<LX_NTH;pz++){ if(!lx_run_one())break; } } else { for(int pz=0;pz<8;pz++)amni_linux_pump_threads(); } wr=(int64_t)g_lx_api->sys_write((int)a0,(const void*)(uintptr_t)(base+off),len-off); } if(wr==-11){ if(tot+(int64_t)off>0)return tot+(int64_t)off; return -11; } } if(wr<0){ if(tot+(int64_t)off>0)return tot+(int64_t)off; return wr; } if(wr==0){ if(tot+(int64_t)off>0)return tot+(int64_t)off; return 0; } off+=(uint64_t)wr; } tot+=(int64_t)len; }"
if old not in s:
    raise SystemExit("writev chunk not found")
s=s.replace(old,new,1)
m=re.search(r"\{ extern int g_wine_test; static int rh=0; if\(g_wine_test&&rr==0x40&&a0<16&&a1&&rh\+\+<40&&g_lx_ser\)\{ const uint8_t\* b=\(const uint8_t\*\)\(uintptr_t\)a1; const char\* m=\"\[RPL-HDR fd=\"; while\(\*m\)g_lx_ser\(\*m\+\+\); lxhex\(a0\); g_lx_ser\(' '\); for\(int zi=0;zi<8;zi\+\+\)\{ unsigned v=b\[zi\]; g_lx_ser\(\"0123456789abcdef\"\[v>>4\]\); g_lx_ser\(\"0123456789abcdef\"\[v&15\]\); \} g_lx_ser\('\]'\); \} \}", s)
if not m:
    # try already-expanded
    if "RPL-HDR fd=" in s and "rr>0&&rr<=0x100" in s:
        print("RPL already expanded")
    else:
        raise SystemExit("RPL pattern not found")
else:
    new2='{ extern int g_wine_test; static int rh=0; if(g_wine_test&&rr>0&&rr<=0x100&&a0<16&&a1&&rh++<80&&g_lx_ser){ const uint8_t* b=(const uint8_t*)(uintptr_t)a1; const char* m="[RPL-HDR fd="; while(*m)g_lx_ser(*m++); lxhex(a0); const char* m2=" n="; while(*m2)g_lx_ser(*m2++); lxhex((uint64_t)rr); g_lx_ser(\' \'); unsigned n8=(unsigned)(rr<8?rr:8); for(unsigned zi=0;zi<n8;zi++){ unsigned v=b[zi]; g_lx_ser("0123456789abcdef"[v>>4]); g_lx_ser("0123456789abcdef"[v&15]); } g_lx_ser(\']\'); } }'
    s=s[:m.start()]+new2+s[m.end():]
    print("RPL expanded")
p.write_text(s,encoding="utf-8")
print("writev pump ok")
