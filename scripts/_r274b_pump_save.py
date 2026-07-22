from pathlib import Path
p=Path("src/kernel/linuxabi.c")
s=p.read_text(encoding="utf-8",errors="replace")
old="while(rr==-11&&it++<20000){ if(g_lx_clone_cur){ lx_park(); } else { for(int pz=0;pz<8;pz++)amni_linux_pump_threads(); } rr=g_lx_api->sys_read((int)a0,(void*)(uintptr_t)a1,a2);"
new=("while(rr==-11&&it++<20000){ if(g_lx_clone_cur){ "
     "uint64_t _sr=g_lx_ret_rip,_sp=g_lx_guest_rsp,_sf=g_lx_flags,_s0=g_lx_a0,_s1=g_lx_a1,_s2=g_lx_a2,_s3=g_lx_a3,_s4=g_lx_a4,_s5=g_lx_a5,_sn=g_lx_nr; "
     "int _si=g_lx_cur_idx; amni_jmpbuf_t* _sc=g_lx_clone_cur; "
     "for(int pz=0;pz<LX_NTH;pz++){ if(!lx_run_one())break; } "
     "g_lx_ret_rip=_sr;g_lx_guest_rsp=_sp;g_lx_flags=_sf;g_lx_a0=_s0;g_lx_a1=_s1;g_lx_a2=_s2;g_lx_a3=_s3;g_lx_a4=_s4;g_lx_a5=_s5;g_lx_nr=_sn;g_lx_cur_idx=_si;g_lx_clone_cur=_sc; "
     "} else { for(int pz=0;pz<8;pz++)amni_linux_pump_threads(); } "
     "rr=g_lx_api->sys_read((int)a0,(void*)(uintptr_t)a1,a2);")
if old not in s:
    raise SystemExit("read loop not found: "+s[s.find("while(rr==-11"):s.find("while(rr==-11")+120])
s=s.replace(old,new,1)
oldw="while(wr==-11&&wit++<20000){ if(g_lx_clone_cur){ lx_park(); } else { for(int pz=0;pz<8;pz++)amni_linux_pump_threads(); } wr=(g_lx_api&&g_lx_api->sys_write)?(int64_t)g_lx_api->sys_write((int)a0,(const void*)(uintptr_t)a1,a2):(int64_t)a2; }"
neww=("while(wr==-11&&wit++<20000){ if(g_lx_clone_cur){ "
      "uint64_t _sr=g_lx_ret_rip,_sp=g_lx_guest_rsp,_sf=g_lx_flags,_s0=g_lx_a0,_s1=g_lx_a1,_s2=g_lx_a2,_s3=g_lx_a3,_s4=g_lx_a4,_s5=g_lx_a5,_sn=g_lx_nr; "
      "int _si=g_lx_cur_idx; amni_jmpbuf_t* _sc=g_lx_clone_cur; "
      "for(int pz=0;pz<LX_NTH;pz++){ if(!lx_run_one())break; } "
      "g_lx_ret_rip=_sr;g_lx_guest_rsp=_sp;g_lx_flags=_sf;g_lx_a0=_s0;g_lx_a1=_s1;g_lx_a2=_s2;g_lx_a3=_s3;g_lx_a4=_s4;g_lx_a5=_s5;g_lx_nr=_sn;g_lx_cur_idx=_si;g_lx_clone_cur=_sc; "
      "} else { for(int pz=0;pz<8;pz++)amni_linux_pump_threads(); } "
      "wr=(g_lx_api&&g_lx_api->sys_write)?(int64_t)g_lx_api->sys_write((int)a0,(const void*)(uintptr_t)a1,a2):(int64_t)a2; }")
if oldw not in s:
    raise SystemExit("write loop not found")
s=s.replace(oldw,neww,1)
# Nuclear: after stash, also write into reply_data and leave rs=4; force fill so even without TAKE machines are there, and zero rs so wait_reply skips second read, then write rs back as 4... 
# Better nuclear: after stash put, fill reply_data from tmp and set a flag that wine_server_reply_size path gets 4 via keeping rs.
# Actually: fill reply_data + set rs=0 to skip second read, then overwrite the halfword count by setting rs=4 AFTER... can't.
# Do fill reply_data + keep rs + rely on pump-save for TAKE to happen.
old_stash='if(got==(int64_t)rs){ extern void reply_stash_put(int,const uint8_t*,unsigned); reply_stash_put((int)a0,tmp,(unsigned)rs); const char* ms="[RPL-STASH n="; while(*ms)g_lx_ser(*ms++); lxhex((uint64_t)rs); g_lx_ser(\']\'); }'
if old_stash not in s:
    # try find
    i=s.find("reply_stash_put")
    print(repr(s[i:i+250]))
    raise SystemExit("stash put not found")
new_stash=('if(got==(int64_t)rs){ extern void reply_stash_put(int,const uint8_t*,unsigned); reply_stash_put((int)a0,tmp,(unsigned)rs); '
           'void* rd=*(void**)(void*)((char*)(uintptr_t)a1+72); '
           'if(rd){ unsigned char* d=(unsigned char*)rd; for(unsigned zi=0;zi<rs;zi++)d[zi]=tmp[zi]; '
           'const char* mf="[RPL-FILL rd="; while(*mf)g_lx_ser(*mf++); lxhex((uint64_t)(uintptr_t)rd); g_lx_ser(\']\'); } '
           'const char* ms="[RPL-STASH n="; while(*ms)g_lx_ser(*ms++); lxhex((uint64_t)rs); g_lx_ser(\']\'); }')
s=s.replace(old_stash,new_stash,1)
p.write_text(s,encoding="utf-8")
print("r274b pump-save + RPL-FILL ok")
