from pathlib import Path
p=Path(r'C:\Users\antho\Documents\ai\Amni-Core\src\kernel\efi_syscalls.c')
t=p.read_text(encoding='utf-8',errors='replace')
old_struct='int scm[4]; int scmn; int shutwr; uint64_t scmpos[4]; int scm_kind[4]; int scm_pidx[4]; uint64_t scm_evc[4]; uint64_t scm_data[4]; uint64_t scm_size[4]; uint64_t scm_cap[4];'
new_struct='int scm[16]; int scmn; int shutwr; uint64_t scmpos[16]; int scm_kind[16]; int scm_pidx[16]; uint64_t scm_evc[16]; uint64_t scm_data[16]; uint64_t scm_size[16]; uint64_t scm_cap[16];'
assert t.count(old_struct)==1, t.count(old_struct)
t=t.replace(old_struct,new_struct,1)
old_lim='if(g_pipes[pi].scmn>=4)break;'
new_lim=(
'if(g_pipes[pi].scmn>=16){ extern int g_wine_test; static int so=0; '
'if(g_wine_test&&so++<20&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; '
'const char* m="[SCM-OVF pi="; for(int z=0;m[z];z++)pc(m[z]); '
'for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)pi>>z)&0xf);pc((char)(d<10?\'0\'+d:\'a\'+d-10));} '
'const char* m2=" nfd="; for(int z=0;m2[z];z++)pc(m2[z]); pc((char)(\'0\'+(nfd>9?9:nfd))); pc(\']\'); } break; }'
)
assert t.count(old_lim)==1
t=t.replace(old_lim,new_lim,1)
needle='void amni_efi_scm_send(int fd, const int* fds, int nfd){'
idx=t.find(needle)
assert idx>0
mark='if(pi<0||pi>=EFI_NPIPE||!g_pipes[pi].used)return;'
mi=t.find(mark, idx)
assert mi>0
insert_at=mi+len(mark)
diag=(
' { extern int g_wine_test; static int sq=0; '
'if(g_wine_test&&sq++<80&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; '
'const char* m="[SCM-Q fd="; for(int z=0;m[z];z++)pc(m[z]); '
'for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)fd>>z)&0xf);pc((char)(d<10?\'0\'+d:\'a\'+d-10));} '
'const char* m2=" pi="; for(int z=0;m2[z];z++)pc(m2[z]); '
'for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)pi>>z)&0xf);pc((char)(d<10?\'0\'+d:\'a\'+d-10));} '
'const char* m3=" nfd="; for(int z=0;m3[z];z++)pc(m3[z]); pc((char)(\'0\'+(nfd>9?9:nfd))); '
'const char* m4=" scmn="; for(int z=0;m4[z];z++)pc(m4[z]); pc((char)(\'0\'+(g_pipes[pi].scmn>9?9:g_pipes[pi].scmn))); '
'const char* m5=" wpos="; for(int z=0;m5[z];z++)pc(m5[z]); '
'for(int z=16;z>=0;z-=4){int d=(int)((g_pipes[pi].wpos>>z)&0xf);pc((char)(d<10?\'0\'+d:\'a\'+d-10));} pc(\']\'); } }'
)
t=t[:insert_at]+diag+t[insert_at:]
oldn='int n=0; while(n<max && g_pipes[pi].scmn>0'
assert t.count(oldn)==1
t=t.replace(oldn,'int n=0; int scmn0=g_pipes[pi].scmn; while(n<max && g_pipes[pi].scmn>0',1)
oldret='return n; } /* round 247'
newret=(
'{ extern int g_wine_test; static int sr=0; '
'if(g_wine_test&&n>0&&sr++<80&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; '
'const char* m="[SCM-R fd="; for(int z=0;m[z];z++)pc(m[z]); '
'for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)fd>>z)&0xf);pc((char)(d<10?\'0\'+d:\'a\'+d-10));} '
'const char* m2=" pi="; for(int z=0;m2[z];z++)pc(m2[z]); '
'for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)pi>>z)&0xf);pc((char)(d<10?\'0\'+d:\'a\'+d-10));} '
'const char* m3=" n="; for(int z=0;m3[z];z++)pc(m3[z]); pc((char)(\'0\'+(n>9?9:n))); '
'const char* m4=" scmn0="; for(int z=0;m4[z];z++)pc(m4[z]); pc((char)(\'0\'+(scmn0>9?9:scmn0))); '
'const char* m5=" rpos="; for(int z=0;m5[z];z++)pc(m5[z]); '
'for(int z=16;z>=0;z-=4){int d=(int)((g_pipes[pi].rpos>>z)&0xf);pc((char)(d<10?\'0\'+d:\'a\'+d-10));} pc(\']\'); } } '
'return n; } /* round 247'
)
assert t.count(oldret)==1
t=t.replace(oldret,newret,1)
p.write_text(t,encoding='utf-8')
print('OK scm16', t.count('scm[16]'), 'ovf', t.count('SCM-OVF'), 'Q', t.count('[SCM-Q'), 'R', t.count('[SCM-R'))
