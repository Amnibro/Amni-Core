#!/usr/bin/env python3
from pathlib import Path
p=Path("src/kernel/efi_syscalls.c")
s=p.read_text(encoding="utf-8",errors="replace")
if "pipe_live(" in s and "PIPE-STALE" in s and "pipe_gen2" in s:
 print("already applied")
 raise SystemExit(0)
old="static struct { int used; int refs; uint8_t buf[EFI_PIPE_CAP]; uint64_t wpos; uint64_t rpos; int scm[16]; int scmn; int shutwr; uint64_t scmpos[16]; int scm_kind[16]; int scm_pidx[16]; uint64_t scm_evc[16]; uint64_t scm_data[16]; uint64_t scm_size[16]; uint64_t scm_cap[16]; } g_pipes[EFI_NPIPE];"
if old not in s: raise SystemExit("pipe struct missing")
s=s.replace(old,old.replace("int used; int refs;","int used; int refs; uint32_t gen;"),1)
old2="typedef struct { int used; int writing; int isdir; int kind; int mmaped; uint64_t evcount; int pipe_idx; uint8_t* data; uint64_t size; uint64_t pos; uint64_t cap; int nb; int cloexec; efi_char16_t wpath[128]; } efi_file_t;"
if old2 not in s: raise SystemExit("efi_file_t missing")
s=s.replace(old2,"typedef struct { int used; int writing; int isdir; int kind; int mmaped; uint64_t evcount; int pipe_idx; uint32_t pipe_gen; uint32_t pipe_gen2; uint8_t* data; uint64_t size; uint64_t pos; uint64_t cap; int nb; int cloexec; efi_char16_t wpath[128]; } efi_file_t;",1)
hook="static int pipe_live(int pi,uint32_t gen){ return pi>=0&&pi<EFI_NPIPE&&g_pipes[pi].used&&gen!=0&&g_pipes[pi].gen==gen; }\n"
if "pipe_live(" not in s:
 idx=s.find("} g_pipes[EFI_NPIPE];")
 if idx<0: raise SystemExit("g_pipes end missing")
 semi=s.find(";",idx)
 s=s[:semi+1]+"\n"+hook+s[semi+1:]
s=s.replace(
"g_files[i].pipe_idx=-1; g_files[i].data=0; g_files[i].size=0; g_files[i].pos=0; g_files[i].cap=0; g_files[i].cloexec=0; return i;",
"g_files[i].pipe_idx=-1; g_files[i].pipe_gen=0; g_files[i].pipe_gen2=0; g_files[i].data=0; g_files[i].size=0; g_files[i].pos=0; g_files[i].cap=0; g_files[i].cloexec=0; return i;",
1)
s=s.replace(
"g_pipes[pi].used=1; g_pipes[pi].refs=2; g_pipes[pi].wpos=0; g_pipes[pi].rpos=0; g_files[r].kind=FK_PIPE_R; g_files[r].pipe_idx=pi; g_files[w].kind=FK_PIPE_W; g_files[w].pipe_idx=pi;",
"g_pipes[pi].used=1; g_pipes[pi].refs=2; g_pipes[pi].wpos=0; g_pipes[pi].rpos=0; g_pipes[pi].gen++; if(!g_pipes[pi].gen)g_pipes[pi].gen=1; g_files[r].kind=FK_PIPE_R; g_files[r].pipe_idx=pi; g_files[r].pipe_gen=g_pipes[pi].gen; g_files[w].kind=FK_PIPE_W; g_files[w].pipe_idx=pi; g_files[w].pipe_gen=g_pipes[pi].gen;",
1)
s=s.replace(
"g_pipes[pab].used=1; g_pipes[pab].refs=2; g_pipes[pab].wpos=0; g_pipes[pab].rpos=0; g_pipes[pba].used=1; g_pipes[pba].refs=2; g_pipes[pba].wpos=0; g_pipes[pba].rpos=0; g_files[a].kind=FK_UNIX; g_files[a].pipe_idx=pab; g_files[a].evcount=(uint64_t)pba; g_files[b].kind=FK_UNIX; g_files[b].pipe_idx=pba; g_files[b].evcount=(uint64_t)pab;",
"g_pipes[pab].used=1; g_pipes[pab].refs=2; g_pipes[pab].wpos=0; g_pipes[pab].rpos=0; g_pipes[pab].gen++; if(!g_pipes[pab].gen)g_pipes[pab].gen=1; g_pipes[pba].used=1; g_pipes[pba].refs=2; g_pipes[pba].wpos=0; g_pipes[pba].rpos=0; g_pipes[pba].gen++; if(!g_pipes[pba].gen)g_pipes[pba].gen=1; g_files[a].kind=FK_UNIX; g_files[a].pipe_idx=pab; g_files[a].evcount=(uint64_t)pba; g_files[a].pipe_gen=g_pipes[pab].gen; g_files[a].pipe_gen2=g_pipes[pba].gen; g_files[b].kind=FK_UNIX; g_files[b].pipe_idx=pba; g_files[b].evcount=(uint64_t)pab; g_files[b].pipe_gen=g_pipes[pba].gen; g_files[b].pipe_gen2=g_pipes[pab].gen;",
1)
pat_xc="g_pipes[xc].used=1; g_pipes[xc].refs=2; g_pipes[xc].wpos=0; g_pipes[xc].rpos=0; g_pipes[xs2].used=1; g_pipes[xs2].refs=2; g_pipes[xs2].wpos=0; g_pipes[xs2].rpos=0; g_files[fd].pipe_idx=xc; g_files[fd].evcount=(uint64_t)xs2;"
rep_xc="g_pipes[xc].used=1; g_pipes[xc].refs=2; g_pipes[xc].wpos=0; g_pipes[xc].rpos=0; g_pipes[xc].gen++; if(!g_pipes[xc].gen)g_pipes[xc].gen=1; g_pipes[xs2].used=1; g_pipes[xs2].refs=2; g_pipes[xs2].wpos=0; g_pipes[xs2].rpos=0; g_pipes[xs2].gen++; if(!g_pipes[xs2].gen)g_pipes[xs2].gen=1; g_files[fd].pipe_idx=xc; g_files[fd].evcount=(uint64_t)xs2; g_files[fd].pipe_gen=g_pipes[xc].gen; g_files[fd].pipe_gen2=g_pipes[xs2].gen;"
if pat_xc not in s: print("WARN xpath connect missing")
else: s=s.replace(pat_xc,rep_xc,1)
pat_c="g_pipes[c2s].used=1; g_pipes[c2s].refs=2; g_pipes[c2s].wpos=0; g_pipes[c2s].rpos=0; g_pipes[s2c].used=1; g_pipes[s2c].refs=2; g_pipes[s2c].wpos=0; g_pipes[s2c].rpos=0; g_files[fd].pipe_idx=c2s; g_files[fd].evcount=(uint64_t)s2c;"
rep_c="g_pipes[c2s].used=1; g_pipes[c2s].refs=2; g_pipes[c2s].wpos=0; g_pipes[c2s].rpos=0; g_pipes[c2s].gen++; if(!g_pipes[c2s].gen)g_pipes[c2s].gen=1; g_pipes[s2c].used=1; g_pipes[s2c].refs=2; g_pipes[s2c].wpos=0; g_pipes[s2c].rpos=0; g_pipes[s2c].gen++; if(!g_pipes[s2c].gen)g_pipes[s2c].gen=1; g_files[fd].pipe_idx=c2s; g_files[fd].evcount=(uint64_t)s2c; g_files[fd].pipe_gen=g_pipes[c2s].gen; g_files[fd].pipe_gen2=g_pipes[s2c].gen;"
if pat_c not in s: print("WARN connect c2s missing")
else: s=s.replace(pat_c,rep_c,1)
s=s.replace(
"g_files[nf].kind=FK_UNIX; g_files[nf].pipe_idx=s2c; g_files[nf].evcount=(uint64_t)c2s;",
"g_files[nf].kind=FK_UNIX; g_files[nf].pipe_idx=s2c; g_files[nf].evcount=(uint64_t)c2s; g_files[nf].pipe_gen=g_pipes[s2c].gen; g_files[nf].pipe_gen2=g_pipes[c2s].gen;",
1)
s=s.replace(
"if (pi >= 0 && pi < EFI_NPIPE && g_pipes[pi].used && --g_pipes[pi].refs <= 0) { g_pipes[pi].used = 0; g_pipes[pi].shutwr = 0; }",
"if (pi >= 0 && pi < EFI_NPIPE && g_pipes[pi].used && --g_pipes[pi].refs <= 0) { g_pipes[pi].used = 0; g_pipes[pi].shutwr = 0; g_pipes[pi].gen++; }",
1)
oldc="if (pw >= 0 && pw < EFI_NPIPE && g_pipes[pw].used && --g_pipes[pw].refs <= 0) { g_pipes[pw].used = 0; g_pipes[pw].shutwr = 0; }\n            if (pr >= 0 && pr < EFI_NPIPE && g_pipes[pr].used && --g_pipes[pr].refs <= 0) { g_pipes[pr].used = 0; g_pipes[pr].shutwr = 0; }"
newc="if (pw >= 0 && pw < EFI_NPIPE && g_pipes[pw].used && --g_pipes[pw].refs <= 0) { g_pipes[pw].used = 0; g_pipes[pw].shutwr = 0; g_pipes[pw].gen++; }\n            if (pr >= 0 && pr < EFI_NPIPE && g_pipes[pr].used && --g_pipes[pr].refs <= 0) { g_pipes[pr].used = 0; g_pipes[pr].shutwr = 0; g_pipes[pr].gen++; }"
if oldc in s: s=s.replace(oldc,newc,1)
else:
 oldc2="if (pw >= 0 && pw < EFI_NPIPE && g_pipes[pw].used && --g_pipes[pw].refs <= 0) { g_pipes[pw].used = 0; g_pipes[pw].shutwr = 0; } if (pr >= 0 && pr < EFI_NPIPE && g_pipes[pr].used && --g_pipes[pr].refs <= 0) { g_pipes[pr].used = 0; g_pipes[pr].shutwr = 0; }"
 newc2="if (pw >= 0 && pw < EFI_NPIPE && g_pipes[pw].used && --g_pipes[pw].refs <= 0) { g_pipes[pw].used = 0; g_pipes[pw].shutwr = 0; g_pipes[pw].gen++; } if (pr >= 0 && pr < EFI_NPIPE && g_pipes[pr].used && --g_pipes[pr].refs <= 0) { g_pipes[pr].used = 0; g_pipes[pr].shutwr = 0; g_pipes[pr].gen++; }"
 if oldc2 in s: s=s.replace(oldc2,newc2,1)
 else: print("WARN unix close pattern")
s=s.replace(
"if(g_files[fd].kind==FK_UNIX){ xsrv_pump_fd(fd); int pi=(int)g_files[fd].evcount; if(pi<0||pi>=EFI_NPIPE||!g_pipes[pi].used)return 0; uint64_t avail=g_pipes[pi].wpos-g_pipes[pi].rpos; /* round 258:",
"if(g_files[fd].kind==FK_UNIX){ xsrv_pump_fd(fd); int pi=(int)g_files[fd].evcount; if(!pipe_live(pi,g_files[fd].pipe_gen2)){ extern int g_wine_test; static int pg=0; if(g_wine_test&&pg++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m=\"[PIPE-STALE-RD fd=\"; for(int z=0;m[z];z++)pc(m[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)fd>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m2=\" pi=\"; for(int z=0;m2[z];z++)pc(m2[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)pi>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); } return -9; } uint64_t avail=g_pipes[pi].wpos-g_pipes[pi].rpos; /* round 258:",
1)
s=s.replace(
"if(g_files[fd].kind==FK_UNIX){ int pi=g_files[fd].pipe_idx; if(pi<0||pi>=EFI_NPIPE||!g_pipes[pi].used)return -32; uint64_t w=efi_pipe_wr(pi,(const uint8_t*)buf,len); { extern int g_wine_test; static int st=0;",
"if(g_files[fd].kind==FK_UNIX){ int pi=g_files[fd].pipe_idx; if(!pipe_live(pi,g_files[fd].pipe_gen)){ extern int g_wine_test; static int pgw=0; if(g_wine_test&&pgw++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m=\"[PIPE-STALE-WR fd=\"; for(int z=0;m[z];z++)pc(m[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)fd>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); } return -9; } uint64_t w=efi_pipe_wr(pi,(const uint8_t*)buf,len); { extern int g_wine_test; static int st=0;",
1)
s=s.replace(
"if(g_files[fd].kind==FK_UNIX){ for(int i=0;i<EFI_NUNIX;i++)if(g_unixln[i].used&&g_unixln[i].listening&&g_unixln[i].lfd==fd)return g_unixln[i].qn>0; xsrv_pump_fd(fd); int pi=(int)g_files[fd].evcount; return pi>=0&&pi<EFI_NPIPE&&g_pipes[pi].used&&(g_pipes[pi].wpos>g_pipes[pi].rpos||g_pipes[pi].shutwr);}",
"if(g_files[fd].kind==FK_UNIX){ for(int i=0;i<EFI_NUNIX;i++)if(g_unixln[i].used&&g_unixln[i].listening&&g_unixln[i].lfd==fd)return g_unixln[i].qn>0; xsrv_pump_fd(fd); int pi=(int)g_files[fd].evcount; return pipe_live(pi,g_files[fd].pipe_gen2)&&(g_pipes[pi].wpos>g_pipes[pi].rpos||g_pipes[pi].shutwr);}",
1)
s=s.replace(
"if(g_files[fd].kind==FK_PIPE_R){int pi=g_files[fd].pipe_idx; return pi>=0&&g_pipes[pi].used&&g_pipes[pi].wpos>g_pipes[pi].rpos;}",
"if(g_files[fd].kind==FK_PIPE_R){int pi=g_files[fd].pipe_idx; return pipe_live(pi,g_files[fd].pipe_gen)&&g_pipes[pi].wpos>g_pipes[pi].rpos;}",
1)
s=s.replace(
"if (g_files[fd].kind == FK_UNIX) { int pi = g_files[fd].pipe_idx; if (pi < 0 || pi >= EFI_NPIPE || !g_pipes[pi].used) return -32; uint64_t w=efi_pipe_wr(pi,(const uint8_t*)buf,len);",
"if (g_files[fd].kind == FK_UNIX) { int pi = g_files[fd].pipe_idx; if (!pipe_live(pi,g_files[fd].pipe_gen)) { extern int g_wine_test; static int pgw2=0; if(g_wine_test&&pgw2++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m=\"[PIPE-STALE-WR2 fd=\"; for(int z=0;m[z];z++)pc(m[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)fd>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); } return -9; } uint64_t w=efi_pipe_wr(pi,(const uint8_t*)buf,len);",
1)
s=s.replace(
"if (g_files[fd].kind == FK_UNIX) { xsrv_pump_fd(fd); int pi = (int)g_files[fd].evcount; if (pi < 0 || pi >= EFI_NPIPE || !g_pipes[pi].used) return 0; uint64_t avail = g_pipes[pi].wpos - g_pipes[pi].rpos;",
"if (g_files[fd].kind == FK_UNIX) { xsrv_pump_fd(fd); int pi = (int)g_files[fd].evcount; if (!pipe_live(pi,g_files[fd].pipe_gen2)) { extern int g_wine_test; static int pgr2=0; if(g_wine_test&&pgr2++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m=\"[PIPE-STALE-RD2 fd=\"; for(int z=0;m[z];z++)pc(m[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)fd>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); } return -9; } uint64_t avail = g_pipes[pi].wpos - g_pipes[pi].rpos;",
1)
s=s.replace(
"if (g_files[fd].kind == FK_PIPE_R) { int pi = g_files[fd].pipe_idx; if (pi < 0 || !g_pipes[pi].used) return 0; if (g_pipes[pi].wpos == g_pipes[pi].rpos) return (g_pipes[pi].refs > 1) ? (uint64_t)-11 : 0; return (int64_t)efi_pipe_rd(pi,(uint8_t*)buf,len); }",
"if (g_files[fd].kind == FK_PIPE_R) { int pi = g_files[fd].pipe_idx; if (!pipe_live(pi,g_files[fd].pipe_gen)) return -9; if (g_pipes[pi].wpos == g_pipes[pi].rpos) return (g_pipes[pi].refs > 1) ? (uint64_t)-11 : 0; return (int64_t)efi_pipe_rd(pi,(uint8_t*)buf,len); }",
1)
s=s.replace(
"if (g_files[fd].kind == FK_PIPE_W) { int pi = g_files[fd].pipe_idx; if (pi < 0 || !g_pipes[pi].used) return 0; uint64_t w=efi_pipe_wr(pi,(const uint8_t*)buf,len); return (w==0&&len&&g_files[fd].nb)?(uint64_t)-11:w; }",
"if (g_files[fd].kind == FK_PIPE_W) { int pi = g_files[fd].pipe_idx; if (!pipe_live(pi,g_files[fd].pipe_gen)) return -9; uint64_t w=efi_pipe_wr(pi,(const uint8_t*)buf,len); return (w==0&&len&&g_files[fd].nb)?(uint64_t)-11:w; }",
1)
old_scm_send="g_pipes[pi].scm_kind[sl]=kind; g_pipes[pi].scm_pidx[sl]=pidx; g_pipes[pi].scm_evc[sl]=evc; if(kind==FK_MEMFD||kind==FK_FILE){ g_pipes[pi].scm_data[sl]=(uint64_t)(uintptr_t)g_files[of].data; g_pipes[pi].scm_size[sl]=g_files[of].size; g_pipes[pi].scm_cap[sl]=g_files[of].cap; } else { g_pipes[pi].scm_data[sl]=0; g_pipes[pi].scm_size[sl]=0; g_pipes[pi].scm_cap[sl]=0; }"
new_scm_send="g_pipes[pi].scm_kind[sl]=kind; g_pipes[pi].scm_pidx[sl]=pidx; g_pipes[pi].scm_evc[sl]=evc; if(kind==FK_MEMFD||kind==FK_FILE){ g_pipes[pi].scm_data[sl]=(uint64_t)(uintptr_t)g_files[of].data; g_pipes[pi].scm_size[sl]=g_files[of].size; g_pipes[pi].scm_cap[sl]=g_files[of].cap; } else { g_pipes[pi].scm_data[sl]=(uint64_t)g_files[of].pipe_gen; g_pipes[pi].scm_size[sl]=(uint64_t)g_files[of].pipe_gen2; g_pipes[pi].scm_cap[sl]=0; }"
if old_scm_send not in s: print("WARN scm send pattern")
else: s=s.replace(old_scm_send,new_scm_send,1)
old_scm_recv="if(nf>=0){ g_files[nf].kind=kind; g_files[nf].pipe_idx=pidx; g_files[nf].evcount=evc; g_files[nf].cloexec=0; if(kind==FK_MEMFD||kind==FK_FILE){ g_files[nf].data=(uint8_t*)(uintptr_t)sdata; g_files[nf].size=ssize; g_files[nf].cap=scap; } out[n++]=nf; }"
new_scm_recv="if(nf>=0){ g_files[nf].kind=kind; g_files[nf].pipe_idx=pidx; g_files[nf].evcount=evc; g_files[nf].cloexec=0; if(kind==FK_MEMFD||kind==FK_FILE){ g_files[nf].data=(uint8_t*)(uintptr_t)sdata; g_files[nf].size=ssize; g_files[nf].cap=scap; } else { g_files[nf].pipe_gen=(uint32_t)sdata; g_files[nf].pipe_gen2=(uint32_t)ssize; } out[n++]=nf; }"
if old_scm_recv not in s: print("WARN scm recv pattern")
else: s=s.replace(old_scm_recv,new_scm_recv,1)
p.write_text(s,encoding="utf-8",newline="\n")
print("r261 pipe gen installed")
for k in ("pipe_live","PIPE-STALE","pipe_gen2","g_pipes[pi].gen++","scm_data[sl]=(uint64_t)g_files[of].pipe_gen"):
 print(k, "OK" if k in s else "MISSING")
