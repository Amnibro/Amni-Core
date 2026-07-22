#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/efi_syscalls.c")
s=p.read_text(encoding="utf-8",errors="replace")
if "unix_peer_poison" in s:
 print("already applied")
 raise SystemExit(0)
old_t="typedef struct { int used; int writing; int isdir; int kind; int mmaped; uint64_t evcount; int pipe_idx; uint32_t pipe_gen; uint32_t pipe_gen2; uint8_t* data; uint64_t size; uint64_t pos; uint64_t cap; int nb; int cloexec; efi_char16_t wpath[128]; } efi_file_t;"
new_t="typedef struct { int used; int writing; int isdir; int kind; int mmaped; uint64_t evcount; int pipe_idx; uint32_t pipe_gen; uint32_t pipe_gen2; uint8_t ux_role; uint8_t* data; uint64_t size; uint64_t pos; uint64_t cap; int nb; int cloexec; efi_char16_t wpath[128]; } efi_file_t;"
if old_t not in s: raise SystemExit("typedef missing")
s=s.replace(old_t,new_t,1)
# zero ux_role in fd_alloc
s=s.replace(
"g_files[i].pipe_gen=0; g_files[i].pipe_gen2=0; g_files[i].data=0;",
"g_files[i].pipe_gen=0; g_files[i].pipe_gen2=0; g_files[i].ux_role=0; g_files[i].data=0;",
1)
# helpers after pipe_live
helpers=(
"static int unix_peer_fd(int fd){ if(fd<3||fd>=EFI_NFD||!g_files[fd].used||g_files[fd].kind!=FK_UNIX)return -1; "
"int w=g_files[fd].pipe_idx,r=(int)g_files[fd].evcount; if(w<0||w>=EFI_NPIPE||r<0||r>=EFI_NPIPE||w==r)return -1; "
"for(int i=3;i<EFI_NFD;i++){ if(i==fd||!g_files[i].used||g_files[i].kind!=FK_UNIX)continue; "
"if(g_files[i].pipe_idx==r&&(int)g_files[i].evcount==w)return i; } return -1; }\n"
"static int unix_peer_poison(int fd){ int p=unix_peer_fd(fd); if(p<0)return 0; "
"int a=g_files[fd].ux_role,b=g_files[p].ux_role; return (a==2&&b==3)||(a==3&&b==2)||(a==2&&b==2); }\n"
"static void unix_poison_drain(int fd,int pi){ uint64_t avail=g_pipes[pi].wpos-g_pipes[pi].rpos; if(!avail)return; "
"uint8_t junk[64]; while(avail){ uint64_t n=avail<64?avail:64; efi_pipe_rd(pi,junk,n); avail-=n; } "
"{ extern int g_wine_test; static int pd=0; if(g_wine_test&&pd++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ "
"void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m=\"[PEER-POISON-DRAIN fd=\"; for(int z=0;m[z];z++)pc(m[z]); "
"for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)fd>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} "
"const char* m2=\" pi=\"; for(int z=0;m2[z];z++)pc(m2[z]); "
"for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)pi>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); } } }\n"
)
# insert after pipe_live line
idx=s.find("static int pipe_live(")
if idx<0: raise SystemExit("pipe_live missing")
end=s.find("\n",idx)
# find end of pipe_live function - may be multi-line
brace=s.find("{",idx)
depth=0
i=brace
while i<len(s):
 if s[i]=='{': depth+=1
 elif s[i]=='}':
  depth-=1
  if depth==0:
   end=i+1
   break
 i+=1
s=s[:end]+"\n"+helpers+s[end:]
# socketpair roles
s=s.replace(
"g_files[a].pipe_gen=g_pipes[pab].gen; g_files[a].pipe_gen2=g_pipes[pba].gen; g_files[b].kind=FK_UNIX; g_files[b].pipe_idx=pba; g_files[b].evcount=(uint64_t)pab; g_files[b].pipe_gen=g_pipes[pba].gen; g_files[b].pipe_gen2=g_pipes[pab].gen;",
"g_files[a].pipe_gen=g_pipes[pab].gen; g_files[a].pipe_gen2=g_pipes[pba].gen; g_files[a].ux_role=1; g_files[b].kind=FK_UNIX; g_files[b].pipe_idx=pba; g_files[b].evcount=(uint64_t)pab; g_files[b].pipe_gen=g_pipes[pba].gen; g_files[b].pipe_gen2=g_pipes[pab].gen; g_files[b].ux_role=1;",
1)
# connect client role - both xc and c2s paths
s=s.replace(
"g_files[fd].pipe_idx=xc; g_files[fd].evcount=(uint64_t)xs2; g_files[fd].pipe_gen=g_pipes[xc].gen; g_files[fd].pipe_gen2=g_pipes[xs2].gen;",
"g_files[fd].pipe_idx=xc; g_files[fd].evcount=(uint64_t)xs2; g_files[fd].pipe_gen=g_pipes[xc].gen; g_files[fd].pipe_gen2=g_pipes[xs2].gen; g_files[fd].ux_role=2;",
1)
s=s.replace(
"g_files[fd].pipe_idx=c2s; g_files[fd].evcount=(uint64_t)s2c; g_files[fd].pipe_gen=g_pipes[c2s].gen; g_files[fd].pipe_gen2=g_pipes[s2c].gen;",
"g_files[fd].pipe_idx=c2s; g_files[fd].evcount=(uint64_t)s2c; g_files[fd].pipe_gen=g_pipes[c2s].gen; g_files[fd].pipe_gen2=g_pipes[s2c].gen; g_files[fd].ux_role=2;",
1)
# accept server role
s=s.replace(
"g_files[nf].pipe_idx=s2c; g_files[nf].evcount=(uint64_t)c2s; g_files[nf].pipe_gen=g_pipes[s2c].gen; g_files[nf].pipe_gen2=g_pipes[c2s].gen;",
"g_files[nf].pipe_idx=s2c; g_files[nf].evcount=(uint64_t)c2s; g_files[nf].pipe_gen=g_pipes[s2c].gen; g_files[nf].pipe_gen2=g_pipes[c2s].gen; g_files[nf].ux_role=3;",
1)
# readable: poison + no scmn => drain and not readable
old_r=(
"if(g_files[fd].kind==FK_UNIX){ for(int i=0;i<EFI_NUNIX;i++)if(g_unixln[i].used&&g_unixln[i].listening&&g_unixln[i].lfd==fd)return g_unixln[i].qn>0; "
"xsrv_pump_fd(fd); int pi=(int)g_files[fd].evcount; return pipe_live(pi,g_files[fd].pipe_gen2)&&(g_pipes[pi].wpos>g_pipes[pi].rpos||g_pipes[pi].shutwr);}"
)
new_r=(
"if(g_files[fd].kind==FK_UNIX){ for(int i=0;i<EFI_NUNIX;i++)if(g_unixln[i].used&&g_unixln[i].listening&&g_unixln[i].lfd==fd)return g_unixln[i].qn>0; "
"xsrv_pump_fd(fd); int pi=(int)g_files[fd].evcount; if(!pipe_live(pi,g_files[fd].pipe_gen2))return 0; "
"if(g_pipes[pi].scmn>0)return 1; "
"if(unix_peer_poison(fd)&&g_pipes[pi].wpos>g_pipes[pi].rpos){ unix_poison_drain(fd,pi); return g_pipes[pi].shutwr?1:0; } "
"return (g_pipes[pi].wpos>g_pipes[pi].rpos||g_pipes[pi].shutwr);}"
)
if old_r not in s: print("WARN readable pattern"); 
else: s=s.replace(old_r,new_r,1)
# recvfrom path: before reading stream, if poison and scmn==0 drain
# find the recvfrom unix branch after pipe_live check - the avail computation
# After STALE check success, we have pi live. Insert poison check before using avail for read.
# Look for unique string in recvfrom after pipe_live for pipe_gen2
marker="if(!pipe_live(pi,g_files[fd].pipe_gen2)){ extern int g_wine_test; static int pg=0;"
# only first is recvfrom - need to add after the whole if block ends for stale
# Simpler: in efi_sys_read FK_UNIX path and recvfrom, after computing avail when scmn boundary, check poison
old_recv_avail="if(g_files[fd].kind==FK_UNIX){ xsrv_pump_fd(fd); int pi=(int)g_files[fd].evcount; if(!pipe_live(pi,g_files[fd].pipe_gen2)){ extern int g_wine_test; static int pg=0; if(g_wine_test&&pg++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m=\"[PIPE-STALE-RD fd=\";"
# Actually the string uses escaped quotes in file as normal quotes
old_recv_avail='if(g_files[fd].kind==FK_UNIX){ xsrv_pump_fd(fd); int pi=(int)g_files[fd].evcount; if(!pipe_live(pi,g_files[fd].pipe_gen2)){ extern int g_wine_test; static int pg=0; if(g_wine_test&&pg++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[PIPE-STALE-RD fd=";'
if old_recv_avail not in s:
 print("WARN recvfrom stale marker")
else:
 # after the stale if-block returns -9, next is avail. Inject poison between live check end and avail.
 # Find: `return -9; } uint64_t avail=g_pipes[pi].wpos-g_pipes[pi].rpos; /* round 258:`
 inj_old="return -9; } uint64_t avail=g_pipes[pi].wpos-g_pipes[pi].rpos; /* round 258:"
 inj_new=("return -9; } if(g_pipes[pi].scmn==0&&unix_peer_poison(fd)&&g_pipes[pi].wpos>g_pipes[pi].rpos)"
 "{ unix_poison_drain(fd,pi); return g_pipes[pi].shutwr?0:-11; } "
 "uint64_t avail=g_pipes[pi].wpos-g_pipes[pi].rpos; /* round 258:")
 if inj_old not in s: print("WARN inj recvfrom")
 else: s=s.replace(inj_old,inj_new,1)
# efi_sys_read path RD2
inj2_old="return -9; } uint64_t avail = g_pipes[pi].wpos - g_pipes[pi].rpos;"
inj2_new=("return -9; } if(g_pipes[pi].scmn==0&&unix_peer_poison(fd)&&g_pipes[pi].wpos>g_pipes[pi].rpos)"
"{ unix_poison_drain(fd,pi); return g_pipes[pi].shutwr?0:-11; } "
"uint64_t avail = g_pipes[pi].wpos - g_pipes[pi].rpos;")
if inj2_old not in s: print("WARN inj read")
else: s=s.replace(inj2_old,inj2_new,1)
# On accept: if client-oriented end present with role 2, log [PEER-LEAK]
accept_old="g_files[nf].ux_role=3;"
accept_new=(
"g_files[nf].ux_role=3; "
"{ for(int li=3;li<EFI_NFD;li++){ if(li==nf||!g_files[li].used||g_files[li].kind!=FK_UNIX)continue; "
"if(g_files[li].pipe_idx==c2s&&(int)g_files[li].evcount==s2c){ "
"extern int g_wine_test; static int pl=0; if(g_wine_test&&pl++<30&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ "
"void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m=\"[PEER-LEAK-AT-ACCEPT cli=\"; for(int z=0;m[z];z++)pc(m[z]); "
"for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)li>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} "
"const char* m2=\" srv=\"; for(int z=0;m2[z];z++)pc(m2[z]); "
"for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)nf>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); } "
"/* detach leaked client end: clear slot, drop one ref each pipe (this slot's claim) */ "
"if(c2s>=0&&c2s<EFI_NPIPE&&g_pipes[c2s].used&&g_pipes[c2s].refs>1)g_pipes[c2s].refs--; "
"if(s2c>=0&&s2c<EFI_NPIPE&&g_pipes[s2c].used&&g_pipes[s2c].refs>1)g_pipes[s2c].refs--; "
"for(unsigned z=0;z<sizeof(g_files[li]);z++)((uint8_t*)&g_files[li])[z]=0; } } }"
)
if accept_old not in s: print("WARN accept role")
else: s=s.replace(accept_old,accept_new,1)
# SCM recv should copy ux_role? For passed UNIX fds set role 0 or keep - when SCM passes pipe not unix usually.
# For UNIX pass: leave role 0
p.write_text(s,encoding="utf-8",newline="\n")
print("r262 peer poison installed")
for k in ("unix_peer_poison","PEER-POISON-DRAIN","ux_role","PEER-LEAK-AT-ACCEPT"):
 print(k, "OK" if k in s else "MISSING")
