from pathlib import Path
p=Path(r'C:\Users\antho\Documents\ai\Amni-Core\src\kernel\linuxabi.c')
t=p.read_text(encoding='utf-8',errors='replace')
old46=(
'case 46: { if(!a1||!g_lx_api||!g_lx_api->sys_sendto)return -38; uint8_t* m=(uint8_t*)(uintptr_t)a1; '
'uint64_t iovp=*(uint64_t*)(void*)(m+16),iovn=*(uint64_t*)(void*)(m+24); if(!iovp||!iovn)return -14; '
'uint8_t* iov=(uint8_t*)(uintptr_t)iovp; uint64_t name=*(uint64_t*)(void*)(m+0); int64_t tot=0; '
'for(uint64_t i=0;i<iovn;i++){ uint64_t base=*(uint64_t*)(void*)(iov+16*i+0),blen=*(uint64_t*)(void*)(iov+16*i+8); '
'if(!blen)continue; int64_t r=g_lx_api->sys_sendto((int)a0,(const void*)(uintptr_t)base,blen,(i==0)?(const void*)(uintptr_t)name:0); '
'if(r<0){ if(tot>0)break; return r; } tot+=r; if((uint64_t)r<blen)break; } '
'{ uint64_t cmsg=*(uint64_t*)(void*)(m+32),cmsglen=*(uint64_t*)(void*)(m+40); if(cmsg&&cmsglen>=20){ '
'extern void amni_efi_scm_send(int,const int*,int); uint8_t* c=(uint8_t*)(uintptr_t)cmsg; '
'uint64_t clen=*(uint64_t*)(void*)(c+0); int lvl=*(int*)(void*)(c+8),typ=*(int*)(void*)(c+12); '
'if(lvl==1&&typ==1&&clen>=20){ int nfd=(int)((clen-16)/4); if(nfd>4)nfd=4; int fds[4]; '
'for(int k=0;k<nfd;k++)fds[k]=*(int*)(void*)(c+16+4*k); amni_efi_scm_send((int)a0,fds,nfd); } } } return tot; }'
)
new46=(
'case 46: { if(!a1||!g_lx_api||!g_lx_api->sys_sendto)return -38; uint8_t* m=(uint8_t*)(uintptr_t)a1; '
'uint64_t iovp=*(uint64_t*)(void*)(m+16),iovn=*(uint64_t*)(void*)(m+24); if(!iovp||!iovn)return -14; '
'uint8_t* iov=(uint8_t*)(uintptr_t)iovp; uint64_t name=*(uint64_t*)(void*)(m+0); int64_t tot=0; int full=1; '
'uint64_t want=0; for(uint64_t i=0;i<iovn;i++)want+=*(uint64_t*)(void*)(iov+16*i+8); '
'for(uint64_t i=0;i<iovn;i++){ uint64_t base=*(uint64_t*)(void*)(iov+16*i+0),blen=*(uint64_t*)(void*)(iov+16*i+8); '
'if(!blen)continue; uint64_t off=0; while(off<blen){ int64_t r=g_lx_api->sys_sendto((int)a0,(const void*)(uintptr_t)(base+off),blen-off,(i==0&&off==0)?(const void*)(uintptr_t)name:0); '
'if(r==-11||r==0){ extern int amni_efi_fd_blocking(int); if(amni_efi_fd_blocking((int)a0)){ int it=0; while((r==-11||r==0)&&it++<6000){ if(g_lx_clone_cur)lx_park(); else amni_linux_pump_threads(); r=g_lx_api->sys_sendto((int)a0,(const void*)(uintptr_t)(base+off),blen-off,0); } } } '
'if(r<0){ if(tot>0){ full=0; break; } return r; } if(r==0){ full=0; break; } tot+=r; off+=(uint64_t)r; } if(off<blen){ full=0; break; } } '
'{ uint64_t cmsg=*(uint64_t*)(void*)(m+32),cmsglen=*(uint64_t*)(void*)(m+40); if(cmsg&&cmsglen>=20){ '
'extern void amni_efi_scm_send(int,const int*,int); uint8_t* c=(uint8_t*)(uintptr_t)cmsg; '
'uint64_t clen=*(uint64_t*)(void*)(c+0); int lvl=*(int*)(void*)(c+8),typ=*(int*)(void*)(c+12); '
'if(lvl==1&&typ==1&&clen>=20){ int nfd=(int)((clen-16)/4); if(nfd>16)nfd=16; int fds[16]; '
'for(int k=0;k<nfd;k++)fds[k]=*(int*)(void*)(c+16+4*k); '
'if(full&&(uint64_t)tot==want){ amni_efi_scm_send((int)a0,fds,nfd); '
'{ extern int g_wine_test; static int ss=0; if(g_wine_test&&ss++<80&&g_lx_ser){ const char* m2="[SVMSG-SCM fd="; while(*m2)g_lx_ser(*m2++); lxhex((uint64_t)(uint32_t)a0); const char* m3=" tot="; while(*m3)g_lx_ser(*m3++); lxhex((uint64_t)tot); const char* m4=" nfd="; while(*m4)g_lx_ser(*m4++); lxhex((uint64_t)(uint32_t)nfd); g_lx_ser(\']\'); } } } '
'else { extern int g_wine_test; static int sp=0; if(g_wine_test&&sp++<20&&g_lx_ser){ const char* m2="[SVMSG-SCM-DROP tot="; while(*m2)g_lx_ser(*m2++); lxhex((uint64_t)tot); const char* m3=" want="; while(*m3)g_lx_ser(*m3++); lxhex(want); g_lx_ser(\']\'); } } } } } return tot; }'
)
assert t.count(old46)==1, 'case46 not unique or missing'
t=t.replace(old46,new46,1)
# also widen scm_recv nfd in case 47 from 4 to 16
old47fds='int fds[4]; int nfd=amni_efi_scm_recv((int)a0,fds,4);'
new47fds='int fds[16]; int nfd=amni_efi_scm_recv((int)a0,fds,16);'
assert t.count(old47fds)==1
t=t.replace(old47fds,new47fds,1)
p.write_text(t,encoding='utf-8')
print('linuxabi case46/47 patched', 'SVMSG-SCM' in t, t.count('fds[16]'))
