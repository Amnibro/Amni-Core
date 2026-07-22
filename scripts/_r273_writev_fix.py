import pathlib
p=pathlib.Path("src/kernel/linuxabi.c")
s=p.read_text(encoding="utf-8",errors="replace")
old='if(g_lx_api&&g_lx_api->sys_write&&a1){ uint64_t* iov=(uint64_t*)(uintptr_t)a1; int64_t tot=0; for(uint64_t i=0;i<a2;i++){ uint64_t base=iov[2*i],len=iov[2*i+1]; if(len) tot+=(int64_t)g_lx_api->sys_write((int)a0,(const void*)(uintptr_t)base,len); } return tot; } return 0; }'
new='if(g_lx_api&&g_lx_api->sys_write&&a1){ uint64_t* iov=(uint64_t*)(uintptr_t)a1; int64_t tot=0; for(uint64_t i=0;i<a2;i++){ uint64_t base=iov[2*i],len=iov[2*i+1]; if(!len)continue; int64_t wr=(int64_t)g_lx_api->sys_write((int)a0,(const void*)(uintptr_t)base,len); if(wr<0){ if(tot>0)return tot; return wr; } tot+=wr; if((uint64_t)wr<len)return tot; } { extern int g_wine_test; static int wv=0; if(g_wine_test&&tot>0&&a0<32&&wv++<80&&g_lx_ser){ const char* m="[WVV fd="; while(*m)g_lx_ser(*m++); lxhex(a0); const char* m2=" n="; while(*m2)g_lx_ser(*m2++); lxhex(a2); const char* m3=" tot="; while(*m3)g_lx_ser(*m3++); lxhex((uint64_t)tot); g_lx_ser(\']\'); } } return tot; } return 0; }'
if old not in s:
    raise SystemExit("OLD NOT FOUND")
p.write_text(s.replace(old,new,1),encoding="utf-8")
print("writev fixed")
old2='if(g_lx_systrace==1&&g_lx_ser){ g_lx_ser(g_lx_clone_cur?\'R\':\'r\'); lxhex(a0); g_lx_ser(\'=\'); lxhex((uint64_t)(uint32_t)rr); g_lx_ser(\';\'); } return rr; }'
# add reply header dump after successful 0x40 reads on low fds
needle='if(g_lx_systrace==2){ g_lx_rdfd=a0; g_lx_rdsz=a2; g_lx_rdret=rr; }'
if needle not in s and needle not in p.read_text(encoding="utf-8",errors="replace"):
    s=p.read_text(encoding="utf-8",errors="replace")
ins=needle
add='if(g_lx_systrace==2){ g_lx_rdfd=a0; g_lx_rdsz=a2; g_lx_rdret=rr; } { extern int g_wine_test; static int rh=0; if(g_wine_test&&rr==0x40&&a0<16&&a1&&rh++<40&&g_lx_ser){ const uint8_t* b=(const uint8_t*)(uintptr_t)a1; const char* m="[RPL-HDR fd="; while(*m)g_lx_ser(*m++); lxhex(a0); g_lx_ser(\' \'); for(int zi=0;zi<8;zi++){ unsigned v=b[zi]; g_lx_ser("0123456789abcdef"[v>>4]); g_lx_ser("0123456789abcdef"[v&15]); } g_lx_ser(\']\'); } }'
s=p.read_text(encoding="utf-8",errors="replace")
if needle not in s:
    raise SystemExit("needle for RPL-HDR not found")
if "[RPL-HDR" not in s:
    s=s.replace(needle,add,1)
    p.write_text(s,encoding="utf-8")
    print("RPL-HDR added")
else:
    print("RPL-HDR already present")
