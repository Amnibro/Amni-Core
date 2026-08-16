#include <string.h>
#include "amni_core/efi_syscalls.h"

amni_efi_syscall_ctx_t* g_syscall_ctx = 0;
static void raw_ser_putc(char c){ uint16_t p=0x3F8; for(int i=0;i<100000;i++){ uint8_t lsr; __asm__ volatile("inb %1,%0":"=a"(lsr):"Nd"((uint16_t)(p+5))); if(lsr&0x20)break; } __asm__ volatile("outb %0,%1"::"a"(c),"Nd"(p)); }
static void raw_ser_puts(const char* s){ while(*s) raw_ser_putc(*s++); }
static void raw_ser_hex64(uint64_t v){ for(int z=60;z>=0;z-=4){ int d=(int)((v>>z)&0xf); raw_ser_putc((char)(d<10?'0'+d:'a'+d-10)); } }
__attribute__((used)) char g_r333_kusd[14]="[R333-KUSD]";
static int g_trc=0;
static void(*g_pump)(void)=0;
void amni_efi_syscalls_set_pump(void(*p)(void)){ g_pump=p; }
static uint64_t g_ino=2;
static int seqz(const char* a, const char* b){ int i=0; while(a[i]&&a[i]==b[i])i++; return !a[i]&&!b[i]; }
static void trc(const char*s){ if(g_trc&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ while(*s)g_syscall_ctx->ser_putc(*s++); } }
static void trcx(uint64_t v){ if(!g_trc)return; char b[20]; int i=0; if(!v){trc("0");return;} char t[20]; int n=0; while(v){t[n++]="0123456789abcdef"[v&15]; v>>=4;} while(n)b[i++]=t[--n]; b[i]=0; trc(b); }

/* --- File descriptor table: file/dir/write + event-loop primitives (eventfd/pipe/epoll) --- */
#define EFI_NFD 128
#define EFI_WCAP (256*1024)
#define FK_FILE 0
#define FK_EVENTFD 3
#define FK_PIPE_R 4
#define FK_PIPE_W 5
#define FK_EPOLL 6
#define FK_SOCKET 7
#define FK_TIMERFD 8
#define FK_UDP 9
#define FK_RANDOM 10
#define FK_UNIX 11
#define FK_MEMFD 12
#define FK_FBDEV 13
#define FK_INPUT 14
#define FK_NULL 15
#define EFI_NPIPE 128
static uint8_t* g_fb_base=0; static uint32_t g_fb_w=0,g_fb_h=0,g_fb_stride=0; static int g_fb_bgr=0;
void amni_efi_set_framebuffer(void* base, uint32_t stride_px, uint32_t w, uint32_t h, int bgr){ g_fb_base=(uint8_t*)base; g_fb_stride=stride_px; g_fb_w=w; g_fb_h=h; g_fb_bgr=bgr; }
static struct { uint8_t buf[24*32]; int wr,rd; } g_inring={{0},0,0};
void amni_efi_input_push(uint16_t type, uint16_t code, int32_t value){ int nx=(g_inring.wr+1)&31; if(nx==g_inring.rd)return; uint8_t* e=g_inring.buf+g_inring.wr*24; for(int i=0;i<24;i++)e[i]=0; *(uint16_t*)(void*)(e+16)=type; *(uint16_t*)(void*)(e+18)=code; *(int32_t*)(void*)(e+20)=value; g_inring.wr=nx; }
int amni_sub_cowfault_probe(uint32_t* trap_vec, uint64_t* cr2out);
int amni_sub_cowfaultn_probe(uint32_t* trap_vec, int* nhandled);
int amni_sub_nodecow_probe(uint32_t* trap_vec, int* nhandled);
int amni_sub_noderegions_probe(uint32_t* trap_vec, int* nhandled);
int amni_sub_noderealcow_probe(uint32_t* trap_vec, int* nhandled);
int amni_sub_livecow_probe(uint32_t* trap_vec, int* nhandled);
int amni_sub_livecow2_probe(uint32_t* trap_vec, int* leaf_out);
int amni_sub_forkcowlazy_probe(uint32_t* trap_vec, int* nhandled);
int amni_sub_forkcowlazyn_probe(uint32_t* trap_vec, int* nhandled);
int amni_sub_noderealfork_probe(uint32_t* trap_vec, int* nhandled);
int amni_sub_forkcow4k_probe(uint32_t* trap_vec, int* nhandled);
int amni_sub_fkcov_probe(uint32_t* mapped, uint32_t* rwc);
static inline uint8_t amni_inb(uint16_t p){ uint8_t v; __asm__ volatile("inb %1,%0":"=a"(v):"Nd"(p)); return v; }
static inline void amni_outb(uint16_t p,uint8_t v){ __asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p)); }
static int g_msx=400,g_msy=300,g_mscyc=0,g_msbtn=0,g_msinit=0; static uint8_t g_mspkt[3];
static void amni_ps2_wait_in(void){ int t=100000; while(t-->0&&(amni_inb(0x64)&2)){} }
static void amni_ps2_mouse_enable(void){ amni_ps2_wait_in(); amni_outb(0x64,0xA8); amni_ps2_wait_in(); amni_outb(0x64,0x20); int t=100000; while(t-->0&&!(amni_inb(0x64)&1)){} uint8_t cc=amni_inb(0x60); cc|=2; cc&=~0x20; amni_ps2_wait_in(); amni_outb(0x64,0x60); amni_ps2_wait_in(); amni_outb(0x60,cc); amni_ps2_wait_in(); amni_outb(0x64,0xD4); amni_ps2_wait_in(); amni_outb(0x60,0xF4); int u=100000; while(u-->0&&!(amni_inb(0x64)&1)){} (void)amni_inb(0x60); }
static void amni_kbd_ps2_poll(void){ if(!g_msinit){ g_msinit=1; amni_ps2_mouse_enable(); } int limit=128; while(limit-->0){ uint8_t st=amni_inb(0x64); if(!(st&1))break; uint8_t d=amni_inb(0x60); if(st&0x20){ if(g_mscyc==0&&!(d&0x08))continue; g_mspkt[g_mscyc++]=d; if(g_mscyc>=3){ g_mscyc=0; int dx=(int8_t)g_mspkt[1],dy=(int8_t)g_mspkt[2]; (dx||dy)?({g_msx+=dx; g_msy-=dy; if(g_msx<0)g_msx=0; if(g_msy<0)g_msy=0; if(g_fb_w&&(uint32_t)g_msx>=g_fb_w)g_msx=(int)g_fb_w-1; if(g_fb_h&&(uint32_t)g_msy>=g_fb_h)g_msy=(int)g_fb_h-1; amni_efi_input_push(3,0,g_msx); amni_efi_input_push(3,1,g_msy); 0;}):0; int nb=g_mspkt[0]&0x7; (nb&1)!=(g_msbtn&1)?amni_efi_input_push(1,0x110,(nb&1)?1:0):(void)0; (nb&2)!=(g_msbtn&2)?amni_efi_input_push(1,0x111,(nb&2)?1:0):(void)0; (nb&4)!=(g_msbtn&4)?amni_efi_input_push(1,0x112,(nb&4)?1:0):(void)0; g_msbtn=nb; } continue; } amni_efi_input_push(1,(uint16_t)(d&0x7F),(d&0x80)?0:1); } }
static uint64_t g_win_lo=0, g_win_hi=0, g_mmap_bump=0;
static uint64_t g_bm_valid=0,g_bm_img_base=0,g_bm_img_size=0,g_bm_stack=0,g_bm_stack_size=0;
static uint64_t g_mm_lo=0,g_mm_hi=0,g_mm_guard=0;
void amni_efi_record_image(uint64_t base, uint64_t size, uint64_t stk, uint64_t stksz){ g_bm_img_base=base; g_bm_img_size=size; g_bm_stack=stk; g_bm_stack_size=stksz; g_bm_valid=1; g_mm_lo=0; g_mm_hi=0; g_mm_guard=0; }
void amni_efi_get_sourced(uint64_t* ib, uint64_t* isz, uint64_t* stk, uint64_t* mlo, uint64_t* mhi){ ib?(*ib=g_bm_img_base):0; isz?(*isz=g_bm_img_size):0; stk?(*stk=g_bm_stack):0; mlo?(*mlo=g_mm_lo):0; mhi?(*mhi=g_mm_hi):0; }
void amni_efi_syscalls_set_window(uint64_t lo, uint64_t hi){ g_win_lo=lo; g_win_hi=hi; g_mmap_bump = hi ? ((hi + 0x1FFFFFull) & ~0x1FFFFFull) : 0; }
static void* efi_sys_mmap(void* addr, uint64_t len, int prot, int flags);
static int64_t efi_sys_close(int fd);
static int64_t efi_sys_dup2(int oldfd,int newfd);
typedef struct { int used; int writing; int isdir; int kind; int mmaped; uint64_t evcount; int pipe_idx; uint32_t pipe_gen; uint32_t pipe_gen2; uint8_t ux_role; uint8_t* data; uint64_t size; uint64_t pos; uint64_t cap; int nb; int cloexec; efi_char16_t wpath[128]; } efi_file_t;
static efi_file_t g_files[EFI_NFD];
static int g_cur_fdgrp=0;
static uint8_t g_fd_unix_pin[EFI_NFD];
#define FDTAB_NCTX 48
static uint64_t g_fdgrp_cr3[FDTAB_NCTX]; static int g_fdgrp_idx[FDTAB_NCTX];
static uint8_t g_fdsave_valid[FDTAB_NCTX];
static efi_file_t g_fdsave[FDTAB_NCTX][EFI_NFD];
void amni_efi_fdtab_save(int ctx);
void amni_efi_fdtab_load(int ctx);
void amni_efi_fdtab_switch(uint64_t cr3,int tidx);
static struct { uint8_t* d; int ref; } g_fref[EFI_NFD];
static void fref_add(uint8_t* d){ if(!d)return; for(int i=0;i<EFI_NFD;i++)if(g_fref[i].d==d){g_fref[i].ref++;return;} for(int i=0;i<EFI_NFD;i++)if(!g_fref[i].d){g_fref[i].d=d;g_fref[i].ref=1;return;} }
static int fref_dec(uint8_t* d){ if(!d)return 0; for(int i=0;i<EFI_NFD;i++)if(g_fref[i].d==d){ if(--g_fref[i].ref<=0){g_fref[i].d=0;return 0;} return g_fref[i].ref; } return 0; }
int amni_efi_fd_blocking(int fd){ if(fd<0||fd>=EFI_NFD||!g_files[fd].used)return 0; int k=g_files[fd].kind; { extern int g_wine_test; if(g_wine_test&&k==FK_UNIX){ g_files[fd].nb=0; return 1; } } if(g_files[fd].nb)return 0; return (k==FK_PIPE_R||k==FK_PIPE_W||k==FK_UNIX)?1:0; }
#define EFI_PIPE_CAP 65536u
static struct { int fd; unsigned n; uint8_t b[2048]; } g_reply_stash={.fd=-1};
void reply_stash_clear(void){ g_reply_stash.fd=-1; g_reply_stash.n=0; }
void reply_stash_put(int fd,const uint8_t* p,unsigned n){ if(fd<0||!p||!n||n>2048)return; g_reply_stash.fd=fd; g_reply_stash.n=n; for(unsigned i=0;i<n;i++)g_reply_stash.b[i]=p[i]; }
int64_t reply_stash_take(int fd,void* buf,uint64_t len){ if(g_reply_stash.fd!=fd||!g_reply_stash.n||!buf||!len)return 0; unsigned n=g_reply_stash.n; if(n>len)n=(unsigned)len; uint8_t* d=(uint8_t*)buf; for(unsigned i=0;i<n;i++)d[i]=g_reply_stash.b[i]; if(n<g_reply_stash.n){ for(unsigned i=0;i<g_reply_stash.n-n;i++)g_reply_stash.b[i]=g_reply_stash.b[i+n]; g_reply_stash.n-=n; } else { g_reply_stash.fd=-1; g_reply_stash.n=0; } return (int64_t)n; }

static struct { int used; int refs; uint32_t gen; uint8_t buf[EFI_PIPE_CAP]; uint64_t wpos; uint64_t rpos; int scm[16]; int scmn; int shutwr; uint64_t scmpos[16]; int scm_kind[16]; int scm_pidx[16]; uint64_t scm_evc[16]; uint64_t scm_data[16]; uint64_t scm_size[16]; uint64_t scm_cap[16]; } g_pipes[EFI_NPIPE];
static int pipe_live(int pi,uint32_t gen){ if(pi<0||pi>=EFI_NPIPE||!g_pipes[pi].used)return 0; if(gen!=0&&g_pipes[pi].gen!=gen){ if(g_pipes[pi].wpos>g_pipes[pi].rpos||g_pipes[pi].scmn>0) return 1; extern int g_wine_test; static int pgo=0; if(g_wine_test&&pgo++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[PIPE-GEN-MISMATCH pi="; for(int z=0;m[z];z++)pc(m[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)pi>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); } return 0; } return 1; }
static uint64_t efi_pipe_rd(int pi,uint8_t* d,uint64_t len);
int64_t amni_efi_pipe_avail(int fd){ if(fd<0||fd>=EFI_NFD||!g_files[fd].used)return -1; int k=g_files[fd].kind; int pi=-1; if(k==FK_PIPE_R)pi=g_files[fd].pipe_idx; else if(k==FK_UNIX)pi=(int)g_files[fd].evcount; else return -2; if(pi<0||pi>=EFI_NPIPE||!g_pipes[pi].used)return -3; return (int64_t)(g_pipes[pi].wpos-g_pipes[pi].rpos); }

static uint64_t efi_pipe_wr(int pi,const uint8_t* s,uint64_t len);
static int unix_peer_fd(int fd){ if(fd<3||fd>=EFI_NFD||!g_files[fd].used||g_files[fd].kind!=FK_UNIX)return -1; int w=g_files[fd].pipe_idx,r=(int)g_files[fd].evcount; if(w<0||w>=EFI_NPIPE||r<0||r>=EFI_NPIPE||w==r)return -1; for(int i=3;i<EFI_NFD;i++){ if(i==fd||!g_files[i].used||g_files[i].kind!=FK_UNIX)continue; if(g_files[i].pipe_idx==r&&(int)g_files[i].evcount==w)return i; } return -1; }
static int unix_peer_poison(int fd){ int p=unix_peer_fd(fd); if(p<0)return 0; int a=g_files[fd].ux_role,b=g_files[p].ux_role; return (a==2&&b==3)||(a==3&&b==2)||(a==2&&b==2); }
static void unix_poison_drain(int fd,int pi){ uint64_t avail=g_pipes[pi].wpos-g_pipes[pi].rpos; if(!avail)return; uint8_t junk[64]; while(avail){ uint64_t n=avail<64?avail:64; efi_pipe_rd(pi,junk,n); avail-=n; } { extern int g_wine_test; static int pd=0; if(g_wine_test&&pd++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[PEER-POISON-DRAIN fd="; for(int z=0;m[z];z++)pc(m[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)fd>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m2=" pi="; for(int z=0;m2[z];z++)pc(m2[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)pi>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); } } }

 /* round 236: scm_kind/scm_pidx/scm_evc carry the PASSED FD's own underlying object identity (kind + both pipe indices) through the SCM_RIGHTS queue, instead of a raw fd NUMBER -- see amni_efi_scm_send/recv. round 247: scm_data/scm_size/scm_cap ALSO carry a memfd/file-kind fd's own content pointer+size+capacity -- round 236's own fix only restored pipe_idx/evcount, which are meaningless for FK_MEMFD (whose real content lives in PER-FD .data/.size/.cap, not the shared g_pipes[] array), so a passed memfd's receiver got a phantom, empty fd instead of the same underlying content. Safe to copy the raw .data POINTER through the queue directly since this OS is single-CR3 (one shared address space across all process contexts) -- unlike a real multi-address-space OS, the pointer stays valid regardless of which "process" dereferences it. */
void amni_efi_shutdown(int fd, int how){ if(fd<3||fd>=EFI_NFD||!g_files[fd].used||g_files[fd].kind!=FK_UNIX)return; if(how>=1){ int pw=g_files[fd].pipe_idx; if(pw>=0&&pw<EFI_NPIPE&&g_pipes[pw].used)g_pipes[pw].shutwr=1; } if(how==0||how==2){ int pr=(int)g_files[fd].evcount; if(pr>=0&&pr<EFI_NPIPE&&g_pipes[pr].used)g_pipes[pr].shutwr=1; } } /* shutdown(SHUT_WR): mark our write pipe closed so the PEER (which reads it via its evcount) sees EOF + POLLHUP -- wine's sock_check_pollhup() needs this */
static uint64_t efi_pipe_wr(int pi,const uint8_t* s,uint64_t len){ uint64_t avail=g_pipes[pi].wpos-g_pipes[pi].rpos; uint64_t room=EFI_PIPE_CAP-avail; uint64_t n=len<room?len:room; uint64_t w=g_pipes[pi].wpos%EFI_PIPE_CAP; uint64_t first=EFI_PIPE_CAP-w; first=n<first?n:first; for(uint64_t i=0;i<first;i++)g_pipes[pi].buf[w+i]=s[i]; for(uint64_t i=first;i<n;i++)g_pipes[pi].buf[i-first]=s[i]; g_pipes[pi].wpos+=n; return n; }
static uint64_t efi_pipe_rd(int pi,uint8_t* d,uint64_t len){ uint64_t avail=g_pipes[pi].wpos-g_pipes[pi].rpos; uint64_t n=len<avail?len:avail; uint64_t r=g_pipes[pi].rpos%EFI_PIPE_CAP; uint64_t first=EFI_PIPE_CAP-r; first=n<first?n:first; for(uint64_t i=0;i<first;i++)d[i]=g_pipes[pi].buf[r+i]; for(uint64_t i=first;i<n;i++)d[i]=g_pipes[pi].buf[i-first]; g_pipes[pi].rpos+=n; return n; }
static int xpath_is(const char* k); static int xsrv_open(int cfd,int c2s,int s2c); static void xsrv_pump_fd(int fd); static void xsrv_close_fd(int fd); static void xsrv_deliver_input(int wmid,int etype,int detail,int rx,int ry);
#define EFI_NEP 8
#define EFI_NINT 64
static struct { int used; struct { int used; int fd; uint32_t events; uint64_t data; } in[EFI_NINT]; } g_epolls[EFI_NEP];
#define EFI_NUNIX 8
static struct { int used,listening,lfd,qn,lgrp; char path[108]; int q_c2s[4],q_s2c[4],q_cgrp[4]; } g_unixln[EFI_NUNIX];
static int efi_fd_readable(int fd){ if(fd<3||fd>=EFI_NFD||!g_files[fd].used)return 0; if(g_files[fd].kind==FK_RANDOM)return 1; if(g_files[fd].kind==FK_EVENTFD)return g_files[fd].evcount>0; if(g_files[fd].kind==FK_PIPE_R){int pi=g_files[fd].pipe_idx; return pipe_live(pi,g_files[fd].pipe_gen)&&g_pipes[pi].wpos>g_pipes[pi].rpos;} if(g_files[fd].kind==FK_UNIX){ for(int i=0;i<EFI_NUNIX;i++)if(g_unixln[i].used&&g_unixln[i].listening&&g_unixln[i].lfd==fd)return g_unixln[i].qn>0; xsrv_pump_fd(fd); int pi=(int)g_files[fd].evcount; if(pi>=0&&pi<EFI_NPIPE&&g_pipes[pi].used&&((g_pipes[pi].scmn>0)||(g_pipes[pi].wpos>g_pipes[pi].rpos)||g_pipes[pi].shutwr)) return 1; if(!pipe_live(pi,g_files[fd].pipe_gen2))return 0; return (g_pipes[pi].scmn>0)||(g_pipes[pi].wpos>g_pipes[pi].rpos)||g_pipes[pi].shutwr;} if(g_files[fd].kind==FK_INPUT){amni_kbd_ps2_poll();return g_inring.rd!=g_inring.wr;} if(g_files[fd].kind==FK_SOCKET)return (g_syscall_ctx&&g_syscall_ctx->tcp_poll&&(g_syscall_ctx->tcp_poll(g_files[fd].pipe_idx,1)&1))?1:0; if(g_files[fd].kind==FK_UDP)return 1; if(g_files[fd].kind==FK_TIMERFD)return (g_files[fd].evcount!=0&&__builtin_ia32_rdtsc()>=g_files[fd].evcount)?1:0; if(g_files[fd].kind==FK_EPOLL){ int ep=g_files[fd].pipe_idx; if(ep<0||ep>=EFI_NEP||!g_epolls[ep].used)return 0; for(int j=0;j<EFI_NINT;j++)if(g_epolls[ep].in[j].used){ int f2=g_epolls[ep].in[j].fd; if(f2>=0&&f2<EFI_NFD&&g_files[f2].used&&g_files[f2].kind!=FK_EPOLL&&efi_fd_readable(f2))return 1; } return 0; } /* poll/select on an epoll fd (wineserver's main loop) must report readable when any watched fd is ready -- else the server parks forever */ if(g_files[fd].kind==FK_FILE)return 1; return 0; }
static int g_stdio_closed=0;
static int efi_fd_slot_busy_any(int k){ if(k<0||k>=EFI_NFD)return 1; if(g_fd_unix_pin[k])return 1; if(g_files[k].used)return 1; for(int g=0;g<FDTAB_NCTX;g++){ if(!g_fdsave_valid[g])continue; efi_file_t* e=&g_fdsave[g][k]; if(e->used&&e->kind==FK_UNIX)return 1; } return 0; } static int efi_fd_alloc(void){ int i=-1; for(int s=0;s<3;s++)if(g_stdio_closed&(1<<s)){ g_stdio_closed&=~(1<<s); i=s; break; } if(i<0){ for(int k=3;k<EFI_NFD;k++)if(!efi_fd_slot_busy_any(k)){ i=k; break; } } if(i<0)return -24; for(int j=0;j<128;j++)g_files[i].wpath[j]=0; g_files[i].used=1; g_files[i].writing=0; g_files[i].isdir=0; g_files[i].kind=FK_FILE; g_files[i].mmaped=0; g_files[i].evcount=0; g_files[i].pipe_idx=-1; g_files[i].pipe_gen=0; g_files[i].pipe_gen2=0; g_files[i].ux_role=0; g_files[i].data=0; g_files[i].size=0; g_files[i].pos=0; g_files[i].cap=0; g_files[i].cloexec=0; return i; }
static int64_t efi_sys_eventfd(uint64_t initval){ int fd=efi_fd_alloc(); if(fd<0)return fd; g_files[fd].kind=FK_EVENTFD; g_files[fd].evcount=initval; if(g_trc){ trc("[efd"); trcx((uint64_t)fd); trc("]"); } return fd; }
static int64_t efi_sys_socket(int domain, int type, int proto){ (void)proto; if(domain==1){ (void)type; int u=efi_fd_alloc(); if(u<0)return u; g_files[u].kind=FK_UNIX; g_files[u].pipe_idx=-1; g_files[u].evcount=(uint64_t)-1; return u; } if(domain!=2)return -97; int fd=efi_fd_alloc(); if(fd<0)return fd; g_files[fd].evcount=(uint64_t)type; int base=type&0xff, nb=(type&0x800)?1:0; if(base==2){ g_files[fd].kind=FK_UDP; g_files[fd].pipe_idx=(g_syscall_ctx&&g_syscall_ctx->udp_socket)?g_syscall_ctx->udp_socket():-1; } else { g_files[fd].kind=FK_SOCKET; g_files[fd].pipe_idx=(g_syscall_ctx&&g_syscall_ctx->tcp_socket)?g_syscall_ctx->tcp_socket(nb):-1; } return fd; }
static int64_t efi_sys_connect(int fd, uint32_t ip, uint16_t port){ if(fd<3||fd>=EFI_NFD||!g_files[fd].used)return -88; if(g_files[fd].kind==FK_UDP){ g_files[fd].size=((uint64_t)ip<<16)|(uint64_t)port; return 0; } if(g_files[fd].kind!=FK_SOCKET)return -88; if(!g_syscall_ctx||!g_syscall_ctx->tcp_connect)return -101; uint8_t a[4]={(uint8_t)(ip>>24),(uint8_t)(ip>>16),(uint8_t)(ip>>8),(uint8_t)ip}; return g_syscall_ctx->tcp_connect(g_files[fd].pipe_idx,a,port); }
static int64_t efi_sys_send(int fd, const void* buf, uint64_t len){ if(fd<3||fd>=EFI_NFD||!g_files[fd].used||g_files[fd].kind!=FK_SOCKET||!buf)return -88; if(!g_syscall_ctx||!g_syscall_ctx->tcp_send)return -32; int s=g_syscall_ctx->tcp_send(g_files[fd].pipe_idx,(const uint8_t*)buf,(uint32_t)len); return s<0?-32:(int64_t)s; }
static int64_t efi_sys_recv(int fd, void* buf, uint64_t len){ if(fd<3||fd>=EFI_NFD||!g_files[fd].used||g_files[fd].kind!=FK_SOCKET||!buf)return -88; if(!g_syscall_ctx||!g_syscall_ctx->tcp_recv)return 0; int r=g_syscall_ctx->tcp_recv(g_files[fd].pipe_idx,(uint8_t*)buf,(uint32_t)len); return (int64_t)r; }
static int64_t efi_sys_sendto(int fd, const void* buf, uint64_t len, const void* addr){ if(fd<3||fd>=EFI_NFD||!g_files[fd].used||!buf)return -88; if(g_files[fd].kind==FK_UDP){ if(!g_syscall_ctx||!g_syscall_ctx->udp_sendto)return -22; uint32_t ip; uint16_t port; if(addr){ const uint8_t* a=(const uint8_t*)addr; port=(uint16_t)((a[2]<<8)|a[3]); ip=((uint32_t)a[4]<<24)|((uint32_t)a[5]<<16)|((uint32_t)a[6]<<8)|a[7]; } else if(g_files[fd].size){ ip=(uint32_t)(g_files[fd].size>>16); port=(uint16_t)(g_files[fd].size&0xFFFF); } else return -22; int s=g_syscall_ctx->udp_sendto(g_files[fd].pipe_idx,ip,port,(const uint8_t*)buf,(uint32_t)len); return s<0?(int64_t)s:(int64_t)s; } if(g_files[fd].kind==FK_SOCKET){ if(!g_syscall_ctx||!g_syscall_ctx->tcp_send)return -32; int s=g_syscall_ctx->tcp_send(g_files[fd].pipe_idx,(const uint8_t*)buf,(uint32_t)len); return s<0?-32:(int64_t)s; } if(g_files[fd].kind==FK_UNIX){ int pi=g_files[fd].pipe_idx; if(!pipe_live(pi,g_files[fd].pipe_gen)){ extern int g_wine_test; static int pgw=0; if(g_wine_test&&pgw++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[PIPE-STALE-WR fd="; for(int z=0;m[z];z++)pc(m[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)fd>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); } return -9; } uint64_t w=efi_pipe_wr(pi,(const uint8_t*)buf,len); { extern int g_wine_test; static int st=0; if(g_wine_test&&st++<60&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[STW fd="; for(int z=0;m[z];z++)pc(m[z]); pc((char)('0'+(fd/10))); pc((char)('0'+(fd%10))); const char* p2=" pi="; for(int z=0;p2[z];z++)pc(p2[z]); pc((char)('0'+(pi/10))); pc((char)('0'+(pi%10))); const char* l2=" len="; for(int z=0;l2[z];z++)pc(l2[z]); for(int z=16;z>=0;z-=4){int dd=(int)((len>>z)&0xf);pc((char)(dd<10?'0'+dd:'a'+dd-10));} const char* w2=" w="; for(int z=0;w2[z];z++)pc(w2[z]); for(int z=16;z>=0;z-=4){int dd=(int)((w>>z)&0xf);pc((char)(dd<10?'0'+dd:'a'+dd-10));} pc(']'); } } return (w==0&&len)?(int64_t)-11:(int64_t)w; } return -88; } /* round 226: FK_UNIX full-pipe -> -EAGAIN (see efi_sys_write) */
static int64_t efi_sys_recvfrom(int fd, void* buf, uint64_t len, void* addr){ if(fd>=3&&fd<EFI_NFD&&(!g_files[fd].used||(g_files[fd].kind!=FK_UNIX&&g_files[fd].kind!=FK_SOCKET&&g_files[fd].kind!=FK_UDP))){ int found=-1; int want_tid=0; { extern int amni_linux_cur_tid(void); want_tid=amni_linux_cur_tid(); } for(int pass=0;pass<3&&found<0;pass++){ for(int gi=0;gi<FDTAB_NCTX;gi++){ if(!g_fdsave_valid[gi])continue; if(pass==0&&(want_tid<=1||g_fdgrp_idx[gi]!=want_tid))continue; if(pass==1&&gi==0)continue; efi_file_t* e=&g_fdsave[gi][fd]; if(!e->used)continue; int k=e->kind; if(k==FK_UNIX||k==FK_SOCKET||k==FK_UDP){ found=gi; break; } } } if(found>=0){ amni_efi_fdtab_save(g_cur_fdgrp); amni_efi_fdtab_load(found); g_cur_fdgrp=found; { extern int g_wine_test; static int rr=0; if(g_wine_test&&rr++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[RD-FDGRP-RECOVER fd="; for(int z=0;m[z];z++)pc(m[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)fd>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m2=" g="; for(int z=0;m2[z];z++)pc(m2[z]); pc((char)('0'+(found/10))); pc((char)('0'+(found%10))); pc(']'); } } } } if(fd<3||fd>=EFI_NFD||!g_files[fd].used||!buf)return -88; if(g_files[fd].kind==FK_UDP){ if(!g_syscall_ctx||!g_syscall_ctx->udp_recvfrom)return 0; uint32_t ip=0; uint16_t port=0; int r=g_syscall_ctx->udp_recvfrom(g_files[fd].pipe_idx,(uint8_t*)buf,(uint32_t)len,&ip,&port); if(r>0&&addr){ uint8_t* a=(uint8_t*)addr; for(int i=0;i<16;i++)a[i]=0; a[0]=2; a[2]=(uint8_t)(port>>8); a[3]=(uint8_t)port; a[4]=(uint8_t)(ip>>24); a[5]=(uint8_t)(ip>>16); a[6]=(uint8_t)(ip>>8); a[7]=(uint8_t)ip; } return (int64_t)r; } if(g_files[fd].kind==FK_SOCKET){ if(!g_syscall_ctx||!g_syscall_ctx->tcp_recv)return 0; int r=g_syscall_ctx->tcp_recv(g_files[fd].pipe_idx,(uint8_t*)buf,(uint32_t)len); return (int64_t)r; } if(g_files[fd].kind==FK_UNIX){ xsrv_pump_fd(fd); int pi=(int)g_files[fd].evcount; if(!pipe_live(pi,g_files[fd].pipe_gen2)){ extern int g_wine_test; static int pg=0; if(g_wine_test&&pg++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[PIPE-STALE-RD fd="; for(int z=0;m[z];z++)pc(m[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)fd>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m2=" pi="; for(int z=0;m2[z];z++)pc(m2[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)pi>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); } return -9; } if(g_pipes[pi].scmn==0&&len==8&&(g_pipes[pi].wpos-g_pipes[pi].rpos)>=16){ unix_poison_drain(fd,pi); return g_pipes[pi].shutwr?0:-11; } uint64_t avail=g_pipes[pi].wpos-g_pipes[pi].rpos; /* round 258: SCM message boundary -- if an SCM entry is pending, cap the readable span to that message's byte range so send_client_fd (4) and send_fd (8) cannot be fused into one recvmsg */ if(g_pipes[pi].scmn>0&&g_pipes[pi].scmpos[0]>g_pipes[pi].rpos){ uint64_t mlen=g_pipes[pi].scmpos[0]-g_pipes[pi].rpos; if(mlen>0&&mlen<avail)avail=mlen; { extern int g_wine_test; static int rv48=0; if(g_wine_test&&mlen==4&&len>=8&&rv48++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[RV4-WANT8 fd="; for(int z=0;m[z];z++)pc(m[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)fd>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m2=" pi="; for(int z=0;m2[z];z++)pc(m2[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)pi>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); } } } { extern int g_wine_test; static int rt=0; if(g_wine_test&&avail>0&&rt++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[STR fd="; for(int z=0;m[z];z++)pc(m[z]); pc((char)('0'+(fd/10))); pc((char)('0'+(fd%10))); const char* p2=" pi="; for(int z=0;p2[z];z++)pc(p2[z]); pc((char)('0'+(pi/10))); pc((char)('0'+(pi%10))); const char* a2=" avail="; for(int z=0;a2[z];z++)pc(a2[z]); for(int z=16;z>=0;z-=4){int dd=(int)((avail>>z)&0xf);pc((char)(dd<10?'0'+dd:'a'+dd-10));} pc(']'); } } if(avail==0)return -11; (void)addr; return (int64_t)efi_pipe_rd(pi,(uint8_t*)buf,len); } return -88; }
static int64_t efi_sys_fcntl(int fd, int cmd, int arg){ if(fd<0||fd>=EFI_NFD)return -9; if(cmd==1){ return (fd>=3&&g_files[fd].used&&g_files[fd].cloexec)?1:0; } if(cmd==2){ if(fd>=3&&g_files[fd].used)g_files[fd].cloexec=(arg&1)?1:0; return 0; } if(cmd==0||cmd==1030){ if(fd<3||!g_files[fd].used)return -9; int nf=-1; for(int i=(arg<3?3:arg);i<EFI_NFD;i++)if(!g_files[i].used){nf=i;break;} if(nf<0)return -24; if(efi_sys_dup2(fd,nf)<0)return -24; g_files[nf].cloexec=(cmd==1030)?1:0; return nf; } if(cmd==3){ int nb=(fd>=0&&fd<EFI_NFD&&g_files[fd].used&&g_files[fd].nb)?0x800:0; return (int64_t)(2|nb); } if(cmd==4){ if(fd>=0&&fd<EFI_NFD&&g_files[fd].used)g_files[fd].nb=(arg&0x800)?1:0; if(fd>=3&&g_files[fd].used&&g_files[fd].kind==FK_SOCKET&&g_syscall_ctx&&g_syscall_ctx->tcp_setnb)g_syscall_ctx->tcp_setnb(g_files[fd].pipe_idx,(arg&0x800)?1:0); return 0; } return 0; }
static int64_t efi_sys_timerfd_create(int clockid, int flags){ (void)clockid;(void)flags; int fd=efi_fd_alloc(); if(fd<0)return fd; g_files[fd].kind=FK_TIMERFD; g_files[fd].evcount=0; g_files[fd].size=0; return fd; }
static int64_t efi_sys_timerfd_settime(int fd, int flags, const void* newval, void* oldval){ (void)flags; if(fd<3||fd>=EFI_NFD||!g_files[fd].used||g_files[fd].kind!=FK_TIMERFD||!newval)return -9; const uint64_t* t=(const uint64_t*)newval; uint64_t iv=t[0]*1000000000ull+t[1], vv=t[2]*1000000000ull+t[3]; if(oldval){ uint64_t* o=(uint64_t*)oldval; for(int i=0;i<4;i++)o[i]=0; } g_files[fd].size=iv; g_files[fd].evcount=vv?(__builtin_ia32_rdtsc()+vv):0; return 0; }
static int64_t efi_sys_epoll(void){ int ep=-1; for(int i=0;i<EFI_NEP;i++)if(!g_epolls[i].used){ep=i;break;} if(ep<0)return -24; int fd=efi_fd_alloc(); if(fd<0)return fd; g_files[fd].kind=FK_EPOLL; g_files[fd].pipe_idx=ep; for(int j=0;j<EFI_NINT;j++)g_epolls[ep].in[j].used=0; g_epolls[ep].used=1; if(g_trc){ trc("[epcreate"); trcx((uint64_t)fd); trc("]"); } return fd; }
static int64_t efi_sys_epoll_ctl(int epfd, int op, int fd, uint32_t events, uint64_t data){ if(g_trc){ trc("[epctl ep"); trcx((uint64_t)epfd); trc(" op"); trcx((uint64_t)op); trc(" fd"); trcx((uint64_t)fd); trc(" ev"); trcx((uint64_t)events); trc("]"); } if(epfd<3||epfd>=EFI_NFD||!g_files[epfd].used||g_files[epfd].kind!=FK_EPOLL)return -9; int ep=g_files[epfd].pipe_idx; if(ep<0||ep>=EFI_NEP||!g_epolls[ep].used)return -9; if(op==1){ for(int j=0;j<EFI_NINT;j++)if(!g_epolls[ep].in[j].used){ g_epolls[ep].in[j].used=1; g_epolls[ep].in[j].fd=fd; g_epolls[ep].in[j].events=events; g_epolls[ep].in[j].data=data; return 0; } return -28; } if(op==3){ for(int j=0;j<EFI_NINT;j++)if(g_epolls[ep].in[j].used&&g_epolls[ep].in[j].fd==fd){ g_epolls[ep].in[j].events=events; g_epolls[ep].in[j].data=data; return 0; } return -2; } if(op==2){ for(int j=0;j<EFI_NINT;j++)if(g_epolls[ep].in[j].used&&g_epolls[ep].in[j].fd==fd){ g_epolls[ep].in[j].used=0; return 0; } return -2; } return -22; }
static int efi_fd_writable(int fd){ if(fd==1||fd==2)return 1; if(fd<=0||fd>=EFI_NFD||!g_files[fd].used)return 0; if(g_files[fd].kind==FK_SOCKET)return (g_syscall_ctx&&g_syscall_ctx->tcp_poll&&(g_syscall_ctx->tcp_poll(g_files[fd].pipe_idx,1)&4))?1:0; if(g_files[fd].kind==FK_PIPE_W){int pi=g_files[fd].pipe_idx; return pi>=0&&g_pipes[pi].used&&(g_pipes[pi].wpos-g_pipes[pi].rpos)<EFI_PIPE_CAP;} if(g_files[fd].kind==FK_UNIX){int pi=g_files[fd].pipe_idx; return pi>=0&&pi<EFI_NPIPE&&g_pipes[pi].used&&(g_pipes[pi].wpos-g_pipes[pi].rpos)<EFI_PIPE_CAP;} if(g_files[fd].kind==FK_PIPE_R)return 0; return 1; }
static int efi_fd_hup(int fd){ if(fd<3||fd>=EFI_NFD||!g_files[fd].used)return 0; int k=g_files[fd].kind; if(k==FK_PIPE_R){int pi=g_files[fd].pipe_idx; return pi>=0&&pi<EFI_NPIPE&&g_pipes[pi].used&&g_pipes[pi].refs<=1;} if(k==FK_UNIX){int pi=(int)g_files[fd].evcount; return pi>=0&&pi<EFI_NPIPE&&g_pipes[pi].used&&(g_pipes[pi].refs<=1||g_pipes[pi].shutwr);} return 0; }
static int efi_epoll_scan(int ep, void* out, int maxevents){ uint8_t* o=(uint8_t*)out; int n=0; int rj[EFI_NINT]; int rfd[EFI_NINT]; uint32_t rgot[EFI_NINT]; int rc=0; for(int j=0;j<EFI_NINT;j++){ if(!g_epolls[ep].in[j].used)continue; int fd=g_epolls[ep].in[j].fd; uint32_t want=g_epolls[ep].in[j].events,got=0; if(efi_fd_readable(fd))got|=1u; if((want&4u)&&efi_fd_writable(fd))got|=4u; if(efi_fd_hup(fd))got|=0x10u; { extern int g_wine_test; if(g_wine_test&&!(got&1u)&&fd>=0&&fd<EFI_NFD&&g_files[fd].used&&g_files[fd].kind==FK_UNIX){ int pr=(int)g_files[fd].evcount; if(pr>=0&&pr<EFI_NPIPE&&g_pipes[pr].used&&(g_pipes[pr].wpos>g_pipes[pr].rpos||g_pipes[pr].scmn>0||g_pipes[pr].shutwr)){ got|=1u; static int ef=0; if(ef++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[R303-FORCE-IN fd="; for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]); for(int z=8;z>=0;z-=4){int d=(int)(((uint32_t)fd>>z)&0xf); g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));} g_syscall_ctx->ser_putc(']');} } } } if(!got)continue; rj[rc]=j; rfd[rc]=fd; rgot[rc]=got; rc++; } /* emit in ASCENDING fd order so the lower connection/msg fd (carrying wine's fd-passing send_fds) is always handled before the higher request fd -- otherwise the init_first_thread handler looks up reply_fd before receive_fd has cached it and kills the thread */ int cap=maxevents; { int lo=-1; for(int t=0;t<rc;t++)if(lo<0||rfd[t]<lo)lo=rfd[t]; if(lo>=0&&lo<EFI_NFD&&g_files[lo].used&&g_files[lo].kind==FK_UNIX){ int pr=(int)g_files[lo].evcount; if(pr>=0&&pr<EFI_NPIPE&&g_pipes[pr].used&&g_pipes[pr].scmn>0&&(g_pipes[pr].wpos-g_pipes[pr].rpos)>=8)cap=1; } } /* if the lowest connection fd still has queued SCM fds (undelivered fd-passing), hand wine ONLY that one so it fully drains receive_fd before reaching a higher request fd */ for(int s=0;s<rc&&n<cap;s++){ int mi=s; for(int t=s+1;t<rc;t++)if(rfd[t]<rfd[mi])mi=t; if(mi!=s){ int a=rj[s];rj[s]=rj[mi];rj[mi]=a; int b2=rfd[s];rfd[s]=rfd[mi];rfd[mi]=b2; uint32_t c=rgot[s];rgot[s]=rgot[mi];rgot[mi]=c; } uint8_t* e=o+(uint64_t)n*12; *(uint32_t*)(void*)(e+0)=rgot[s]; uint64_t d=g_epolls[ep].in[rj[s]].data; for(int b=0;b<8;b++)e[4+b]=(uint8_t)(d>>(b*8)); n++; } return n; }
static int efi_poll_scan(uint8_t* p, uint64_t nfds){ int rdy=0; for(uint64_t i=0;i<nfds;i++){ uint8_t* e=p+i*8; int fd=*(int*)(void*)e; short ev=*(short*)(void*)(e+4); short re=0; if(fd>=0){ if((ev&0x1)&&efi_fd_readable(fd))re|=0x1; if((ev&0x4)&&efi_fd_writable(fd))re|=0x4; if(efi_fd_hup(fd))re|=0x10; } *(short*)(void*)(e+6)=re; if(re)rdy++; } return rdy; }
static int64_t efi_sys_poll(void* fds, uint64_t nfds, int timeout){ if(!fds&&nfds)return -14; uint8_t* p=(uint8_t*)fds; int n=efi_poll_scan(p,nfds); if(n>0||timeout==0)return n; int budget=(timeout<0||timeout>8000)?8000:timeout; for(int el=0; el<budget; el+=2){ if(g_pump)g_pump(); n=efi_poll_scan(p,nfds); if(n>0)return n; if(g_syscall_ctx&&g_syscall_ctx->bs)g_syscall_ctx->bs->stall(2000); n=efi_poll_scan(p,nfds); if(n>0)return n; } return efi_poll_scan(p,nfds); }
static int64_t efi_sys_epoll_wait(int epfd, void* out, int maxevents, int timeout){ if(epfd<3||epfd>=EFI_NFD||!g_files[epfd].used||g_files[epfd].kind!=FK_EPOLL||!out)return -9; int ep=g_files[epfd].pipe_idx; if(ep<0||ep>=EFI_NEP||!g_epolls[ep].used)return -9; int n=efi_epoll_scan(ep,out,maxevents); if(n<=0&&timeout==0){ extern int g_wine_test; if(g_wine_test){ for(int w=0;w<16;w++){ if(g_pump)g_pump(); n=efi_epoll_scan(ep,out,maxevents); if(n>0){ static int er=0; if(er++<30&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[R302-EPREADY]";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);} return n; } } } } if(n>0||timeout==0)return n; if(g_trc){ trc("[epblk ep"); trcx((uint64_t)epfd); trc(" to="); trcx((uint64_t)(uint32_t)timeout); for(int j=0;j<EFI_NINT;j++)if(g_epolls[ep].in[j].used){ trc(" fd"); trcx((uint64_t)g_epolls[ep].in[j].fd); trc(":ev"); trcx((uint64_t)g_epolls[ep].in[j].events); trc(":k"); trcx((uint64_t)(g_epolls[ep].in[j].fd>=0&&g_epolls[ep].in[j].fd<EFI_NFD&&g_files[g_epolls[ep].in[j].fd].used?g_files[g_epolls[ep].in[j].fd].kind:99)); } trc("]"); } int budget=(timeout<0||timeout>8000)?8000:timeout; for(int el=0; el<budget; el+=2){ if(g_pump)g_pump(); n=efi_epoll_scan(ep,out,maxevents); if(n>0)return n; if(g_syscall_ctx&&g_syscall_ctx->bs)g_syscall_ctx->bs->stall(2000); n=efi_epoll_scan(ep,out,maxevents); if(n>0)return n; } return efi_epoll_scan(ep,out,maxevents); }
static int64_t efi_sys_pipe(int* fds){ if(!fds)return -14; int pi; for(pi=0;pi<EFI_NPIPE;pi++)if(!g_pipes[pi].used)break; if(pi==EFI_NPIPE)return -24; int r=efi_fd_alloc(); if(r<0)return r; int w=efi_fd_alloc(); if(w<0){ g_files[r].used=0; return w; } g_pipes[pi].used=1; g_pipes[pi].refs=2; g_pipes[pi].wpos=0; g_pipes[pi].rpos=0; g_pipes[pi].gen++; if(!g_pipes[pi].gen)g_pipes[pi].gen=1; g_files[r].kind=FK_PIPE_R; g_files[r].pipe_idx=pi; g_files[r].pipe_gen=g_pipes[pi].gen; g_files[w].kind=FK_PIPE_W; g_files[w].pipe_idx=pi; g_files[w].pipe_gen=g_pipes[pi].gen; fds[0]=r; fds[1]=w; if(g_trc){ trc("[pipe r"); trcx((uint64_t)r); trc(" w"); trcx((uint64_t)w); trc("]"); } return 0; }
static int64_t efi_sys_dup2(int oldfd,int newfd){ if(oldfd<3||oldfd>=EFI_NFD||!g_files[oldfd].used||newfd<0||newfd>=EFI_NFD)return -9; if(oldfd==newfd)return newfd; (newfd>=3&&g_files[newfd].used)?efi_sys_close(newfd):0; g_files[newfd]=g_files[oldfd]; g_files[newfd].cloexec=0; int pi=g_files[newfd].pipe_idx; ((g_files[newfd].kind==FK_PIPE_R||g_files[newfd].kind==FK_PIPE_W||g_files[newfd].kind==FK_UNIX)&&pi>=0&&pi<EFI_NPIPE&&g_pipes[pi].used)?(g_pipes[pi].refs++,0):0; { int pe=(int)g_files[newfd].evcount; if(g_files[newfd].kind==FK_UNIX&&pe>=0&&pe<EFI_NPIPE&&g_pipes[pe].used)g_pipes[pe].refs++; } /* FK_UNIX has TWO pipes (pipe_idx + evcount); ref BOTH on dup, else the SCM_RIGHTS dup+close under-refs the evcount pipe -> efi_fd_hup falsely fires -> wineserver tears down the live connection */ (g_files[newfd].kind==FK_FILE&&!g_files[newfd].mmaped&&!g_files[newfd].writing)?fref_add(g_files[newfd].data):(void)0; return newfd; }
static int64_t efi_sys_dup(int oldfd){ if(oldfd<3||oldfd>=EFI_NFD||!g_files[oldfd].used)return -9; int nf=efi_fd_alloc(); if(nf<0)return nf; return efi_sys_dup2(oldfd,nf); }
static int64_t efi_sys_socketpair(int domain,int type,int proto,int* sv){ (void)type;(void)proto; if(domain!=1||!sv)return -22; int pab,pba; for(pab=0;pab<EFI_NPIPE;pab++)if(!g_pipes[pab].used)break; if(pab==EFI_NPIPE)return -24; g_pipes[pab].used=1; for(pba=0;pba<EFI_NPIPE;pba++)if(!g_pipes[pba].used)break; if(pba==EFI_NPIPE){ g_pipes[pab].used=0; return -24; } int a=efi_fd_alloc(); if(a<0){ g_pipes[pab].used=0; return a; } int b=efi_fd_alloc(); if(b<0){ g_pipes[pab].used=0; g_files[a].used=0; return b; } g_pipes[pab].used=1; g_pipes[pab].refs=2; g_pipes[pab].wpos=0; g_pipes[pab].rpos=0; g_pipes[pab].gen++; if(!g_pipes[pab].gen)g_pipes[pab].gen=1; g_pipes[pba].used=1; g_pipes[pba].refs=2; g_pipes[pba].wpos=0; g_pipes[pba].rpos=0; g_pipes[pba].gen++; if(!g_pipes[pba].gen)g_pipes[pba].gen=1; g_files[a].kind=FK_UNIX; g_files[a].pipe_idx=pab; g_files[a].evcount=(uint64_t)pba; g_files[a].pipe_gen=g_pipes[pab].gen; g_files[a].pipe_gen2=g_pipes[pba].gen; g_files[a].ux_role=1; if(a>=0&&a<EFI_NFD)g_fd_unix_pin[a]=1; g_files[b].kind=FK_UNIX; g_files[b].pipe_idx=pba; g_files[b].evcount=(uint64_t)pab; g_files[b].pipe_gen=g_pipes[pba].gen; g_files[b].pipe_gen2=g_pipes[pab].gen; g_files[b].ux_role=1; if(b>=0&&b<EFI_NFD)g_fd_unix_pin[b]=1; sv[0]=a; sv[1]=b; return 0; }
static char g_cwd[256] = "/";
static void efi_unix_resolve(const char* k, char* full) { /* resolve an AF_UNIX path against cwd: wineserver binds the RELATIVE "socket" (it chdir'd into the server dir) but wine connects to the ABSOLUTE path -- resolve so they match */
    int fi = 0;
    if (k[0] == '/') { for (int i = 0; k[i] && fi < 118; i++) full[fi++] = k[i]; }
    else { for (int i = 0; g_cwd[i] && fi < 118; i++) full[fi++] = g_cwd[i]; if (fi == 0 || full[fi-1] != '/') { if (fi < 118) full[fi++] = '/'; } for (int i = 0; k[i] && fi < 118; i++) full[fi++] = k[i]; }
    full[fi] = 0;
}
static int efi_unix_patheq(const char* a,const char* b){ for(int i=0;i<108;i++){ if(a[i]!=b[i])return 0; if(!a[i])return 1; } return 1; }
static int efi_unix_find(const char* path){ for(int i=0;i<EFI_NUNIX;i++)if(g_unixln[i].used&&efi_unix_patheq(g_unixln[i].path,path))return i; return -1; }
int amni_efi_unix_exists(const char* path){ if(!path||!path[0])return 0; char k[120]; efi_unix_resolve(path,k); return efi_unix_find(k)>=0?1:0; } /* a bound AF_UNIX socket path EXISTS (report S_IFSOCK) for wine64's lstat/stat readiness check -- our sockets live in g_unixln, not the FS, so a plain open() of the path fails */
static int64_t efi_sys_bind(int fd,const void* addr,int addrlen){ (void)addrlen; if(fd<3||fd>=EFI_NFD||!g_files[fd].used)return -9; if(g_files[fd].kind!=FK_UNIX||!addr)return 0; const char* path=(const char*)addr+2; const char* k0=(path[0]==0)?path+1:path; if(!k0[0])return -22; char k[120]; efi_unix_resolve(k0,k); int s=efi_unix_find(k); if(s>=0&&g_unixln[s].used)return -98; if(s<0){ for(s=0;s<EFI_NUNIX;s++)if(!g_unixln[s].used)break; if(s==EFI_NUNIX)return -28; } g_unixln[s].used=1; g_unixln[s].listening=0; g_unixln[s].lfd=fd; g_unixln[s].qn=0; g_unixln[s].lgrp=g_cur_fdgrp; for(int i=0;i<108;i++){ g_unixln[s].path[i]=k[i]; if(!k[i])break; } return 0; }
static int64_t efi_sys_listen(int fd,int backlog){ (void)backlog; for(int i=0;i<EFI_NUNIX;i++)if(g_unixln[i].used&&g_unixln[i].lfd==fd){ g_unixln[i].listening=1; g_unixln[i].lgrp=g_cur_fdgrp; return 0; } return 0; }
void amni_efi_unix_reset_all(void){ for(int i=0;i<EFI_NUNIX;i++){ g_unixln[i].used=0; g_unixln[i].listening=0; g_unixln[i].lfd=0; g_unixln[i].qn=0; g_unixln[i].lgrp=0; } } /* clear ALL AF_UNIX bind/listen registrations (e.g. wineserver's socket lock): g_unixln[] is a global table with no per-close cleanup, so a killed/reexec'd wineserver leaves a permanently-stale "listening" entry that a fresh server can't rebind + a fresh client wrongly treats as a live connectable server ("wine server seems to be running, but I cannot connect to it"). Call this whenever the whole wine session is intentionally restarted (REEXEC) so the new attempt starts with a clean socket namespace. */
void amni_efi_exec_cloexec(void){ for(int i=3;i<EFI_NFD;i++) if(g_files[i].used && g_files[i].cloexec) efi_sys_close(i); } /* close-on-exec: drop CLOEXEC fds (e.g. wine's posix_spawn status-pipe write end) so the parent's read sees EOF = child started */
int amni_efi_pipe_used_count(void){ int n=0; for(int i=0;i<EFI_NPIPE;i++)if(g_pipes[i].used)n++; return n; }
int amni_efi_curtable_used_count(void){ int n=0; for(int i=0;i<EFI_NFD;i++)if(g_files[i].used)n++; return n; } /* round 246: count used slots in the CURRENTLY-ACTIVE per-process fd table (g_files, EFI_NFD=128 -- distinct from the shared g_pipes/g_unixln pools already ruled out). Checks whether ONE specific process's own 128-slot table (round 225's per-process tables) is what's actually nearing exhaustion, causing wineserver's "too many opened files" error, even though the shared pools have plenty of room. */
int amni_efi_unixln_used_count(void){ int n=0; for(int i=0;i<EFI_NUNIX;i++)if(g_unixln[i].used)n++; return n; } /* round 246: EFI_NUNIX is only 8 slots (the AF_UNIX listening-socket registration table, distinct from the g_pipes pool) -- check this too, since round 246's own pipe-pool count (12/32, nowhere near exhaustion) ruled that pool out as the cause of wineserver's "too many opened files" error. */
/* round 246: count how many of the EFI_NPIPE (32) shared pipe-pool slots are currently occupied -- to check whether wineserver's "failed to remap the process USD: -1073741537 (STATUS_TOO_MANY_OPENED_FILES)" (round 245's own new blocker) reflects genuine exhaustion of this small, globally-shared pool as wine's own bring-up creates more pipes/sockets than it has room for, or a leak where closed pipes aren't being freed back to the pool. */
void amni_efi_scm_send(int fd, const int* fds, int nfd){ /* round 236: TABLE-AWARE SCM_RIGHTS. Real wine source (server/process.c: receive_fd reads process->msg_fd on POLLIN; dlls/ntdll/unix/server.c: wine_server_send_fd uses raw sendmsg+SCM_RIGHTS) confirms fd-passing crosses PROCESS boundaries -- but round 225's per-process fd tables mean g_files is NO LONGER one global table (the OLD comment here, "g_files is global so a dup'd fd number is valid in the receiver", predates round 225 and is now FALSE). The old code dup'd the passed fd to get a number valid ONLY in the SENDER's own currently-active table, then handed that raw number to the RECEIVER (a DIFFERENT process, running under a DIFFERENT table) as-is -- if that same number happened to already be allocated to something else in the receiver's own table, the receiver would silently read/write the WRONG underlying object. Fixed by queuing the underlying object's OWN IDENTITY (kind + both pipe indices) instead of a fd number, and materializing a FRESH fd in the ACTUAL RECEIVER's own table (via efi_fd_alloc, called from within scm_recv itself, which runs under the receiver's own table since the CR3-keyed table switch already ran at this syscall's dispatch entry) at recv time. */
    if(fd<3||fd>=EFI_NFD||!g_files[fd].used||g_files[fd].kind!=FK_UNIX)return; int pi=g_files[fd].pipe_idx; if(pi<0||pi>=EFI_NPIPE||!g_pipes[pi].used)return; { extern int g_wine_test; static int sq=0; if(g_wine_test&&sq++<80&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[SCM-Q fd="; for(int z=0;m[z];z++)pc(m[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)fd>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m2=" pi="; for(int z=0;m2[z];z++)pc(m2[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)pi>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m3=" nfd="; for(int z=0;m3[z];z++)pc(m3[z]); pc((char)('0'+(nfd>9?9:nfd))); const char* m4=" scmn="; for(int z=0;m4[z];z++)pc(m4[z]); pc((char)('0'+(g_pipes[pi].scmn>9?9:g_pipes[pi].scmn))); const char* m5=" wpos="; for(int z=0;m5[z];z++)pc(m5[z]); for(int z=16;z>=0;z-=4){int d=(int)((g_pipes[pi].wpos>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m6=" ev="; for(int z=0;m6[z];z++)pc(m6[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)g_files[fd].evcount>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} if((int)g_files[fd].evcount==pi){const char* m7=" LOOP"; for(int z=0;m7[z];z++)pc(m7[z]);} for(int pi2=3;pi2<EFI_NFD;pi2++){ if(pi2!=fd&&g_files[pi2].used&&g_files[pi2].kind==FK_UNIX&&(int)g_files[pi2].evcount==pi){ const char* m8=" PEER"; for(int z=0;m8[z];z++)pc(m8[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)pi2>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} break; } } pc(']'); } }
    for(int k=0;k<nfd;k++){ if(g_pipes[pi].scmn>=16){ extern int g_wine_test; static int so=0; if(g_wine_test&&so++<20&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[SCM-OVF pi="; for(int z=0;m[z];z++)pc(m[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)pi>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m2=" nfd="; for(int z=0;m2[z];z++)pc(m2[z]); pc((char)('0'+(nfd>9?9:nfd))); pc(']'); } break; } int of=fds[k]; { extern int amni_mfs_fd_used(int); if(amni_mfs_fd_used(of)){ int sl=g_pipes[pi].scmn; g_pipes[pi].scm_kind[sl]=-1; g_pipes[pi].scm_data[sl]=(uint64_t)(uint32_t)of; g_pipes[pi].scmpos[sl]=g_pipes[pi].wpos; g_pipes[pi].scmn++; continue; } } /* round 254: an MFS-backed fd (e.g. the Section temp file behind __wine_user_shared_data) is >=MFS_FDB=4096, always failing the of>=EFI_NFD(128) check below and getting silently dropped -- meaning NO Section fd could ever survive an SCM_RIGHTS transfer from wineserver to a client, even though the server's own get_handle_fd request succeeds and reports cacheable=1. Since g_mfd/g_mfs are GLOBAL (never per-CR3-table-swapped unlike g_files), a valid MFS fd number is meaningful in ANY process context -- pass it through as a raw sentinel (scm_kind=-1) instead of materializing a new g_files-table entry. */ if(of>=0&&of<3&&!g_files[of].used){ g_files[of].used=1; g_files[of].kind=FK_FILE; g_files[of].data=0; g_files[of].size=0; g_files[of].cap=0; g_files[of].pipe_idx=-1; g_files[of].evcount=0; g_files[of].cloexec=0; { extern int g_wine_test; static int st=0; if(g_wine_test&&st++<20&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[SCM-STDIO-MAT fd="; for(int z=0;m[z];z++)pc(m[z]); pc((char)('0'+of)); pc(']'); } } } if(of<0||of>=EFI_NFD||!g_files[of].used)continue; int kind=g_files[of].kind; int pidx=g_files[of].pipe_idx; uint64_t evc=g_files[of].evcount; if((kind==FK_PIPE_R||kind==FK_PIPE_W||kind==FK_UNIX)&&pidx>=0&&pidx<EFI_NPIPE&&g_pipes[pidx].used)g_pipes[pidx].refs++; if(kind==FK_UNIX){ int pe=(int)evc; if(pe>=0&&pe<EFI_NPIPE&&g_pipes[pe].used)g_pipes[pe].refs++; } int sl=g_pipes[pi].scmn; g_pipes[pi].scm_kind[sl]=kind; g_pipes[pi].scm_pidx[sl]=pidx; g_pipes[pi].scm_evc[sl]=evc; if(kind==FK_MEMFD||kind==FK_FILE){ g_pipes[pi].scm_data[sl]=(uint64_t)(uintptr_t)g_files[of].data; g_pipes[pi].scm_size[sl]=g_files[of].size; g_pipes[pi].scm_cap[sl]=g_files[of].cap; } else { g_pipes[pi].scm_data[sl]=(uint64_t)g_files[of].pipe_gen; g_pipes[pi].scm_size[sl]=(uint64_t)g_files[of].pipe_gen2; g_pipes[pi].scm_cap[sl]=0; } g_pipes[pi].scmpos[sl]=g_pipes[pi].wpos; g_pipes[pi].scmn++; } /* round 247: for FK_MEMFD/FK_FILE kinds, also queue the fd's own content pointer+size+capacity (round 236's own fix only carried pipe_idx/evcount, meaningless for these kinds since their real data isn't in the shared g_pipes[] array) -- see scm_recv for the matching restore. */ /* tag each entry with the WRITE position so a recvmsg only pops entries whose owning bytes it has already read (wine's send_fd = 8 bytes + 1 fd per message; w/o this the first recvmsg drained ALL fds and the 2nd got -1) */
}
int amni_efi_scm_recv(int fd, int* out, int max){ if(fd<3||fd>=EFI_NFD||!g_files[fd].used||g_files[fd].kind!=FK_UNIX)return 0; int pi=(int)g_files[fd].evcount; if(pi<0||pi>=EFI_NPIPE||!g_pipes[pi].used)return 0; int n=0; int scmn0=g_pipes[pi].scmn; while(n<max && g_pipes[pi].scmn>0 && g_pipes[pi].scmpos[0] <= g_pipes[pi].rpos){ int kind=g_pipes[pi].scm_kind[0]; int pidx=g_pipes[pi].scm_pidx[0]; uint64_t evc=g_pipes[pi].scm_evc[0]; uint64_t sdata=g_pipes[pi].scm_data[0]; uint64_t ssize=g_pipes[pi].scm_size[0]; uint64_t scap=g_pipes[pi].scm_cap[0]; if(kind==-1){ out[n++]=(int)(uint32_t)sdata; } else { int nf=efi_fd_alloc(); if(nf>=0){ g_files[nf].kind=kind; g_files[nf].pipe_idx=pidx; g_files[nf].evcount=evc; g_files[nf].cloexec=0; if(kind==FK_UNIX){ g_files[nf].ux_role=4; if(nf>=0&&nf<EFI_NFD)g_fd_unix_pin[nf]=1; amni_efi_fdtab_save(g_cur_fdgrp); g_fdsave_valid[g_cur_fdgrp]=1; { extern int g_wine_test; static int ss=0; if(g_wine_test&&ss++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[SCM-PIN fd="; for(int z=0;m[z];z++)pc(m[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)nf>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m2=" g="; for(int z=0;m2[z];z++)pc(m2[z]); pc((char)('0'+(g_cur_fdgrp/10))); pc((char)('0'+(g_cur_fdgrp%10))); pc(']'); } } } if(kind==FK_MEMFD||kind==FK_FILE){ g_files[nf].data=(uint8_t*)(uintptr_t)sdata; g_files[nf].size=ssize; g_files[nf].cap=scap; } else { g_files[nf].pipe_gen=(uint32_t)sdata; g_files[nf].pipe_gen2=(uint32_t)ssize; } out[n++]=nf; } else out[n++]=-1; } for(int j=1;j<g_pipes[pi].scmn;j++){ g_pipes[pi].scm_kind[j-1]=g_pipes[pi].scm_kind[j]; g_pipes[pi].scm_pidx[j-1]=g_pipes[pi].scm_pidx[j]; g_pipes[pi].scm_evc[j-1]=g_pipes[pi].scm_evc[j]; g_pipes[pi].scm_data[j-1]=g_pipes[pi].scm_data[j]; g_pipes[pi].scm_size[j-1]=g_pipes[pi].scm_size[j]; g_pipes[pi].scm_cap[j-1]=g_pipes[pi].scm_cap[j]; g_pipes[pi].scmpos[j-1]=g_pipes[pi].scmpos[j]; } g_pipes[pi].scmn--; } { extern int g_wine_test; static int sr=0; if(g_wine_test&&n>0&&sr++<80&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[SCM-R fd="; for(int z=0;m[z];z++)pc(m[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)fd>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m2=" pi="; for(int z=0;m2[z];z++)pc(m2[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)pi>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m3=" n="; for(int z=0;m3[z];z++)pc(m3[z]); pc((char)('0'+(n>9?9:n))); const char* m4=" scmn0="; for(int z=0;m4[z];z++)pc(m4[z]); pc((char)('0'+(scmn0>9?9:scmn0))); const char* m5=" rpos="; for(int z=0;m5[z];z++)pc(m5[z]); for(int z=16;z>=0;z-=4){int d=(int)((g_pipes[pi].rpos>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m6=" wp="; for(int z=0;m6[z];z++)pc(m6[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)g_files[fd].pipe_idx>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} if(g_files[fd].pipe_idx==pi){const char* m7=" LOOP"; for(int z=0;m7[z];z++)pc(m7[z]);} pc(']'); } } return n; } /* round 247: restore FK_MEMFD/FK_FILE's own content pointer+size+capacity from the queue (round 236's own fix left these fields at efi_fd_alloc's own zeroed defaults, giving the receiver a phantom, empty memfd disconnected from the sender's real content -- the likely cause of wineserver's "failed to remap the process USD: STATUS_TOO_MANY_OPENED_FILES" since __wine_user_shared_data's own backing store is created via memfd_create per real wine source). */
static int64_t efi_sys_connect_unix(int fd,const char* path){ if(fd<3||fd>=EFI_NFD||!g_files[fd].used||g_files[fd].kind!=FK_UNIX||!path)return -9; const char* k0=(path[0]==0)?path+1:path; char k[120]; efi_unix_resolve(k0,k); if(xpath_is(k)){ int xc,xs2; for(xc=0;xc<EFI_NPIPE;xc++)if(!g_pipes[xc].used)break; if(xc==EFI_NPIPE)return -111; g_pipes[xc].used=1; for(xs2=0;xs2<EFI_NPIPE;xs2++)if(!g_pipes[xs2].used)break; if(xs2==EFI_NPIPE){ g_pipes[xc].used=0; return -111; } g_pipes[xc].used=1; g_pipes[xc].refs=2; g_pipes[xc].wpos=0; g_pipes[xc].rpos=0; g_pipes[xc].gen++; if(!g_pipes[xc].gen)g_pipes[xc].gen=1; g_pipes[xs2].used=1; g_pipes[xs2].refs=2; g_pipes[xs2].wpos=0; g_pipes[xs2].rpos=0; g_pipes[xs2].gen++; if(!g_pipes[xs2].gen)g_pipes[xs2].gen=1; g_files[fd].pipe_idx=xc; g_files[fd].evcount=(uint64_t)xs2; g_files[fd].pipe_gen=g_pipes[xc].gen; g_files[fd].pipe_gen2=g_pipes[xs2].gen; g_files[fd].ux_role=2; if(xsrv_open(fd,xc,xs2)<0){ g_pipes[xc].used=0; g_pipes[xs2].used=0; return -111; } return 0; } int s=efi_unix_find(k); if(s<0||!g_unixln[s].listening){ extern void amni_linux_pump_threads(void); for(int pq=0;pq<400&&(s<0||!g_unixln[s].listening);pq++){ amni_linux_pump_threads(); s=efi_unix_find(k); } } if(s<0||!g_unixln[s].listening){ static int cd1=0; if(cd1++<3){ extern void amni_lx_dump_pend(void); if(g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[CU-FAIL-A s="; while(*m)g_syscall_ctx->ser_putc(*m++); g_syscall_ctx->ser_putc((char)(s<0?'-':'0'+s));g_syscall_ctx->ser_putc(']');} amni_lx_dump_pend(); } return -111; }  if(g_unixln[s].qn>=4){ static int cd2=0; if(cd2++<3){ extern void amni_lx_dump_pend(void); if(g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[CU-FAIL-B qn4]"; while(*m)g_syscall_ctx->ser_putc(*m++);} amni_lx_dump_pend(); } return -111; } int c2s,s2c; for(c2s=0;c2s<EFI_NPIPE;c2s++)if(!g_pipes[c2s].used)break; if(c2s==EFI_NPIPE)return -24; g_pipes[c2s].used=1; for(s2c=0;s2c<EFI_NPIPE;s2c++)if(!g_pipes[s2c].used)break; if(s2c==EFI_NPIPE){ g_pipes[c2s].used=0; return -24; } g_pipes[c2s].used=1; g_pipes[c2s].refs=2; g_pipes[c2s].wpos=0; g_pipes[c2s].rpos=0; g_pipes[c2s].gen++; if(!g_pipes[c2s].gen)g_pipes[c2s].gen=1; g_pipes[s2c].used=1; g_pipes[s2c].refs=2; g_pipes[s2c].wpos=0; g_pipes[s2c].rpos=0; g_pipes[s2c].gen++; if(!g_pipes[s2c].gen)g_pipes[s2c].gen=1; g_files[fd].pipe_idx=c2s; g_files[fd].evcount=(uint64_t)s2c; g_files[fd].pipe_gen=g_pipes[c2s].gen; g_files[fd].pipe_gen2=g_pipes[s2c].gen; g_files[fd].ux_role=2; int q=g_unixln[s].qn++; g_unixln[s].q_c2s[q]=c2s; g_unixln[s].q_s2c[q]=s2c; g_unixln[s].q_cgrp[q]=g_cur_fdgrp; { extern int g_wine_test; static int cg=0; if(g_wine_test&&cg++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[CONNECT-GRP g="; for(int z=0;m[z];z++)pc(m[z]); pc((char)('0'+((g_cur_fdgrp/10)%10))); pc((char)('0'+(g_cur_fdgrp%10))); pc(']'); } } amni_efi_fdtab_save(g_cur_fdgrp); { extern void amni_linux_pump_threads(void); int mine=1; for(int pp=0;pp<600;pp++){ mine=0; for(int j=0;j<g_unixln[s].qn;j++) if(g_unixln[s].q_c2s[j]==c2s&&g_unixln[s].q_s2c[j]==s2c){mine=1;break;} if(!mine)break; amni_linux_pump_threads(); } { static int cd=0; if(mine && cd++<3){ extern void amni_lx_dump_pend(void); if(g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[CU-FAIL-C pumptimeout]"; while(*m)g_syscall_ctx->ser_putc(*m++);} amni_lx_dump_pend(); } } } return 0; } /* round 235: FIXED a queue-index race in the "wait for MY connection to be accepted" loop. The old check compared qn (the queue's own live count) against q (a STALE index captured at push time) -- but accept() dequeues FIFO by always removing index 0 and shifting everything else down, so if a SECOND connect() races in while a FIRST is still waiting, the shift can satisfy the SECOND caller's qn>q condition (falsely, because its own entry merely got renumbered to a lower slot, not actually accepted) while the FIRST caller's condition stays falsely unsatisfied. A racing second connect() could return success (0) before the server ever accepted it. Fixed by tracking the caller's OWN specific (c2s,s2c) pipe pair's presence in the queue directly, immune to index shifting. */ /* synchronous accept: pump the server to accept this just-queued connection now (deterministic wake-on-connect) instead of racing a later pump -- fixes wineserver reliably accepting the 2nd+ client connection under the cooperative scheduler */
static int amni_efi_accept_ensure_lgrp(int s);
static int64_t efi_sys_accept(int fd){ int prev_grp=g_cur_fdgrp; int s=-1; for(int i=0;i<EFI_NUNIX;i++)if(g_unixln[i].used&&g_unixln[i].lfd==fd){ s=i; break; } if(s<0)return -22; s=amni_efi_accept_ensure_lgrp(s); if(s<0){if(prev_grp!=g_cur_fdgrp&&prev_grp>=0&&prev_grp<FDTAB_NCTX&&g_fdsave_valid[prev_grp]){amni_efi_fdtab_save(g_cur_fdgrp);amni_efi_fdtab_load(prev_grp);g_cur_fdgrp=prev_grp;}return -22;} if(g_unixln[s].qn<=0){if(prev_grp!=g_cur_fdgrp&&prev_grp>=0&&prev_grp<FDTAB_NCTX&&g_fdsave_valid[prev_grp]){amni_efi_fdtab_save(g_cur_fdgrp);amni_efi_fdtab_load(prev_grp);g_cur_fdgrp=prev_grp;}return -11;} int c2s=g_unixln[s].q_c2s[0],s2c=g_unixln[s].q_s2c[0]; int cgrp0=g_unixln[s].q_cgrp[0]; for(int q=1;q<g_unixln[s].qn;q++){ g_unixln[s].q_c2s[q-1]=g_unixln[s].q_c2s[q]; g_unixln[s].q_s2c[q-1]=g_unixln[s].q_s2c[q]; g_unixln[s].q_cgrp[q-1]=g_unixln[s].q_cgrp[q]; } g_unixln[s].qn--; int nf=efi_fd_alloc(); if(nf<0){if(prev_grp!=g_cur_fdgrp&&prev_grp>=0&&prev_grp<FDTAB_NCTX&&g_fdsave_valid[prev_grp]){amni_efi_fdtab_save(g_cur_fdgrp);amni_efi_fdtab_load(prev_grp);g_cur_fdgrp=prev_grp;}return nf;} g_files[nf].kind=FK_UNIX; g_files[nf].pipe_idx=s2c; g_files[nf].evcount=(uint64_t)c2s; g_files[nf].pipe_gen=g_pipes[s2c].gen; g_files[nf].pipe_gen2=g_pipes[c2s].gen; g_files[nf].ux_role=3; { for(int li=3;li<EFI_NFD;li++){ if(li==nf||!g_files[li].used||g_files[li].kind!=FK_UNIX)continue; if(g_files[li].pipe_idx==c2s&&(int)g_files[li].evcount==s2c){ extern int g_wine_test; static int pl=0; if(g_wine_test&&pl++<30&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[PEER-LEAK-AT-ACCEPT cli="; for(int z=0;m[z];z++)pc(m[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)li>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m2=" srv="; for(int z=0;m2[z];z++)pc(m2[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)nf>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); } { int cgrp=cgrp0; { extern int g_wine_test; static int pdx=0; if(g_wine_test&&pdx++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc2)(char)=g_syscall_ctx->ser_putc; const char* md="[PEER-SAME-OR-X cli="; for(int z=0;md[z];z++)pc2(md[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)li>>z)&0xf);pc2((char)(d<10?'0'+d:'a'+d-10));} const char* mg=" cgrp="; for(int z=0;mg[z];z++)pc2(mg[z]); pc2((char)('0'+((cgrp/10)%10))); pc2((char)('0'+(cgrp%10))); const char* mc=" cur="; for(int z=0;mc[z];z++)pc2(mc[z]); pc2((char)('0'+((g_cur_fdgrp/10)%10))); pc2((char)('0'+(g_cur_fdgrp%10))); pc2((cgrp!=g_cur_fdgrp)?'X':'S'); pc2(']'); } } } } } } { extern int g_wine_test; static int ae=0; if(g_wine_test&&ae++<20&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[ACCEPT-END fd="; for(int z=0;m[z];z++)pc(m[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)nf>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m2=" w="; for(int z=0;m2[z];z++)pc(m2[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)s2c>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m3=" r="; for(int z=0;m3[z];z++)pc(m3[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)c2s>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); } } if(prev_grp!=g_cur_fdgrp&&prev_grp>=0&&prev_grp<FDTAB_NCTX&&g_fdsave_valid[prev_grp]){ amni_efi_fdtab_save(g_cur_fdgrp); amni_efi_fdtab_load(prev_grp); g_cur_fdgrp=prev_grp; } return nf; }
static int64_t efi_sys_memfd_create(const char* name, unsigned int flags){ (void)name; (void)flags; int fd=efi_fd_alloc(); if(fd<0)return fd; g_files[fd].kind=FK_MEMFD; g_files[fd].data=0; g_files[fd].size=0; g_files[fd].cap=0; return fd; }
static int64_t efi_sys_ftruncate(int fd, uint64_t len){ if(fd<3||fd>=EFI_NFD||!g_files[fd].used)return -9; if(g_files[fd].kind!=FK_MEMFD)return 0; if(len>g_files[fd].cap){ uint8_t* nb=(uint8_t*)efi_sys_mmap(0,len?len:1,0,0); if((uint64_t)(uintptr_t)nb>=(uint64_t)-4095)return -12; if(g_files[fd].data&&g_files[fd].size){ uint64_t o=g_files[fd].size; for(uint64_t i=0;i<o;i++)nb[i]=g_files[fd].data[i]; } g_files[fd].data=nb; g_files[fd].cap=len; } g_files[fd].size=len; return 0; }
static int g_wm_n=0; static uint32_t g_wz=1; static int g_wm_dirty=0;
static uint32_t wm_pack(uint8_t r,uint8_t g,uint8_t b){ return g_fb_bgr?(0xFF000000u|((uint32_t)b<<16)|((uint32_t)g<<8)|r):(0xFF000000u|((uint32_t)r<<16)|((uint32_t)g<<8)|b); }
static uint32_t wm_blend(uint32_t d,uint32_t s,uint32_t a){ uint32_t ia=255-a,r=((((s>>16)&0xFF)*a+((d>>16)&0xFF)*ia)/255),g=((((s>>8)&0xFF)*a+((d>>8)&0xFF)*ia)/255),b=(((s&0xFF)*a+(d&0xFF)*ia)/255); return 0xFF000000u|(r<<16)|(g<<8)|b; }
static uint32_t wm_lerp(uint32_t c0,uint32_t c1,uint32_t t){ return wm_blend(c0,c1,t); }
static int wm_round_skip(int lx,int ly,int winw,int winh,int R){ int dx=0,dy=0,in=(lx<R&&ly<R)?(dx=R-lx,dy=R-ly,1):((lx>=winw-R&&ly<R)?(dx=lx-(winw-R-1),dy=R-ly,1):((lx<R&&ly>=winh-R)?(dx=R-lx,dy=ly-(winh-R-1),1):((lx>=winw-R&&ly>=winh-R)?(dx=lx-(winw-R-1),dy=ly-(winh-R-1),1):0))); return (in&&dx*dx+dy*dy>R*R)?1:0; }
#define WM_MAXW 8
#define WSURF_MAX (640*480)
#define WM_TLINES 6
#define WM_TCOLS 20
static uint32_t g_wbuf[WM_MAXW][WSURF_MAX];
static char g_wtext[WM_MAXW][WM_TLINES][WM_TCOLS];
static int g_wt_n[WM_MAXW];
static uint32_t g_wtcol[WM_MAXW][WM_TLINES];
static char g_wtitle[WM_MAXW][24];
extern void kgo_text(uint32_t* fb,uint32_t stride,uint32_t w,uint32_t h,int x0,int y0,const char* s,uint32_t fg,int scale);
static struct { int used; uint32_t x,y,w,h,tb,bw,winw,winh,z; int cx,cy,btn,focused,owner,hidden,maxed,snapped; uint32_t sx,sy,sw,sh,swinw,swinh; } g_wins[WM_MAXW];
static int g_wm_focus=-1; static int g_wm_cur_owner=1;
void amni_wm_set_owner(int o){ g_wm_cur_owner=o; }
static void wm_draw_btns(uint32_t* fb,uint32_t stride,uint32_t W,uint32_t H,int i){uint32_t x=g_wins[i].x,y=g_wins[i].y,ww=g_wins[i].winw;if(ww<64)return;uint32_t cols[3]={wm_pack(237,106,94),wm_pack(98,197,84),wm_pack(245,191,79)};for(int k=0;k<3;k++){int cx=(int)x+(int)ww-(k+1)*20+8,cy=(int)y+10,r=6;for(int dy=-r;dy<=r;dy++){int gy=cy+dy;if(gy<0||gy>=(int)H)continue;for(int dx=-r;dx<=r;dx++){int gx=cx+dx;if(gx<0||gx>=(int)W)continue;int d2=dx*dx+dy*dy;if(d2>r*r)continue;uint32_t cc=cols[k];(d2>(r-1)*(r-1))?(cc=wm_blend(cc,0,55)):0;(dy<=-2&&d2<=(r-2)*(r-2))?(cc=wm_blend(cc,wm_pack(255,255,255),85)):0;fb[(uint32_t)gy*stride+(uint32_t)gx]=cc;}}}}
static void wm_draw_one_to(int i,uint32_t* fb,uint32_t stride,uint32_t W,uint32_t H);
static void wm_draw_one(int i){ g_fb_base?wm_draw_one_to(i,(uint32_t*)(void*)g_fb_base,g_fb_stride,g_fb_w,g_fb_h):(void)0; }
static void wm_taskbar(uint32_t* fb,uint32_t stride,uint32_t W,uint32_t H){ if(!fb)return; int n=0; for(int i=0;i<WM_MAXW;i++)if(g_wins[i].used&&g_wins[i].hidden){ int bx=8+n*92,by=8,bw=88,bh=22; uint32_t bgc=wm_pack(60,64,80); for(int y=0;y<bh;y++)for(int x=0;x<bw;x++){ int xp=bx+x,yp=by+y; ((uint32_t)xp<W&&(uint32_t)yp<H)?(fb[(uint32_t)yp*stride+(uint32_t)xp]=bgc):0; } kgo_text(fb,stride,W,H,bx+4,by+3,g_wtitle[i][0]?g_wtitle[i]:"win",wm_pack(255,255,255),2); n++; } }
static uint8_t wm_cmos(uint8_t r){ __asm__ volatile("outb %0,$0x70"::"a"(r):"memory"); uint8_t v; __asm__ volatile("inb $0x71,%0":"=a"(v)); return v; }
static void wm_rtc(int* hh,int* mm,int* ss){ int g=0; while((wm_cmos(0x0A)&0x80)&&g++<100000){} uint8_t s=wm_cmos(0),m=wm_cmos(2),h=wm_cmos(4),st=wm_cmos(0x0B); (st&4)?0:({s=(uint8_t)((s&0x0F)+(s>>4)*10);m=(uint8_t)((m&0x0F)+(m>>4)*10);h=(uint8_t)((h&0x0F)+(h>>4)*10);0;}); if(hh)*hh=h%24; if(mm)*mm=m%60; if(ss)*ss=s%60; }
static void wm_dock(uint32_t* fb,uint32_t stride,uint32_t W,uint32_t H){if(!fb||H<36)return;int any=0;for(int i=0;i<WM_MAXW;i++)if(g_wins[i].used){any=1;break;}if(!any)return;uint32_t dy=H-26,barc=wm_pack(24,26,34),edge=wm_pack(245,150,55);for(uint32_t y=dy;y<H;y++)for(uint32_t x=0;x<W;x++)fb[y*stride+x]=wm_blend(fb[y*stride+x],barc,150);for(uint32_t x=0;x<W;x++)fb[dy*stride+x]=wm_blend(fb[dy*stride+x],edge,90);int n=0;for(int i=0;i<WM_MAXW;i++)if(g_wins[i].used){int bx=6+n*124,by=(int)dy+3,bw=116,bh=18;if((uint32_t)(bx+bw)>=W)break;uint32_t cell=g_wins[i].focused?wm_pack(240,145,45):(g_wins[i].hidden?wm_pack(40,42,52):wm_pack(58,62,76));for(int y=0;y<bh;y++)for(int x=0;x<bw;x++){uint32_t xp=(uint32_t)(bx+x),yp=(uint32_t)(by+y);(xp<W&&yp<H)?(fb[yp*stride+xp]=wm_blend(fb[yp*stride+xp],cell,225)):0;}g_wins[i].focused?({for(int x=0;x<bw;x++){uint32_t xp=(uint32_t)(bx+x),yp=(uint32_t)(by+bh-1);(xp<W&&yp<H)?(fb[yp*stride+xp]=edge):0;}0;}):0;kgo_text(fb,stride,W,H,bx+4,by+2,g_wtitle[i][0]?g_wtitle[i]:"win",wm_pack(255,255,255),2);n++;}}
static void wm_composite(void){if(!g_fb_base)return;uint32_t* fb=(uint32_t*)(void*)g_fb_base;uint32_t bg=wm_pack(12,11,15);for(uint32_t y=0;y<g_fb_h;y++)for(uint32_t x=0;x<g_fb_w;x++)fb[y*g_fb_stride+x]=bg;int drawn[WM_MAXW];for(int i=0;i<WM_MAXW;i++)drawn[i]=0;for(int k=0;k<WM_MAXW;k++){int best=-1;uint32_t bz=0;for(int i=0;i<WM_MAXW;i++){if(g_wins[i].used&&!drawn[i]&&(best<0||g_wins[i].z<bz)){best=i;bz=g_wins[i].z;}}if(best<0)break;drawn[best]=1;wm_draw_one(best);}wm_taskbar(fb,g_fb_stride,g_fb_w,g_fb_h);wm_dock(fb,g_fb_stride,g_fb_w,g_fb_h);}
static void wm_draw_one_to(int i,uint32_t* fb,uint32_t stride,uint32_t W,uint32_t H){if(i<0||i>=WM_MAXW||!g_wins[i].used||g_wins[i].hidden||!fb)return;int x=(int)g_wins[i].x,y=(int)g_wins[i].y,w=(int)g_wins[i].w,h=(int)g_wins[i].h,tb=(int)g_wins[i].tb,bw=(int)g_wins[i].bw,winw=(int)g_wins[i].winw,winh=(int)g_wins[i].winh;int foc=g_wins[i].focused,R=(winw<24||winh<24)?2:10,sr=R+2,so=5;uint32_t t0=foc?wm_pack(52,60,90):wm_pack(44,48,62),t1=foc?wm_pack(30,36,60):wm_pack(28,31,42),bord=foc?wm_pack(140,165,215):wm_pack(96,104,126),glow=wm_pack(170,195,235),acc=wm_pack(245,150,55);for(int ry=0;ry<winh;ry++){int gy=y+so+ry;if(gy<0||gy>=(int)H)continue;for(int rx=0;rx<winw;rx++){int gx=x+so+rx;if(gx<0||gx>=(int)W)continue;wm_round_skip(rx,ry,winw,winh,sr)?0:(fb[(uint32_t)gy*stride+(uint32_t)gx]=wm_blend(fb[(uint32_t)gy*stride+(uint32_t)gx],0,85),0);}}for(int ry=0;ry<tb+bw;ry++){int gy=y+ry;if(gy<0||gy>=(int)H)continue;uint32_t tcol=wm_lerp(t0,t1,(uint32_t)(ry*255/(tb+bw)));int bot=(ry>=tb+bw-2);for(int rx=0;rx<winw;rx++){int gx=x+rx;if(gx<0||gx>=(int)W)continue;if(wm_round_skip(rx,ry,winw,winh,R))continue;uint32_t idx=(uint32_t)gy*stride+(uint32_t)gx,dst=fb[idx],fr=wm_blend(dst,tcol,150);fb[idx]=(ry<1)?wm_blend(fr,wm_pack(255,255,255),80):((foc&&bot)?wm_blend(fr,acc,150):fr);}}if(g_wtitle[i][0]){ char tt[24]; int tmaxc=(winw-7-66)/16; if(tmaxc<1)tmaxc=1; if(tmaxc>23)tmaxc=23; int tk=0; for(;g_wtitle[i][tk]&&tk<tmaxc;tk++)tt[tk]=g_wtitle[i][tk]; tt[tk]=0; kgo_text(fb,stride,W,H,x+7,y+4,tt,wm_pack(255,255,255),2); }for(int ry=0;ry<h;ry++){int gy=y+tb+bw+ry;if(gy<0||gy>=(int)H)continue;int lly=tb+bw+ry;for(int rx=0;rx<w;rx++){int gx=x+bw+rx;if(gx<0||gx>=(int)W)continue;if(wm_round_skip(bw+rx,lly,winw,winh,R))continue;uint32_t si=(uint32_t)ry*(uint32_t)w+(uint32_t)rx;fb[(uint32_t)gy*stride+(uint32_t)gx]=(g_wins[i].maxed||g_wins[i].snapped)?wm_pack(245,247,250):((si<WSURF_MAX)?g_wbuf[i][si]:0);}}for(int ry=0;ry<winh;ry++){int gy=y+ry;if(gy<0||gy>=(int)H)continue;for(int rx=0;rx<winw;rx++){if(rx>=R&&rx<winw-R&&ry>=R&&ry<winh-R)continue;int gx=x+rx;if(gx<0||gx>=(int)W)continue;if(wm_round_skip(rx,ry,winw,winh,R))continue;int edge=(rx==0||ry==0||rx==winw-1||ry==winh-1||wm_round_skip(rx-1,ry,winw,winh,R)||wm_round_skip(rx+1,ry,winw,winh,R)||wm_round_skip(rx,ry-1,winw,winh,R)||wm_round_skip(rx,ry+1,winw,winh,R));edge?(fb[(uint32_t)gy*stride+(uint32_t)gx]=foc?wm_blend(bord,glow,65):bord):0;}}wm_draw_btns(fb,stride,W,H,i);}
void amni_wm_blit(uint32_t* dst,uint32_t stride,uint32_t W,uint32_t H){
    if(!dst)return;
    int any=0; for(int i=0;i<WM_MAXW;i++)if(g_wins[i].used){any=1;break;}
    if(!any)return;
    int drawn[WM_MAXW]; for(int i=0;i<WM_MAXW;i++)drawn[i]=0;
    for(int k=0;k<WM_MAXW;k++){ int best=-1; uint32_t bz=0; for(int i=0;i<WM_MAXW;i++){ if(g_wins[i].used&&!drawn[i]&&(best<0||g_wins[i].z<bz)){best=i;bz=g_wins[i].z;} } if(best<0)break; drawn[best]=1; wm_draw_one_to(best,dst,stride,W,H); }
    wm_taskbar(dst,stride,W,H); wm_dock(dst,stride,W,H);
}
static void efi_wm_present(const uint32_t* surf, uint32_t w, uint32_t h, uint32_t* ox, uint32_t* oy, int* oid){
    oid?(*oid=-1):0;
    if(!g_fb_base||!surf||!w||!h||w>2000||h>2000){ ox?(*ox=0):0; oy?(*oy=0):0; return; }
    uint32_t tb=24,bw=2; int x=40+g_wm_n*40,y=40+g_wm_n*40; g_wm_n=(g_wm_n+1)&7;
    uint32_t winw=w+2*bw,winh=h+tb+2*bw;
    int id=-1; for(int i=0;i<WM_MAXW;i++)if(!g_wins[i].used){id=i;break;}
    if(id<0){ ox?(*ox=0):0; oy?(*oy=0):0; return; }
    g_wins[id].used=1;g_wins[id].x=(uint32_t)x;g_wins[id].y=(uint32_t)y;g_wins[id].w=w;g_wins[id].h=h;g_wins[id].tb=tb;g_wins[id].bw=bw;g_wins[id].winw=winw;g_wins[id].winh=winh;g_wins[id].z=g_wz++;g_wins[id].cx=0;g_wins[id].cy=0;g_wins[id].btn=0;g_wins[id].focused=1;g_wins[id].owner=g_wm_cur_owner;g_wt_n[id]=0;g_wtitle[id][0]=0;g_wins[id].hidden=0;
    for(uint32_t ry=0;ry<h;ry++)for(uint32_t rx=0;rx<w;rx++){ uint32_t si=ry*w+rx; (si<WSURF_MAX)?(g_wbuf[id][si]=surf[si]):0; }
    int prevf=g_wm_focus; (prevf>=0&&prevf!=id&&g_wins[prevf].used)?(g_wins[prevf].focused=0):0; g_wm_focus=id;
    wm_composite();
    ox?(*ox=(uint32_t)x):0; oy?(*oy=(uint32_t)y):0; oid?(*oid=id):0;
}
static int efi_wm_close(int id); static int efi_wm_min(int id,int state); static int efi_wm_max(int id,int state); static int efi_wm_snap(int id,int side);
static void efi_wm_click(uint32_t sx,uint32_t sy,int btn){ if(g_fb_h>=28&&sy>=g_fb_h-28&&sx>=8&&((sx-8)%128)<120){ int n=(int)((sx-8)/128),cnt=0; for(int i=0;i<WM_MAXW;i++)if(g_wins[i].used){ if(cnt==n){ g_wins[i].hidden=0; g_wins[i].z=g_wz++; int pf=g_wm_focus; (pf>=0&&pf!=i&&g_wins[pf].used)?(g_wins[pf].focused=0):0; g_wins[i].focused=1; g_wm_focus=i; wm_composite(); return; } cnt++; } return; } if(sy>=8&&sy<30&&sx>=8&&((sx-8)%92)<88){ int n=(int)((sx-8)/92),cnt=0; for(int i=0;i<WM_MAXW;i++)if(g_wins[i].used&&g_wins[i].hidden){ if(cnt==n){ g_wins[i].hidden=0; g_wins[i].z=g_wz++; int pf=g_wm_focus; (pf>=0&&pf!=i&&g_wins[pf].used)?(g_wins[pf].focused=0):0; g_wins[i].focused=1; g_wm_focus=i; wm_composite(); return; } cnt++; } } { int bh=-1; uint32_t bbz=0; int ba=0; for(int i=0;i<WM_MAXW;i++){ if(g_wins[i].used&&!g_wins[i].hidden&&g_wins[i].winw>=64&&sy>=g_wins[i].y+4&&sy<g_wins[i].y+20){ for(int k=0;k<3;k++){ uint32_t bxs=g_wins[i].x+g_wins[i].winw-(uint32_t)(k+1)*20; if(sx>=bxs&&sx<bxs+16&&(bh<0||g_wins[i].z>bbz)){ bh=i; bbz=g_wins[i].z; ba=(k==0)?3:(k==1)?2:1; } } } } if(bh>=0){ (ba==3)?efi_wm_close(bh):((ba==2)?efi_wm_max(bh,g_wins[bh].maxed?0:1):efi_wm_min(bh,1)); return; } } int hit=-1; uint32_t bz=0; for(int i=0;i<WM_MAXW;i++){ if(g_wins[i].used&&!g_wins[i].hidden&&sx>=g_wins[i].x&&sx<g_wins[i].x+g_wins[i].winw&&sy>=g_wins[i].y&&sy<g_wins[i].y+g_wins[i].winh&&(hit<0||g_wins[i].z>bz)){hit=i;bz=g_wins[i].z;} } if(hit<0)return; g_wins[hit].cx=(int)(sx-g_wins[hit].x); g_wins[hit].cy=(int)(sy-g_wins[hit].y); g_wins[hit].btn=btn; int prevf=g_wm_focus; (prevf>=0&&prevf!=hit&&g_wins[prevf].used)?(g_wins[prevf].focused=0):0; g_wins[hit].focused=1; g_wm_focus=hit; g_wins[hit].z=g_wz++; wm_composite(); }
static void efi_wm_move(int id,uint32_t nx,uint32_t ny){ if(id<0||id>=WM_MAXW||!g_wins[id].used)return; g_wins[id].x=nx; g_wins[id].y=ny; g_wins[id].z=g_wz++; g_wm_focus=id; for(int i=0;i<WM_MAXW;i++)g_wins[i].focused=(i==id)?1:0; wm_composite(); }
static void efi_wm_poll(int id,uint8_t* a){ if(id<0||id>=WM_MAXW||!g_wins[id].used){ for(int i=0;i<16;i++)a[i]=0; return; } *(uint32_t*)(void*)(a+0)=(uint32_t)g_wins[id].focused; *(int32_t*)(void*)(a+4)=g_wins[id].cx; *(int32_t*)(void*)(a+8)=g_wins[id].cy; *(int32_t*)(void*)(a+12)=g_wins[id].btn; }
static int g_ptr_x=0,g_ptr_y=0,g_dragging=0,g_drag_win=-1,g_drag_dx=0,g_drag_dy=0;
static void wm_drag_move(void){ if(g_dragging&&g_drag_win>=0&&g_drag_win<WM_MAXW&&g_wins[g_drag_win].used){ int nx=g_ptr_x-g_drag_dx,ny=g_ptr_y-g_drag_dy; g_wins[g_drag_win].x=(uint32_t)(nx<0?0:nx); g_wins[g_drag_win].y=(uint32_t)(ny<0?0:ny); wm_composite(); } }
extern void kgo_text(uint32_t* fb,uint32_t stride,uint32_t w,uint32_t h,int x0,int y0,const char* s,uint32_t fg,int scale);
static char g_wmtext[128];
static void efi_wm_text(int id,int rx,int ry,uint32_t color,const char* s){ if(id<0||id>=WM_MAXW||!g_wins[id].used||!s)return; int i=0; while(s[i]&&i<127){g_wmtext[i]=s[i];i++;} g_wmtext[i]=0; kgo_text(g_wbuf[id],g_wins[id].w,g_wins[id].w,g_wins[id].h,rx,ry,g_wmtext,color,2); g_wm_dirty=1; }
static void wm_pushline1(int id,const char* s,int n,uint32_t col){ (g_wt_n[id]>=WM_TLINES)?({ for(int i=1;i<WM_TLINES;i++){ for(int j=0;j<WM_TCOLS;j++)g_wtext[id][i-1][j]=g_wtext[id][i][j]; g_wtcol[id][i-1]=g_wtcol[id][i]; } g_wt_n[id]=WM_TLINES-1; 0; }):0; int ln=g_wt_n[id],j=0; for(;j<n&&j<WM_TCOLS-1;j++)g_wtext[id][ln][j]=s[j]; g_wtext[id][ln][j]=0; g_wtcol[id][ln]=col; g_wt_n[id]++; }
static void wm_pushline(int id,const char* s,int n,uint32_t col){ int off=0; do { int chunk=(n-off>WM_TCOLS-1)?(WM_TCOLS-1):(n-off); wm_pushline1(id,s+off,chunk,col); off+=chunk; } while(off<n); }
static void wm_render(int id,uint32_t bg){ uint32_t w=g_wins[id].w,h=g_wins[id].h; for(uint32_t p=0;p<w*h&&p<WSURF_MAX;p++)g_wbuf[id][p]=bg; for(int i=0;i<g_wt_n[id];i++)kgo_text(g_wbuf[id],w,w,h,4,4+i*10,g_wtext[id][i],g_wtcol[id][i],1); int ln=g_wt_n[id]-1; (ln>=0)?({ int len=0; while(g_wtext[id][ln][len])len++; int cx=4+len*8,cy=4+ln*10; uint32_t cc=g_wtcol[id][ln]; for(int yy=0;yy<8;yy++)for(int xx=0;xx<7;xx++){ int xp=cx+xx,yp=cy+yy; (xp>=0&&(uint32_t)xp<w&&yp>=0&&(uint32_t)yp<h)?({ uint32_t si=(uint32_t)yp*w+(uint32_t)xp; (si<WSURF_MAX)?(g_wbuf[id][si]=cc):0; 0; }):0; } 0; }):0; g_wm_dirty=1; }
static void efi_wm_puts(int id,uint32_t fg,uint32_t bg,const char* s){ if(id<0||id>=WM_MAXW||!g_wins[id].used||!s)return; int n=0; while(s[n])n++; wm_pushline(id,s,n,fg); wm_render(id,bg); }
static uint32_t ansi_col(int c){ return (c==31)?0xFFFF4040u:(c==32)?0xFF40FF40u:(c==33)?0xFFFFFF40u:(c==34)?0xFF4080FFu:(c==35)?0xFFFF40FFu:(c==36)?0xFF40FFFFu:(c==30)?0xFF808080u:0xFFFFFFFFu; }
static char g_ansiln[80];
static void efi_wm_write(int id,uint32_t fg,uint32_t bg,const char* buf,int len){ if(id<0||id>=WM_MAXW||!g_wins[id].used||!buf||len<=0)return; uint32_t cur=fg; int ll=0; for(int i=0;i<len;i++){ if(buf[i]==0x1b&&i+1<len&&buf[i+1]=='['){ int j=i+2,code=0; while(j<len&&buf[j]!='m'&&buf[j]!=0x1b){ (buf[j]>='0'&&buf[j]<='9')?(code=code*10+(buf[j]-'0'),0):((buf[j]==';')?((code==0||(code>=30&&code<=39))?(cur=ansi_col(code),0):0,code=0):0); j++; } (j<len&&buf[j]=='m')?((code==0||(code>=30&&code<=39))?(cur=ansi_col(code),0):0):0; i=(j<len&&buf[j]=='m')?j:j-1; continue; } (buf[i]=='\n')?({ wm_pushline(id,g_ansiln,ll,cur); ll=0; 0; }):((ll<79)?(g_ansiln[ll++]=buf[i],0):0); } (ll>0)?wm_pushline(id,g_ansiln,ll,cur):0; wm_render(id,bg); }
static void efi_wm_fill(int id,int rx,int ry,int w,int h,uint32_t color){ if(id<0||id>=WM_MAXW||!g_wins[id].used)return; uint32_t sw=g_wins[id].w,sh=g_wins[id].h; for(int y=0;y<h;y++){ if(ry+y<0)continue; if((uint32_t)(ry+y)>=sh)break; for(int x=0;x<w;x++){ if(rx+x<0)continue; if((uint32_t)(rx+x)>=sw)break; uint32_t si=(uint32_t)(ry+y)*sw+(uint32_t)(rx+x); (si<WSURF_MAX)?(g_wbuf[id][si]=color):0; } } g_wm_dirty=1; }
static int g_super_down=0,g_alt_down=0;
static void wm_input(int type,int code,int value){ if(type==3&&code==0){ g_ptr_x=value; wm_drag_move(); if(!g_dragging&&g_wm_focus>=0)xsrv_deliver_input(g_wm_focus,6,0,g_ptr_x,g_ptr_y); return; } if(type==3&&code==1){ g_ptr_y=value; wm_drag_move(); if(!g_dragging&&g_wm_focus>=0)xsrv_deliver_input(g_wm_focus,6,0,g_ptr_x,g_ptr_y); return; } if(type==1&&code!=125&&code!=56&&code!=0x110&&!(value==1&&(g_super_down||g_alt_down))&&g_wm_focus>=0)xsrv_deliver_input(g_wm_focus,value?2:3,code+8,g_ptr_x,g_ptr_y); if(type==1&&code==125){ g_super_down=value?1:0; return; } if(type==1&&code==56){ g_alt_down=value?1:0; return; } if(type==1&&value==1&&g_super_down&&(code==105||code==106||code==103||code==108)){ int f=g_wm_focus; (f>=0&&g_wins[f].used)?((code==105)?efi_wm_snap(f,1):(code==106)?efi_wm_snap(f,2):(code==103)?efi_wm_max(f,1):({efi_wm_snap(f,0);efi_wm_max(f,0);0;})):0; return; } if(type==1&&value==1&&g_alt_down&&code==15){ int cur=(g_wm_focus>=0)?g_wm_focus:0,nx=-1; for(int o=1;o<=WM_MAXW;o++){ int c=(cur+o)%WM_MAXW; if(g_wins[c].used&&!g_wins[c].hidden){nx=c;break;} } (nx>=0)?({ for(int i=0;i<WM_MAXW;i++)g_wins[i].focused=(i==nx)?1:0; g_wm_focus=nx; g_wins[nx].z=g_wz++; wm_composite(); 0; }):0; return; } if(type==1&&code==0x110){ value?({ int hit=-1; uint32_t bz=0; for(int i=0;i<WM_MAXW;i++){ if(g_wins[i].used&&(uint32_t)g_ptr_x>=g_wins[i].x&&(uint32_t)g_ptr_x<g_wins[i].x+g_wins[i].winw&&(uint32_t)g_ptr_y>=g_wins[i].y&&(uint32_t)g_ptr_y<g_wins[i].y+g_wins[i].tb+g_wins[i].bw&&(hit<0||g_wins[i].z>bz)){hit=i;bz=g_wins[i].z;} } (hit>=0)?({ g_dragging=1; g_drag_win=hit; g_drag_dx=g_ptr_x-(int)g_wins[hit].x; g_drag_dy=g_ptr_y-(int)g_wins[hit].y; for(int i=0;i<WM_MAXW;i++)g_wins[i].focused=(i==hit)?1:0; g_wm_focus=hit; g_wins[hit].z=g_wz++; wm_composite(); 0; }):0; 0; }):({ (g_dragging&&g_drag_win>=0&&g_drag_win<WM_MAXW&&g_wins[g_drag_win].used)?({ int es=(g_ptr_x<16)?1:((g_ptr_x>(int)g_fb_w-16)?2:0); es?efi_wm_snap(g_drag_win,es):0; 0; }):0; g_dragging=0; g_drag_win=-1; 0; }); return; } }
static int efi_wm_close(int id){ if(id<0||id>=WM_MAXW||!g_wins[id].used)return 0; g_wins[id].used=0; g_wins[id].focused=0; (g_wm_focus==id)?(g_wm_focus=-1):0; int top=-1; uint32_t tz=0; for(int i=0;i<WM_MAXW;i++)if(g_wins[i].used&&(top<0||g_wins[i].z>=tz)){top=i;tz=g_wins[i].z;} (top>=0)?(g_wins[top].focused=1,g_wm_focus=top):0; wm_composite(); return 1; }
static int efi_wm_min(int id,int state){ if(id<0||id>=WM_MAXW||!g_wins[id].used)return 0; g_wins[id].hidden=state?1:0; state?((g_wm_focus==id)?(g_wm_focus=-1):0):(g_wins[id].z=g_wz++); wm_composite(); return 1; }
static int efi_wm_max(int id,int state){ if(id<0||id>=WM_MAXW||!g_wins[id].used)return 0; if(state&&!g_wins[id].maxed){ g_wins[id].sx=g_wins[id].x; g_wins[id].sy=g_wins[id].y; g_wins[id].sw=g_wins[id].w; g_wins[id].sh=g_wins[id].h; g_wins[id].swinw=g_wins[id].winw; g_wins[id].swinh=g_wins[id].winh; uint32_t dh=(g_fb_h>28)?(g_fb_h-28):g_fb_h, tb=g_wins[id].tb, bw=g_wins[id].bw; g_wins[id].x=0; g_wins[id].y=0; g_wins[id].winw=g_fb_w; g_wins[id].winh=dh; g_wins[id].w=(g_fb_w>2*bw)?(g_fb_w-2*bw):g_fb_w; g_wins[id].h=(dh>tb+bw)?(dh-tb-bw):dh; g_wins[id].maxed=1; } else if(!state&&g_wins[id].maxed){ g_wins[id].x=g_wins[id].sx; g_wins[id].y=g_wins[id].sy; g_wins[id].w=g_wins[id].sw; g_wins[id].h=g_wins[id].sh; g_wins[id].winw=g_wins[id].swinw; g_wins[id].winh=g_wins[id].swinh; g_wins[id].maxed=0; } else return 1; g_wins[id].z=g_wz++; for(int i=0;i<WM_MAXW;i++)g_wins[i].focused=(i==id)?1:0; g_wm_focus=id; wm_composite(); return 1; }
static int efi_wm_snap(int id,int side){ if(id<0||id>=WM_MAXW||!g_wins[id].used)return 0; uint32_t W=g_fb_w,dh=(g_fb_h>28)?(g_fb_h-28):g_fb_h,tb=g_wins[id].tb,bw=g_wins[id].bw,half=W/2; if(side==0){ g_wins[id].snapped?({ g_wins[id].x=g_wins[id].sx; g_wins[id].y=g_wins[id].sy; g_wins[id].w=g_wins[id].sw; g_wins[id].h=g_wins[id].sh; g_wins[id].winw=g_wins[id].swinw; g_wins[id].winh=g_wins[id].swinh; g_wins[id].snapped=0; 0; }):({ return 1; }); } else if(side==1||side==2){ (!g_wins[id].snapped&&!g_wins[id].maxed)?({ g_wins[id].sx=g_wins[id].x; g_wins[id].sy=g_wins[id].y; g_wins[id].sw=g_wins[id].w; g_wins[id].sh=g_wins[id].h; g_wins[id].swinw=g_wins[id].winw; g_wins[id].swinh=g_wins[id].winh; 0; }):0; g_wins[id].x=(side==2)?half:0; g_wins[id].y=0; g_wins[id].winw=half; g_wins[id].winh=dh; g_wins[id].w=(half>2*bw)?(half-2*bw):half; g_wins[id].h=(dh>tb+bw)?(dh-tb-bw):dh; g_wins[id].snapped=side; g_wins[id].maxed=0; } else return 1; g_wins[id].z=g_wz++; for(int i=0;i<WM_MAXW;i++)g_wins[i].focused=(i==id)?1:0; g_wm_focus=id; wm_composite(); return 1; }
static int efi_wm_count(void){ int n=0; for(int i=0;i<WM_MAXW;i++)n+=g_wins[i].used?1:0; return n; }
static void efi_wm_image(int id,int rx,int ry,int w,int h,const uint8_t* px){ if(id<0||id>=WM_MAXW||!g_wins[id].used||!px)return; uint32_t sw=g_wins[id].w,sh=g_wins[id].h; for(int y=0;y<h;y++){ if(ry+y<0)continue; if((uint32_t)(ry+y)>=sh)break; for(int x=0;x<w;x++){ if(rx+x<0)continue; if((uint32_t)(rx+x)>=sw)break; const uint8_t* sp=px+((uint32_t)y*(uint32_t)w+(uint32_t)x)*4u; uint32_t si=(uint32_t)(ry+y)*sw+(uint32_t)(rx+x); (si<WSURF_MAX)?(g_wbuf[id][si]=0xFF000000u|((uint32_t)sp[2]<<16)|((uint32_t)sp[1]<<8)|sp[0]):0; } } g_wm_dirty=1; }
static void efi_wm_blit(int id,int dx,int dy,const uint32_t* src,int sw,int sx,int sy,int w,int h){ if(id<0||id>=WM_MAXW||!g_wins[id].used||!src)return; uint32_t W=g_wins[id].w,H=g_wins[id].h; for(int y=0;y<h;y++){ int wy=dy+y; if(wy<0)continue; if((uint32_t)wy>=H)break; for(int x=0;x<w;x++){ int wx=dx+x; if(wx<0)continue; if((uint32_t)wx>=W)break; uint32_t si=(uint32_t)wy*W+(uint32_t)wx; (si<WSURF_MAX)?(g_wbuf[id][si]=src[(uint32_t)(sy+y)*(uint32_t)sw+(uint32_t)(sx+x)]|0xFF000000u):0; } } g_wm_dirty=1; }
static void efi_wm_line(int id,int x0,int y0,int x1,int y1,uint32_t color){ if(id<0||id>=WM_MAXW||!g_wins[id].used)return; uint32_t sw=g_wins[id].w,sh=g_wins[id].h; int dx=x1-x0,dy=y1-y0; int adx=dx<0?-dx:dx,ady=dy<0?-dy:dy; int sx=dx<0?-1:1,sy=dy<0?-1:1; int err=(adx>ady?adx:-ady)/2,e2,x=x0,y=y0,guard=0; for(;guard<8192;guard++){ if(x>=0&&(uint32_t)x<sw&&y>=0&&(uint32_t)y<sh){ uint32_t si=(uint32_t)y*sw+(uint32_t)x; (si<WSURF_MAX)?(g_wbuf[id][si]=color):0; } if(x==x1&&y==y1)break; e2=err; if(e2>-adx){err-=ady;x+=sx;} if(e2<ady){err+=adx;y+=sy;} } g_wm_dirty=1; }
static int efi_wm_resize(int id,int w,int h,uint32_t fill){ if(id<0||id>=WM_MAXW||!g_wins[id].used||w<=0||h<=0||w>320||h>240||w*h>WSURF_MAX)return 0; uint32_t bw=g_wins[id].bw,tb=g_wins[id].tb; g_wins[id].w=(uint32_t)w; g_wins[id].h=(uint32_t)h; g_wins[id].winw=(uint32_t)w+2*bw; g_wins[id].winh=(uint32_t)h+tb+2*bw; for(int p=0;p<w*h;p++)g_wbuf[id][p]=fill; g_wt_n[id]=0; wm_composite(); return 1; }
static void efi_wm_title(int id,const char* s){ if(id<0||id>=WM_MAXW||!g_wins[id].used||!s)return; int j=0; for(;s[j]&&j<23;j++)g_wtitle[id][j]=s[j]; g_wtitle[id][j]=0; wm_composite(); }
int amni_wm_close_owner(int o){ int n=0; for(int i=0;i<WM_MAXW;i++)if(g_wins[i].used&&g_wins[i].owner==o){ g_wins[i].used=0; g_wins[i].focused=0; (g_wm_focus==i)?(g_wm_focus=-1):0; n++; } if(n){ int top=-1; uint32_t tz=0; for(int i=0;i<WM_MAXW;i++)if(g_wins[i].used&&(top<0||g_wins[i].z>=tz)){top=i;tz=g_wins[i].z;} (top>=0)?(g_wins[top].focused=1,g_wm_focus=top):0; wm_composite(); } return n; }
/* ---- kernel-resident X server: real X clients connect to /tmp/.X11-unix/X0 ---- */
#define XS_MAXCONN 4
#define XS_MAXWIN 128
#define XS_MAXGC 64
#define XS_RXCAP 1572864
struct xwin_t{ int used; uint32_t id,w,h,bg,parent; int wx,wy,wmid,mapped; char name[32]; uint32_t evmask; };
struct xgc_t{ int used; uint32_t id,fg; };
static struct xconn_t{ int used,cfd,c2s,s2c,setup_done,dead; uint16_t seq; int rxlen; uint8_t rx[XS_RXCAP]; struct xwin_t win[XS_MAXWIN]; struct xgc_t gc[XS_MAXGC]; } g_xconn[XS_MAXCONN];
static uint32_t xs_scratch[640*480];
#define XS_MAXPIX 4
static struct xpix_t{ int used; uint32_t id,w,h; uint32_t px[320*240]; } g_xpix[XS_MAXPIX];
static struct xpix_t* xs_pix(uint32_t id){ for(int i=0;i<XS_MAXPIX;i++)if(g_xpix[i].used&&g_xpix[i].id==id)return &g_xpix[i]; return 0; }
static void xs_log(const char* s); static void xs_logn(const char* s,int v);
static int xpath_is(const char* k){ const char* x="/tmp/.X11-unix/X0"; int i=0; while(x[i]){ if(k[i]!=x[i])return 0; i++; } return k[i]==0; }
static int xsrv_open(int cfd,int c2s,int s2c){ for(int i=0;i<XS_MAXCONN;i++)if(!g_xconn[i].used){ struct xconn_t* c=&g_xconn[i]; for(unsigned j=0;j<sizeof(*c);j++)((uint8_t*)c)[j]=0; c->used=1; c->cfd=cfd; c->c2s=c2s; c->s2c=s2c; xs_logn("\nXS:CONNECT slot",i); xs_log("\n"); return i; } xs_log("\nXS:CONNECT-FULL\n"); return -1; }
static struct xconn_t* xsrv_byfd(int fd){ if(fd<0||fd>=EFI_NFD||!g_files[fd].used||g_files[fd].kind!=FK_UNIX)return 0; int s2c=(int)g_files[fd].evcount; for(int i=0;i<XS_MAXCONN;i++)if(g_xconn[i].used&&g_xconn[i].s2c==s2c)return &g_xconn[i]; return 0; }
static void xsrv_close_fd(int fd){ struct xconn_t* c=xsrv_byfd(fd); if(!c)return; for(int i=0;i<XS_MAXWIN;i++)if(c->win[i].used&&c->win[i].wmid>=0)efi_wm_close(c->win[i].wmid); c->used=0; }
static int g_xs_log=0;
static void xs_emit(struct xconn_t* c,const uint8_t* b,int n){ if(c->s2c<0||c->s2c>=EFI_NPIPE||!g_pipes[c->s2c].used)return; efi_pipe_wr(c->s2c,b,(uint64_t)n); }
static void xs_log(const char* s){ if(!g_xs_log||!g_syscall_ctx||!g_syscall_ctx->ser_putc)return; while(*s)g_syscall_ctx->ser_putc(*s++); }
static void xs_logn(const char* s,int v){ xs_log(s); if(!g_xs_log||!g_syscall_ctx||!g_syscall_ctx->ser_putc)return; char b[12]; int i=0; if(v<0){g_syscall_ctx->ser_putc('-');v=-v;} if(!v)b[i++]='0'; while(v){b[i++]=(char)('0'+v%10);v/=10;} while(i)g_syscall_ctx->ser_putc(b[--i]); g_syscall_ctx->ser_putc(' '); }
static void xs_p16(uint8_t* p,unsigned v){ p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); }
static void xs_p32(uint8_t* p,unsigned v){ p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); p[2]=(uint8_t)(v>>16); p[3]=(uint8_t)(v>>24); }
static unsigned xs_g16(const uint8_t* p){ return (unsigned)p[0]|((unsigned)p[1]<<8); }
static unsigned xs_g32(const uint8_t* p){ return (unsigned)p[0]|((unsigned)p[1]<<8)|((unsigned)p[2]<<16)|((unsigned)p[3]<<24); }
static long amni_bsin(int deg){ deg%=360; if(deg<0)deg+=360; int s=1; if(deg>180){deg-=180;s=-1;} long n=4L*deg*(180-deg); long d=40500-(long)deg*(180-deg); if(d==0)d=1; return (long)s*1000*n/d; }
static long amni_bcos(int deg){ return amni_bsin(deg+90); }
static int xsrv_build_setup(uint8_t* r){ for(int i=0;i<160;i++)r[i]=0; r[0]=1; r[2]=11; uint8_t* d=r+8; d[0]=1; d[6]=0x40; d[8]=0xff;d[9]=0xff;d[10]=0x1f; d[16]=4; d[18]=0xff;d[19]=0xff; d[20]=1; d[21]=1; d[24]=32; d[25]=32; d[26]=8; d[27]=255; d[32]='A';d[33]='m';d[34]='n';d[35]='i'; d[36]=24; d[37]=32; d[38]=32; uint8_t* sc=d+44; sc[0]=0x6b;sc[1]=0x02; sc[4]=0x20; sc[8]=0xff;sc[9]=0xff;sc[10]=0xff; xs_p16(sc+20,1024); xs_p16(sc+22,768); xs_p16(sc+24,270); xs_p16(sc+26,203); sc[28]=1; sc[30]=1; sc[32]=0x21; sc[38]=24; sc[39]=2; uint8_t* dp=d+84; dp[0]=24; dp[2]=1; uint8_t* vs=d+92; vs[0]=0x21; vs[4]=4; vs[5]=8; vs[6]=0;vs[7]=1; vs[10]=0xff; vs[13]=0xff; vs[16]=0xff; uint8_t* dp2=d+116; dp2[0]=32; dp2[2]=1; uint8_t* vs2=d+124; vs2[0]=0x22; vs2[4]=4; vs2[5]=8; vs2[7]=1; vs2[10]=0xff; vs2[13]=0xff; vs2[16]=0xff; r[6]=37; return 156; }
static struct xwin_t* xs_win(struct xconn_t* c,uint32_t id){ for(int i=0;i<XS_MAXWIN;i++)if(c->win[i].used&&c->win[i].id==id)return &c->win[i]; return 0; }
static struct xgc_t* xs_gc(struct xconn_t* c,uint32_t id){ for(int i=0;i<XS_MAXGC;i++)if(c->gc[i].used&&c->gc[i].id==id)return &c->gc[i]; return 0; }
static int xs_present_win(struct xwin_t* w){ if(!w)return -1; if(w->wmid>=0)return w->wmid; unsigned ww=w->w>640?640:(w->w<1?1:w->w),hh=w->h>480?480:(w->h<1?1:w->h); for(unsigned i=0;i<ww*hh&&i<WSURF_MAX;i++)xs_scratch[i]=w->bg; uint32_t px=0,py=0; int wmid=-1; efi_wm_present(xs_scratch,ww,hh,&px,&py,&wmid); w->wmid=wmid; if(wmid>=0&&w->name[0])efi_wm_title(wmid,w->name); return wmid; }
static int xs_resolve(struct xconn_t* c,uint32_t id,int* ox,int* oy){ *ox=0; *oy=0; struct xwin_t* w=xs_win(c,id); int guard=0; while(w&&guard++<16){ if(w->wmid>=0)return w->wmid; if(w->parent==0x26b||w->parent==0)return xs_present_win(w); *ox+=w->wx; *oy+=w->wy; w=xs_win(c,w->parent); } return -1; }
static void xsrv_deliver_input(int wmid,int etype,int detail,int rx,int ry){
    if(wmid<0||wmid>=WM_MAXW)return;
    unsigned msel=(etype==2)?0x1u:(etype==3)?0x2u:(etype==4)?0x4u:(etype==5)?0x8u:(etype==6)?0x40u:0u;
    if(!msel)return;
    int ex=rx,ey=ry;
    if(g_wins[wmid].used){ ex=rx-(int)(g_wins[wmid].x+g_wins[wmid].bw); ey=ry-(int)(g_wins[wmid].y+g_wins[wmid].tb+g_wins[wmid].bw); }
    for(int ci=0;ci<XS_MAXCONN;ci++){ if(!g_xconn[ci].used||g_xconn[ci].dead)continue; struct xconn_t* c=&g_xconn[ci]; for(int wi=0;wi<XS_MAXWIN;wi++){ struct xwin_t* w=&c->win[wi]; if(!w->used||w->wmid!=wmid)continue; if(!(w->evmask&msel))return; uint8_t ev[32]; for(int i=0;i<32;i++)ev[i]=0; ev[0]=(uint8_t)etype; ev[1]=(uint8_t)detail; xs_p16(ev+2,c->seq); xs_p32(ev+8,0x26b); xs_p32(ev+12,w->id); xs_p16(ev+20,(unsigned)(uint16_t)(short)rx); xs_p16(ev+22,(unsigned)(uint16_t)(short)ry); xs_p16(ev+24,(unsigned)(uint16_t)(short)ex); xs_p16(ev+26,(unsigned)(uint16_t)(short)ey); ev[30]=1; xs_emit(c,ev,32); return; } }
}
static void xsrv_dispatch(struct xconn_t* c,uint8_t* p,int blen){
    unsigned op=p[0]; xs_logn("xop",(int)op); uint8_t rep[44]; for(int i=0;i<44;i++)rep[i]=0; rep[0]=1; xs_p16(rep+2,c->seq);
    if(op==98){ unsigned nl=xs_g16(p+4); const char* bn="BIG-REQUESTS"; int isbr=(nl==12); for(int i=0;i<12&&isbr;i++)if(p[8+i]!=(uint8_t)bn[i])isbr=0; if(isbr){ rep[8]=1; rep[9]=134; rep[10]=0; rep[11]=0; } xs_emit(c,rep,32); return; }
    if(op==134){ xs_p32(rep+8,(unsigned)(XS_RXCAP/4)); xs_emit(c,rep,32); return; }
    if(op==16){ xs_p32(rep+8,0x100u+c->seq); xs_emit(c,rep,32); return; }
    if(op==20){ xs_emit(c,rep,32); return; }
    if(op==18){ uint32_t id=xs_g32(p+4),prop=xs_g32(p+8); unsigned fmt=p[16],dlen=xs_g32(p+20); struct xwin_t* w=xs_win(c,id); if(w&&fmt==8&&(prop==39||prop>=0x100)&&dlen>0){ unsigned n=dlen<31?dlen:31; for(unsigned i=0;i<n;i++)w->name[i]=(char)p[24+i]; w->name[n]=0; if(w->wmid>=0)efi_wm_title(w->wmid,w->name); } return; }
    if(op==43){ rep[1]=1; xs_p32(rep+8,0x26b); xs_emit(c,rep,32); return; }
    if(op==38){ uint32_t qid=xs_g32(p+4); rep[1]=1; xs_p32(rep+8,0x26b); xs_p32(rep+12,0); xs_p16(rep+16,(unsigned)g_ptr_x); xs_p16(rep+18,(unsigned)g_ptr_y); int wx=g_ptr_x,wy=g_ptr_y; struct xwin_t* qw=xs_win(c,qid); if(qw&&qw->wmid>=0&&qw->wmid<WM_MAXW&&g_wins[qw->wmid].used){ wx=g_ptr_x-(int)(g_wins[qw->wmid].x+g_wins[qw->wmid].bw); wy=g_ptr_y-(int)(g_wins[qw->wmid].y+g_wins[qw->wmid].tb+g_wins[qw->wmid].bw); } xs_p16(rep+20,(unsigned)(uint16_t)(short)wx); xs_p16(rep+22,(unsigned)(uint16_t)(short)wy); xs_emit(c,rep,32); return; }
    if(op==15){ xs_p32(rep+8,0x26b); xs_p32(rep+12,0x26b); xs_p16(rep+16,0); xs_emit(c,rep,32); return; }
    if(op==40){ rep[1]=1; xs_emit(c,rep,32); return; }
    if(op==14){ uint32_t id=xs_g32(p+4); struct xwin_t* w=xs_win(c,id); rep[1]=24; xs_p32(rep+8,0x26b); xs_p16(rep+12,0); xs_p16(rep+14,0); xs_p16(rep+16,w?w->w:1024); xs_p16(rep+18,w?w->h:768); xs_p16(rep+20,0); xs_emit(c,rep,32); return; }
    if(op==3){ uint32_t id=xs_g32(p+4); struct xwin_t* w=xs_win(c,id); xs_p32(rep+4,3); rep[1]=0; xs_p32(rep+8,0x21); xs_p16(rep+12,1); rep[26]=(w&&w->mapped)?2:0; xs_p32(rep+28,0x20); if(w){ xs_p32(rep+32,w->evmask); xs_p32(rep+36,w->evmask); } xs_emit(c,rep,44); return; }
    if(op==55||op==56){ uint32_t gid=xs_g32(p+4); unsigned mask=(op==55)?xs_g32(p+12):xs_g32(p+8); const uint8_t* v=p+((op==55)?16:12); struct xgc_t* g=xs_gc(c,gid); if(!g&&op==55){ for(int i=0;i<XS_MAXGC;i++)if(!c->gc[i].used){ g=&c->gc[i]; g->used=1; g->id=gid; g->fg=0xFF000000u; break; } } if(g){ int vi=0; for(int bit=0;bit<24;bit++)if(mask&(1u<<bit)){ unsigned val=xs_g32(v+vi*4); if(bit==2)g->fg=val|0xFF000000u; vi++; } } return; }
    if(op==1){ uint32_t id=xs_g32(p+4),par=xs_g32(p+8); int wx=(int)(short)xs_g16(p+12),wy=(int)(short)xs_g16(p+14); unsigned w=xs_g16(p+16),h=xs_g16(p+18); unsigned mask=xs_g32(p+28); const uint8_t* v=p+32; unsigned bg=0xFF1E2A3Au,evm=0; int vi=0; for(int bit=0;bit<24;bit++)if(mask&(1u<<bit)){ unsigned val=xs_g32(v+vi*4); if(bit==1)bg=val|0xFF000000u; if(bit==11)evm=val; vi++; } for(int i=0;i<XS_MAXWIN;i++)if(!c->win[i].used){ c->win[i].used=1; c->win[i].id=id; c->win[i].parent=par; c->win[i].wx=wx; c->win[i].wy=wy; c->win[i].w=w; c->win[i].h=h; c->win[i].bg=bg; c->win[i].evmask=evm; c->win[i].wmid=-1; c->win[i].mapped=0; break; } return; }
    if(op==2){ uint32_t id=xs_g32(p+4); struct xwin_t* w=xs_win(c,id); unsigned mask=xs_g32(p+8); const uint8_t* v=p+12; if(w){ int vi=0; for(int bit=0;bit<24;bit++)if(mask&(1u<<bit)){ unsigned val=xs_g32(v+vi*4); if(bit==1)w->bg=val|0xFF000000u; if(bit==11)w->evmask=val; vi++; } } return; }
    if(op==8){ uint32_t id=xs_g32(p+4); struct xwin_t* w=xs_win(c,id); if(w){ w->mapped=1; int toplevel=(w->parent==0x26b||w->parent==0); if(toplevel){ int wmid=xs_present_win(w); if(wmid>=0){ unsigned ww=w->w>640?640:(w->w<1?1:w->w),hh=w->h>480?480:(w->h<1?1:w->h); if(w->evmask&0x20000u){ uint8_t mn[32]; for(int i=0;i<32;i++)mn[i]=0; mn[0]=19; xs_p16(mn+2,c->seq); xs_p32(mn+4,id); xs_p32(mn+8,id); xs_emit(c,mn,32); uint8_t cn[32]; for(int i=0;i<32;i++)cn[i]=0; cn[0]=22; xs_p16(cn+2,c->seq); xs_p32(cn+4,id); xs_p32(cn+8,id); xs_p16(cn+16,(unsigned)w->wx); xs_p16(cn+18,(unsigned)w->wy); xs_p16(cn+20,ww); xs_p16(cn+22,hh); xs_emit(c,cn,32); } uint8_t ev[32]; for(int i=0;i<32;i++)ev[i]=0; ev[0]=12; xs_p16(ev+2,c->seq); xs_p32(ev+4,id); xs_p16(ev+12,ww); xs_p16(ev+14,hh); xs_emit(c,ev,32); } } else { int ox,oy,wm=xs_resolve(c,id,&ox,&oy); if(wm>=0)efi_wm_fill(wm,ox,oy,(int)w->w,(int)w->h,w->bg); uint8_t ev[32]; for(int i=0;i<32;i++)ev[i]=0; ev[0]=12; xs_p16(ev+2,c->seq); xs_p32(ev+4,id); xs_p16(ev+12,(unsigned)w->w); xs_p16(ev+14,(unsigned)w->h); xs_emit(c,ev,32); } } return; }
    if(op==10){ uint32_t id=xs_g32(p+4); struct xwin_t* w=xs_win(c,id); if(w){ w->mapped=0; if(w->evmask&0x20000u){ uint8_t ev[32]; for(int i=0;i<32;i++)ev[i]=0; ev[0]=18; xs_p16(ev+2,c->seq); xs_p32(ev+4,id); xs_p32(ev+8,id); xs_emit(c,ev,32); } } return; }
    if(op==25){ uint32_t dst=xs_g32(p+4); const uint8_t* sev=p+12; uint8_t ev[32]; for(int i=0;i<32;i++)ev[i]=sev[i]; ev[0]|=0x80; xs_p16(ev+2,c->seq); if(dst==0||dst==1){ if(g_wm_focus>=0)for(int wi=0;wi<XS_MAXWIN;wi++)if(c->win[wi].used&&c->win[wi].wmid==g_wm_focus){ xs_emit(c,ev,32); break; } } else { struct xwin_t* w=xs_win(c,dst); if(w)xs_emit(c,ev,32); } return; }
    if(op==9){ uint32_t id=xs_g32(p+4); for(int i=0;i<XS_MAXWIN;i++){ struct xwin_t* w=&c->win[i]; if(w->used&&w->parent==id&&id!=0){ w->mapped=1; int ox,oy,wm=xs_resolve(c,w->id,&ox,&oy); if(wm>=0)efi_wm_fill(wm,ox,oy,(int)w->w,(int)w->h,w->bg); uint8_t ev[32]; for(int k=0;k<32;k++)ev[k]=0; ev[0]=12; xs_p16(ev+2,c->seq); xs_p32(ev+4,w->id); xs_p16(ev+12,(unsigned)w->w); xs_p16(ev+14,(unsigned)w->h); xs_emit(c,ev,32); } } return; }
    if(op==12){ uint32_t id=xs_g32(p+4); struct xwin_t* w=xs_win(c,id); unsigned mask=xs_g16(p+8); const uint8_t* v=p+12; if(w){ int vi=0; for(int bit=0;bit<7;bit++)if(mask&(1u<<bit)){ unsigned val=xs_g32(v+vi*4); if(bit==0)w->wx=(int)(short)val; if(bit==1)w->wy=(int)(short)val; if(bit==2&&(val&0xFFFF))w->w=val&0xFFFF; if(bit==3&&(val&0xFFFF))w->h=val&0xFFFF; vi++; } } return; }
    if(op==61){ uint32_t id=xs_g32(p+4); struct xwin_t* w=xs_win(c,id); int ox,oy,wm=xs_resolve(c,id,&ox,&oy); if(w&&wm>=0){ int x=(int)(short)xs_g16(p+8),y=(int)(short)xs_g16(p+10); unsigned ww=xs_g16(p+12),hh=xs_g16(p+14); if(!ww)ww=w->w; if(!hh)hh=w->h; efi_wm_fill(wm,x+ox,y+oy,(int)ww,(int)hh,w->bg); } return; }
    if(op==70){ uint32_t id=xs_g32(p+4),gid=xs_g32(p+8); struct xgc_t* g=xs_gc(c,gid); int ox,oy,wm=xs_resolve(c,id,&ox,&oy); if(wm>=0){ unsigned fg=g?g->fg:0xFFFFFFFFu; int nr=(blen-12)/8; const uint8_t* rp=p+12; for(int i=0;i<nr;i++){ int rx=(int)(short)xs_g16(rp),ry=(int)(short)xs_g16(rp+2); unsigned rw=xs_g16(rp+4),rh=xs_g16(rp+6); efi_wm_fill(wm,rx+ox,ry+oy,(int)rw,(int)rh,fg); rp+=8; } } return; }
    if(op==69){ uint32_t id=xs_g32(p+4),gid=xs_g32(p+8); struct xgc_t* g=xs_gc(c,gid); int ox,oy,wm=xs_resolve(c,id,&ox,&oy); if(wm>=0){ unsigned fg=g?g->fg:0xFF000000u; int cm=p[12]; int np=(blen-16)/4; (np>=3&&np<=64)?({ int vx[64],vy[64]; const uint8_t* sp=p+16; int cxp=0,cyp=0; for(int i=0;i<np;i++){ int x=(int)(short)xs_g16(sp),y=(int)(short)xs_g16(sp+2); (cm==1&&i>0)?(cxp+=x,cyp+=y):(cxp=x,cyp=y); vx[i]=cxp+ox; vy[i]=cyp+oy; sp+=4; } int ymin=vy[0],ymax=vy[0]; for(int i=1;i<np;i++){ (vy[i]<ymin)?ymin=vy[i]:0; (vy[i]>ymax)?ymax=vy[i]:0; } for(int y=ymin;y<=ymax;y++){ int xc[64]; int nx=0; for(int i=0;i<np;i++){ int j=(i+1)%np; int y0=vy[i],y1=vy[j],x0=vx[i],x1=vx[j]; ((y0<=y&&y1>y)||(y1<=y&&y0>y))?({ int xi=x0+(int)((long)(y-y0)*(x1-x0)/(y1-y0)); (nx<64)?(xc[nx++]=xi):0; 0;}):0; } for(int a=0;a<nx-1;a++)for(int b=a+1;b<nx;b++)(xc[b]<xc[a])?({int t=xc[a];xc[a]=xc[b];xc[b]=t;0;}):0; for(int a=0;a+1<nx;a+=2)efi_wm_fill(wm,xc[a],y,xc[a+1]-xc[a]+1,1,fg); } 0;}):0; } return; }
    if(op==76){ uint32_t id=xs_g32(p+4),gid=xs_g32(p+8); struct xgc_t* g=xs_gc(c,gid); int ox,oy,wm=xs_resolve(c,id,&ox,&oy); if(wm>=0){ int n=p[1]; int x=(int)(short)xs_g16(p+12),y=(int)(short)xs_g16(p+14); char s[80]; int k=0; for(int i=0;i<n&&k<79;i++)s[k++]=(char)p[16+i]; s[k]=0; efi_wm_text(wm,x+ox,y+oy-10,g?g->fg:0xFFFFFFFFu,s); } return; }
    if(op==71||op==68){ uint32_t id=xs_g32(p+4),gid=xs_g32(p+8); struct xgc_t* g=xs_gc(c,gid); int ox,oy,wm=xs_resolve(c,id,&ox,&oy); if(wm>=0){ unsigned fg=g?g->fg:0xFFFFFFFFu; int na=(blen-12)/12; const uint8_t* ap=p+12; for(int a=0;a<na&&a<64;a++){ int ax=(int)(short)xs_g16(ap),ay=(int)(short)xs_g16(ap+2); int aw=(int)xs_g16(ap+4),ah=(int)xs_g16(ap+6); int a1=(int)(short)xs_g16(ap+8),a2=(int)(short)xs_g16(ap+10); int rx=aw/2,ry=ah/2; if(rx<1)rx=1; if(ry<1)ry=1; int cx=ax+rx+ox,cy=ay+ry+oy; int full=(a2>=360*64||a2<=-360*64); full?({for(int yy=-ry;yy<=ry;yy++){ long rem=(long)ry*ry-(long)yy*yy; if(rem<0)rem=0; long lim=(long)rx*rx*rem; int xx=0; while((long)(xx+1)*(xx+1)*ry*ry<=lim)xx++; efi_wm_fill(wm,cx-xx,cy+yy,2*xx+1,1,fg); }0;}):({int a1d=a1/64,a2d=a2/64; (a2d<0)?(a1d+=a2d,a2d=-a2d):0; int aed=a1d+a2d; long sdx=amni_bcos(a1d),sdy=amni_bsin(a1d),edx=amni_bcos(aed),edy=amni_bsin(aed); for(int yy=-ry;yy<=ry;yy++)for(int xx=-rx;xx<=rx;xx++){ ((long)xx*xx*ry*ry+(long)yy*yy*rx*rx<=(long)rx*rx*ry*ry)?({int px=xx,py=-yy; long cs=sdx*py-sdy*px,ce=(long)px*edy-(long)py*edx; int inw=(a2d<=180)?(cs>=0&&ce>=0):(cs>=0||ce>=0); inw?efi_wm_fill(wm,cx+xx,cy+yy,1,1,fg):(void)0;0;}):0; }0;}); ap+=12; } } return; }
    if(op==84){ unsigned r16=xs_g16(p+8),g16v=xs_g16(p+10),b16=xs_g16(p+12); unsigned pix=(((r16>>8)&0xff)<<16)|(((g16v>>8)&0xff)<<8)|((b16>>8)&0xff); xs_p16(rep+8,r16); xs_p16(rep+10,g16v); xs_p16(rep+12,b16); xs_p32(rep+16,pix); xs_emit(c,rep,32); return; }
    if(op==85){ unsigned nlen=xs_g16(p+8); const char* nm=(const char*)(p+12); char c0=(nlen>0)?nm[0]:0,c1=(nlen>1)?nm[1]:0,c2=(nlen>2)?nm[2]:0,c3=(nlen>3)?nm[3]:0; unsigned r=128,g=128,b=128; if(c0=='#'){ unsigned v=0; for(unsigned i=1;i<nlen&&i<7;i++){ char h=nm[i]; unsigned d=(h>='0'&&h<='9')?(unsigned)(h-'0'):((h>='a'&&h<='f')?(unsigned)(h-'a'+10):((h>='A'&&h<='F')?(unsigned)(h-'A'+10):0)); v=(v<<4)|d; } r=(v>>16)&0xff; g=(v>>8)&0xff; b=v&0xff; } else if(c0=='w'){r=g=b=255;} else if(c0=='b'&&c1=='l'&&c2=='u'){r=0;g=0;b=255;} else if(c0=='b'){r=g=b=0;} else if(c0=='r'){r=255;g=0;b=0;} else if(c0=='g'&&(c2=='a'||c3=='y')){r=g=b=190;} else if(c0=='g'){r=0;g=255;b=0;} else if(c0=='y'){r=255;g=255;b=0;} else if(c0=='c'){r=0;g=255;b=255;} else if(c0=='m'){r=255;g=0;b=255;} else if(c0=='n'){r=0;g=0;b=128;} unsigned pix=(r<<16)|(g<<8)|b; xs_p32(rep+8,pix); xs_p16(rep+12,(unsigned)r*257); xs_p16(rep+14,(unsigned)g*257); xs_p16(rep+16,(unsigned)b*257); xs_p16(rep+18,(unsigned)r*257); xs_p16(rep+20,(unsigned)g*257); xs_p16(rep+22,(unsigned)b*257); xs_emit(c,rep,32); return; }
    if(op==91){ int n=(blen-8)/4; if(n<0)n=0; xs_p32(rep+4,(unsigned)(2*n)); xs_p16(rep+8,(unsigned)n); xs_emit(c,rep,32); for(int i=0;i<n;i++){ unsigned pix=xs_g32(p+8+i*4); uint8_t cc[8]; for(int j=0;j<8;j++)cc[j]=0; xs_p16(cc+0,((pix>>16)&0xff)*0x101u); xs_p16(cc+2,((pix>>8)&0xff)*0x101u); xs_p16(cc+4,(pix&0xff)*0x101u); xs_emit(c,cc,8); } return; }
    if(op==92){ unsigned pix=0xFFFFFF; xs_p16(rep+8,((pix>>16)&0xff)*0x101u); xs_p16(rep+10,((pix>>8)&0xff)*0x101u); xs_p16(rep+12,(pix&0xff)*0x101u); xs_p16(rep+14,((pix>>16)&0xff)*0x101u); xs_p16(rep+16,((pix>>8)&0xff)*0x101u); xs_p16(rep+18,(pix&0xff)*0x101u); xs_emit(c,rep,32); return; }
    if(op==72){ uint32_t did=xs_g32(p+4); unsigned fmt=p[1],w=xs_g16(p+12),h=xs_g16(p+14); int dx=(int)(short)xs_g16(p+16),dy=(int)(short)xs_g16(p+18); unsigned depth=p[21]; if(fmt==2&&(depth==24||depth==32)&&(unsigned)blen>=24u+w*h*4u){ const uint8_t* img=p+24; struct xpix_t* pm=xs_pix(did); if(pm){ for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){ int px=dx+(int)x,py=dy+(int)y; if(px>=0&&(uint32_t)px<pm->w&&py>=0&&(uint32_t)py<pm->h){ const uint8_t* sp=img+((uint32_t)y*w+x)*4u; pm->px[(uint32_t)py*pm->w+(uint32_t)px]=0xFF000000u|((uint32_t)sp[2]<<16)|((uint32_t)sp[1]<<8)|sp[0]; } } } else { int ox,oy,wm=xs_resolve(c,did,&ox,&oy); if(wm>=0)efi_wm_image(wm,dx+ox,dy+oy,(int)w,(int)h,img); } } return; }
    if(op==53){ uint32_t pid=xs_g32(p+4); unsigned w=xs_g16(p+12),h=xs_g16(p+14); if(w>320)w=320; if(h>240)h=240; for(int i=0;i<XS_MAXPIX;i++)if(!g_xpix[i].used){ g_xpix[i].used=1; g_xpix[i].id=pid; g_xpix[i].w=w; g_xpix[i].h=h; for(unsigned k=0;k<w*h&&k<320*240;k++)g_xpix[i].px[k]=0xFF000000u; break; } return; }
    if(op==54){ uint32_t pid=xs_g32(p+4); for(int i=0;i<XS_MAXPIX;i++)if(g_xpix[i].used&&g_xpix[i].id==pid){ g_xpix[i].used=0; break; } return; }
    if(op==62){ uint32_t src=xs_g32(p+4),dst=xs_g32(p+8); int sx=(int)(short)xs_g16(p+16),sy=(int)(short)xs_g16(p+18),dx=(int)(short)xs_g16(p+20),dy=(int)(short)xs_g16(p+22); unsigned w=xs_g16(p+24),h=xs_g16(p+26); struct xpix_t* pm=xs_pix(src); int ox,oy,wm=xs_resolve(c,dst,&ox,&oy); if(pm&&wm>=0)efi_wm_blit(wm,dx+ox,dy+oy,pm->px,(int)pm->w,sx,sy,(int)w,(int)h); return; }
    if(op==66){ uint32_t id=xs_g32(p+4),gid=xs_g32(p+8); struct xgc_t* g=xs_gc(c,gid); int ox,oy,wm=xs_resolve(c,id,&ox,&oy); if(wm>=0){ unsigned fg=g?g->fg:0xFFFFFFFFu; int ns=(blen-12)/8; const uint8_t* sp=p+12; for(int i=0;i<ns;i++){ int x1=(int)(short)xs_g16(sp),y1=(int)(short)xs_g16(sp+2),x2=(int)(short)xs_g16(sp+4),y2=(int)(short)xs_g16(sp+6); efi_wm_line(wm,x1+ox,y1+oy,x2+ox,y2+oy,fg); sp+=8; } } return; }
    if(op==64){ uint32_t id=xs_g32(p+4),gid=xs_g32(p+8); struct xgc_t* g=xs_gc(c,gid); int ox,oy,wm=xs_resolve(c,id,&ox,&oy); if(wm>=0){ unsigned fg=g?g->fg:0xFFFFFFFFu; int np=(blen-12)/4,mode=p[1],px=0,py=0; const uint8_t* sp=p+12; for(int i=0;i<np;i++){ int x=(int)(short)xs_g16(sp),y=(int)(short)xs_g16(sp+2); int ax=(mode==1&&i>0)?px+x:x, ay=(mode==1&&i>0)?py+y:y; if(i>0)efi_wm_line(wm,px+ox,py+oy,ax+ox,ay+oy,fg); px=ax; py=ay; sp+=4; } } return; }
    if(op==65){ uint32_t id=xs_g32(p+4),gid=xs_g32(p+8); struct xgc_t* g=xs_gc(c,gid); int ox,oy,wm=xs_resolve(c,id,&ox,&oy); if(wm>=0){ unsigned fg=g?g->fg:0xFFFFFFFFu; int np=(blen-12)/4; const uint8_t* sp=p+12; for(int i=0;i<np;i++){ int x=(int)(short)xs_g16(sp),y=(int)(short)xs_g16(sp+2); efi_wm_fill(wm,x+ox,y+oy,1,1,fg); sp+=4; } } return; }
    if(op==78||op==79||op==81||op==82){ return; }
    if(op==83){ xs_emit(c,rep,32); return; }
    if(op==4){ uint32_t id=xs_g32(p+4); struct xwin_t* w=xs_win(c,id); if(w){ if(w->wmid>=0)efi_wm_close(w->wmid); w->used=0; } return; }
    if(op==44){ uint8_t qk[40]; for(int i=0;i<40;i++)qk[i]=0; qk[0]=1; xs_p16(qk+2,c->seq); xs_p32(qk+4,2); xs_emit(c,qk,40); return; }
    if(op==101){ static const unsigned kst[64]={0,0xff1b,'1','2','3','4','5','6','7','8','9','0','-','=',0xff08,0xff09,'q','w','e','r','t','y','u','i','o','p','[',']',0xff0d,0xffe3,'a','s','d','f','g','h','j','k','l',';',0x27,0x60,0xffe1,0x5c,'z','x','c','v','b','n','m',',','.','/',0xffe2,0xffaa,0xffe9,' ',0xffe5,0xffbe,0xffbf,0xffc0,0xffc1,0xffc2}; unsigned first=p[4],count=p[5]; if(count>248)count=248; unsigned tot=32u+count*4u; uint8_t kb[32+248*4]; for(unsigned i=0;i<tot;i++)kb[i]=0; kb[0]=1; kb[1]=1; xs_p16(kb+2,c->seq); xs_p32(kb+4,count); for(unsigned i=0;i<count;i++){ unsigned kc=first+i; unsigned ev=kc-8; unsigned sym=(kc>=8&&ev<64)?kst[ev]:0; xs_p32(kb+32+i*4,sym); } xs_emit(c,kb,tot); return; }
    if(op==119){ uint8_t mm[40]; for(int i=0;i<40;i++)mm[i]=0; mm[0]=1; mm[1]=1; xs_p16(mm+2,c->seq); xs_p32(mm+4,2); xs_emit(c,mm,40); return; }
    if(op==74){ uint32_t id=xs_g32(p+4),gid=xs_g32(p+8); struct xgc_t* g=xs_gc(c,gid); int ox,oy,wm=xs_resolve(c,id,&ox,&oy); if(wm>=0){ int x=(int)(short)xs_g16(p+12),y=(int)(short)xs_g16(p+14); int i=16,curx=x; while(i+2<=blen){ unsigned m=p[i]; if(m==255){ i+=5; continue; } if(m==0)break; int delta=(int)(signed char)p[i+1]; curx+=delta; char s[80]; int k=0; for(unsigned j=0;j<m&&k<79&&(i+2+(int)j)<blen;j++)s[k++]=(char)p[i+2+j]; s[k]=0; efi_wm_text(wm,curx+ox,y+oy-10,g?g->fg:0xFF000000u,s); curx+=(int)m*16; i+=2+(int)m; } } return; }
    if(op==47){ uint8_t qf[60]; for(int i=0;i<60;i++)qf[i]=0; qf[0]=1; xs_p16(qf+2,c->seq); xs_p32(qf+4,7); xs_p16(qf+10,16); xs_p16(qf+12,16); xs_p16(qf+14,13); xs_p16(qf+16,3); xs_p16(qf+26,16); xs_p16(qf+28,16); xs_p16(qf+30,13); xs_p16(qf+32,3); xs_p16(qf+40,0x20); xs_p16(qf+42,0x7e); xs_p16(qf+44,0x20); qf[51]=1; xs_p16(qf+52,13); xs_p16(qf+54,3); xs_emit(c,qf,60); return; }
    if(op==48){ unsigned rl=xs_g16(p+2); int nch=(rl>=2)?((int)(rl-2)*2-(p[1]?1:0)):0; if(nch<0)nch=0; if(nch>1023)nch=1023; uint8_t qe[32]; for(int i=0;i<32;i++)qe[i]=0; qe[0]=1; qe[1]=0; xs_p16(qe+2,c->seq); xs_p16(qe+8,13); xs_p16(qe+10,3); xs_p16(qe+12,13); xs_p16(qe+14,3); xs_p32(qe+16,(unsigned)(nch*16)); xs_p32(qe+24,(unsigned)(nch*16)); xs_emit(c,qe,32); return; }
    if(op==17||op==21||op==23||op==49||op==52||op==73||op==99||op==103||op==106||op==108||op==110||op==117){ xs_emit(c,rep,32); return; }
}
static void xsrv_pump_fd(int fd){
    struct xconn_t* c=xsrv_byfd(fd); if(!c||c->dead)return;
    { amni_kbd_ps2_poll(); int xf=0; for(int qi=0;qi<XS_MAXCONN&&!xf;qi++)if(g_xconn[qi].used)for(int wj=0;wj<XS_MAXWIN;wj++)if(g_xconn[qi].win[wj].used&&g_xconn[qi].win[wj].mapped&&g_xconn[qi].win[wj].wmid==g_wm_focus){xf=1;break;} if(xf){ while(g_inring.rd!=g_inring.wr){ uint8_t* ie=g_inring.buf+g_inring.rd*24; uint16_t ity=*(uint16_t*)(void*)(ie+16),ico=*(uint16_t*)(void*)(ie+18); int32_t iva=*(int32_t*)(void*)(ie+20); g_inring.rd=(g_inring.rd+1)&31; if(ity==3){ if(ico==0)g_ptr_x=iva; else if(ico==1)g_ptr_y=iva; xsrv_deliver_input(g_wm_focus,6,0,g_ptr_x,g_ptr_y); } else if(ity==1&&(ico==0x110||ico==0x111||ico==0x112)){ int bn=(ico==0x110)?1:((ico==0x111)?3:2); xsrv_deliver_input(g_wm_focus,iva?4:5,bn,g_ptr_x,g_ptr_y); } else if(ity==1){ xsrv_deliver_input(g_wm_focus,iva?2:3,(int)ico+8,g_ptr_x,g_ptr_y); } } } }
    int ci=c->c2s; if(ci>=0&&ci<EFI_NPIPE&&g_pipes[ci].used){ for(;;){ uint64_t avail=g_pipes[ci].wpos-g_pipes[ci].rpos; if(!avail||c->rxlen>=XS_RXCAP)break; uint64_t room=(uint64_t)(XS_RXCAP-c->rxlen),want=avail<room?avail:room; uint64_t n=efi_pipe_rd(ci,c->rx+c->rxlen,want); if(!n)break; c->rxlen+=(int)n; } }
    if(!c->setup_done){ if(c->rxlen<12)return; if(c->rx[0]!=0x6c){ uint8_t f[8]={0}; xs_emit(c,f,8); c->dead=1; return; } unsigned nl=xs_g16(c->rx+6),dl=xs_g16(c->rx+8); int total=12+(int)((nl+3)&~3u)+(int)((dl+3)&~3u); if(c->rxlen<total)return; int rem=c->rxlen-total; for(int i=0;i<rem;i++)c->rx[i]=c->rx[total+i]; c->rxlen=rem; uint8_t sb[160]; int sn=xsrv_build_setup(sb); xs_emit(c,sb,sn); c->setup_done=1; xs_log("\nXS:SETUP-OK\n"); }
    while(c->rxlen>=4){ unsigned blen=4u*xs_g16(c->rx+2); if(blen==0){ if(c->rxlen<8)break; unsigned full=4u*xs_g32(c->rx+4); if(full<8||full>(unsigned)XS_RXCAP){ xs_logn("Xdead-bigreq op=",c->rx[0]); c->dead=1; break; } if((unsigned)c->rxlen<full)break; for(int i=4;i<c->rxlen-4;i++)c->rx[i]=c->rx[i+4]; c->rxlen-=4; unsigned nb=full-4; c->seq++; xs_logn("Xbop=",c->rx[0]); xsrv_dispatch(c,c->rx,(int)nb); int rem2=c->rxlen-(int)nb; for(int i=0;i<rem2;i++)c->rx[i]=c->rx[(int)nb+i]; c->rxlen=rem2; continue; } if(blen<4){ xs_logn("Xdead-badlen op=",c->rx[0]); c->dead=1; break; } if((unsigned)c->rxlen<blen)break; c->seq++; xs_logn("Xop=",c->rx[0]); xsrv_dispatch(c,c->rx,(int)blen); int rem=c->rxlen-(int)blen; for(int i=0;i<rem;i++)c->rx[i]=c->rx[(int)blen+i]; c->rxlen=rem; }
    g_wm_dirty?(wm_composite(),g_wm_dirty=0):0;
}
static int efi_sys_fb_ioctl(int fd, uint64_t req, void* arg){ if(fd<3||fd>=EFI_NFD||!g_files[fd].used||!arg)return 0; uint8_t* a=(uint8_t*)arg; if(g_files[fd].kind==FK_INPUT){ if(req==0x80044501){ *(int*)(void*)a=0x010001; return 1; } if((req&0xFFFFu)==0x4506){ const char* nm="amni-input"; int i=0; while(nm[i]&&i<31){a[i]=(uint8_t)nm[i];i++;} a[i]=0; return 1; } if((req&0xFF00u)==0x4500||(req&0xFFFFu)==0x4518){ uint64_t sz=(req>>16)&0x3FFF; for(uint64_t i=0;i<sz;i++)a[i]=0; return 1; } return 0; } if(g_files[fd].kind!=FK_FBDEV)return 0; if(req==0x4600){ for(int i=0;i<160;i++)a[i]=0; *(uint32_t*)(void*)(a+0)=g_fb_w; *(uint32_t*)(void*)(a+4)=g_fb_h; *(uint32_t*)(void*)(a+8)=g_fb_w; *(uint32_t*)(void*)(a+12)=g_fb_h; *(uint32_t*)(void*)(a+24)=32; return 1; } if(req==0x4602){ for(int i=0;i<80;i++)a[i]=0; *(uint32_t*)(void*)(a+24)=g_fb_stride*4u*g_fb_h; *(uint32_t*)(void*)(a+48)=g_fb_stride*4u; return 1; } if(req==0x41570001){ const uint32_t* surf=(const uint32_t*)(uintptr_t)*(uint64_t*)(void*)(a+0); uint32_t w=*(uint32_t*)(void*)(a+8),h=*(uint32_t*)(void*)(a+12),ox=0,oy=0; int id=-1; efi_wm_present(surf,w,h,&ox,&oy,&id); *(uint32_t*)(void*)(a+16)=ox; *(uint32_t*)(void*)(a+20)=oy; *(int32_t*)(void*)(a+24)=id; return 1; } if(req==0x41570002){ efi_wm_click(*(uint32_t*)(void*)(a+0),*(uint32_t*)(void*)(a+4),*(int32_t*)(void*)(a+8)); return 1; } if(req==0x41570003){ int id=*(int32_t*)(void*)(a+0); efi_wm_poll(id,a); return 1; } if(req==0x41570004){ efi_wm_move(*(int32_t*)(void*)(a+0),*(uint32_t*)(void*)(a+4),*(uint32_t*)(void*)(a+8)); return 1; } if(req==0x41570006){ wm_input(*(int32_t*)(void*)(a+0),*(int32_t*)(void*)(a+4),*(int32_t*)(void*)(a+8)); return 1; } if(req==0x41570007){ efi_wm_text(*(int32_t*)(void*)(a+0),*(int32_t*)(void*)(a+4),*(int32_t*)(void*)(a+8),*(uint32_t*)(void*)(a+12),(const char*)(uintptr_t)*(uint64_t*)(void*)(a+16)); return 1; } if(req==0x41570008){ efi_wm_fill(*(int32_t*)(void*)(a+0),*(int32_t*)(void*)(a+4),*(int32_t*)(void*)(a+8),*(int32_t*)(void*)(a+12),*(int32_t*)(void*)(a+16),*(uint32_t*)(void*)(a+20)); return 1; } if(req==0x41570009){ int id=*(int32_t*)(void*)(a+0); int cl=efi_wm_close(id); *(int32_t*)(void*)(a+4)=cl; *(int32_t*)(void*)(a+8)=efi_wm_count(); return 1; } if(req==0x4157000A){ efi_wm_puts(*(int32_t*)(void*)(a+0),*(uint32_t*)(void*)(a+4),*(uint32_t*)(void*)(a+8),(const char*)(uintptr_t)*(uint64_t*)(void*)(a+16)); return 1; } if(req==0x4157000B){ efi_wm_write(*(int32_t*)(void*)(a+0),*(uint32_t*)(void*)(a+4),*(uint32_t*)(void*)(a+8),(const char*)(uintptr_t)*(uint64_t*)(void*)(a+16),*(int32_t*)(void*)(a+24)); return 1; } if(req==0x4157000C){ efi_wm_resize(*(int32_t*)(void*)(a+0),*(int32_t*)(void*)(a+4),*(int32_t*)(void*)(a+8),*(uint32_t*)(void*)(a+12)); return 1; } if(req==0x4157000D){ efi_wm_title(*(int32_t*)(void*)(a+0),(const char*)(uintptr_t)*(uint64_t*)(void*)(a+8)); return 1; } if(req==0x4157000E){ efi_wm_min(*(int32_t*)(void*)(a+0),*(int32_t*)(void*)(a+4)); return 1; } if(req==0x4157000F){ amni_efi_input_push((uint16_t)*(int32_t*)(void*)(a+0),(uint16_t)*(int32_t*)(void*)(a+4),*(int32_t*)(void*)(a+8)); return 1; } if(req==0x41570010){ efi_wm_max(*(int32_t*)(void*)(a+0),*(int32_t*)(void*)(a+4)); return 1; } if(req==0x41570020){ efi_wm_snap(*(int32_t*)(void*)(a+0),*(int32_t*)(void*)(a+4)); return 1; } if(req==0x41570011){ uint32_t tv=0; uint64_t cr2=0; int r=amni_sub_cowfault_probe(&tv,&cr2); *(int32_t*)(void*)(a+0)=r; *(uint32_t*)(void*)(a+4)=tv; *(uint64_t*)(void*)(a+8)=cr2; return 1; } if(req==0x41570012){ uint32_t tv=0; int nh=0; int r=amni_sub_cowfaultn_probe(&tv,&nh); *(int32_t*)(void*)(a+0)=r; *(uint32_t*)(void*)(a+4)=tv; *(int32_t*)(void*)(a+8)=nh; return 1; } if(req==0x41570013){ uint32_t tv=0; int nh=0; int r=amni_sub_nodecow_probe(&tv,&nh); *(int32_t*)(void*)(a+0)=r; *(uint32_t*)(void*)(a+4)=tv; *(int32_t*)(void*)(a+8)=nh; return 1; } if(req==0x41570014){ uint32_t tv=0; int nh=0; int r=amni_sub_noderegions_probe(&tv,&nh); *(int32_t*)(void*)(a+0)=r; *(uint32_t*)(void*)(a+4)=tv; *(int32_t*)(void*)(a+8)=nh; return 1; } if(req==0x41570015){ uint64_t hex=(g_mm_hi>g_mm_lo)?(g_mm_hi-g_mm_lo):0; int32_t nr=(g_bm_img_size>0)+(g_bm_stack>0)+(hex>0)+(g_mm_guard>0); *(int32_t*)(void*)(a+0)=nr; *(int32_t*)(void*)(a+4)=(int32_t)g_bm_valid; *(uint64_t*)(void*)(a+8)=g_bm_img_base; *(uint64_t*)(void*)(a+16)=g_bm_img_size; *(uint64_t*)(void*)(a+24)=g_bm_stack; *(uint64_t*)(void*)(a+32)=g_bm_stack_size; *(uint64_t*)(void*)(a+40)=g_mm_lo; *(uint64_t*)(void*)(a+48)=hex; *(uint64_t*)(void*)(a+56)=g_mm_guard; return 1; } if(req==0x41570016){ uint32_t tv=0; int nh=0; int r=amni_sub_noderealcow_probe(&tv,&nh); *(int32_t*)(void*)(a+0)=r; *(uint32_t*)(void*)(a+4)=tv; *(int32_t*)(void*)(a+8)=nh; return 1; } if(req==0x41570017){ uint32_t tv=0; int nh=0; int r=amni_sub_livecow_probe(&tv,&nh); *(int32_t*)(void*)(a+0)=r; *(uint32_t*)(void*)(a+4)=tv; *(int32_t*)(void*)(a+8)=nh; return 1; } if(req==0x41570018){ uint32_t tv=0; int lf=0; int r=amni_sub_livecow2_probe(&tv,&lf); *(int32_t*)(void*)(a+0)=r; *(uint32_t*)(void*)(a+4)=tv; *(int32_t*)(void*)(a+8)=lf; return 1; } if(req==0x41570019){ uint32_t tv=0; int nh=0; int r=amni_sub_forkcowlazy_probe(&tv,&nh); *(int32_t*)(void*)(a+0)=r; *(uint32_t*)(void*)(a+4)=tv; *(int32_t*)(void*)(a+8)=nh; return 1; } if(req==0x4157001A){ uint32_t tv=0; int nh=0; int r=amni_sub_forkcowlazyn_probe(&tv,&nh); *(int32_t*)(void*)(a+0)=r; *(uint32_t*)(void*)(a+4)=tv; *(int32_t*)(void*)(a+8)=nh; return 1; } if(req==0x4157001B){ uint32_t tv=0; int nh=0; int r=amni_sub_noderealfork_probe(&tv,&nh); *(int32_t*)(void*)(a+0)=r; *(uint32_t*)(void*)(a+4)=tv; *(int32_t*)(void*)(a+8)=nh; return 1; } if(req==0x4157001C){ uint32_t tv=0; int nh=0; int r=amni_sub_forkcow4k_probe(&tv,&nh); *(int32_t*)(void*)(a+0)=r; *(uint32_t*)(void*)(a+4)=tv; *(int32_t*)(void*)(a+8)=nh; return 1; } if(req==0x4157001D){ uint32_t mp=0,rw=0; int r=amni_sub_fkcov_probe(&mp,&rw); *(int32_t*)(void*)(a+0)=r; *(uint32_t*)(void*)(a+4)=mp; *(uint32_t*)(void*)(a+8)=rw; return 1; } return 0; }

/* --- sys_write: eventfd/pipe/file fds; fd 1/2 -> terminal+serial --- */
static uint64_t efi_sys_write(int fd, const void* buf, uint64_t len) {
    if(g_trc){ trc("[w"); trcx((uint64_t)(uint32_t)fd); trc(","); trcx(len); trc("]"); }
    { extern int g_wine_test; if(g_wine_test && fd==2 && buf && len){ const char* p=(const char*)buf; for(uint64_t i=0;i<len;i++){ if(g_syscall_ctx&&g_syscall_ctx->term&&g_syscall_ctx->term_putc)g_syscall_ctx->term_putc(g_syscall_ctx->term,p[i]); else if(g_syscall_ctx&&g_syscall_ctx->ser_putc)g_syscall_ctx->ser_putc(p[i]); } return len; } }
    if (fd >= 1 && fd < EFI_NFD && g_files[fd].used && buf) {
        if (g_files[fd].kind == FK_NULL) { return len; }
        if (g_files[fd].kind == FK_EVENTFD) { if (len >= 8) { g_files[fd].evcount += *(const uint64_t*)buf; return 8; } return (uint64_t)-22; }
        if (g_files[fd].kind == FK_SOCKET) { if (g_syscall_ctx && g_syscall_ctx->tcp_send) { int s = g_syscall_ctx->tcp_send(g_files[fd].pipe_idx, (const uint8_t*)buf, (uint32_t)len); return s < 0 ? (uint64_t)-32 : (uint64_t)s; } return (uint64_t)-32; }
        if (g_files[fd].kind == FK_PIPE_W) { int pi = g_files[fd].pipe_idx; if (!pipe_live(pi,g_files[fd].pipe_gen)) return -9; uint64_t w=efi_pipe_wr(pi,(const uint8_t*)buf,len); return (w==0&&len)?(uint64_t)-11:w; }
        if (g_files[fd].kind == FK_UNIX) { int pi = g_files[fd].pipe_idx; if (!pipe_live(pi,g_files[fd].pipe_gen)) { extern int g_wine_test; static int pgw2=0; if(g_wine_test&&pgw2++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[PIPE-STALE-WR2 fd="; for(int z=0;m[z];z++)pc(m[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)fd>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); } return -9; } uint64_t w=efi_pipe_wr(pi,(const uint8_t*)buf,len); { extern int g_wine_test; static int wt=0; if(g_wine_test&&wt++<60&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[UXW fd="; for(int z=0;m[z];z++)pc(m[z]); pc((char)('0'+(fd/10))); pc((char)('0'+(fd%10))); const char* p2=" pi="; for(int z=0;p2[z];z++)pc(p2[z]); pc((char)('0'+(pi/10))); pc((char)('0'+(pi%10))); const char* l2=" len="; for(int z=0;l2[z];z++)pc(l2[z]); for(int z=16;z>=0;z-=4){int dd=(int)((len>>z)&0xf);pc((char)(dd<10?'0'+dd:'a'+dd-10));} const char* w2=" w="; for(int z=0;w2[z];z++)pc(w2[z]); for(int z=16;z>=0;z-=4){int dd=(int)((w>>z)&0xf);pc((char)(dd<10?'0'+dd:'a'+dd-10));} pc(']'); } } return (w==0&&len)?(uint64_t)-11:w; } /* round 226: return -EAGAIN (not 0) when a FK_UNIX pipe is full, REGARDLESS of blocking flag -- a blocking write to a full pipe must BLOCK (the dispatch layer pumps+retries on -11, like the read path), NOT report a spurious 0-byte "partial write" that wine treats as a fatal protocol error. */
        if (g_files[fd].writing) {
            uint64_t room = g_files[fd].cap - g_files[fd].size, n = len < room ? len : room;
            if (n) memcpy(g_files[fd].data + g_files[fd].size, buf, n);
            g_files[fd].size += n; return n;
        }
    }
    if (!g_syscall_ctx || !buf || len == 0) return 0;
    if (fd != 1 && fd != 2){ if(fd>=0&&fd<EFI_NFD&&!g_files[fd].used){ int found=-1; int want_tid=0; { extern int amni_linux_cur_tid(void); want_tid=amni_linux_cur_tid(); } for(int pass=0;pass<3&&found<0;pass++){ for(int gi=0;gi<FDTAB_NCTX;gi++){ if(!g_fdsave_valid[gi]||gi==g_cur_fdgrp)continue; if(pass==0&&(want_tid<=1||g_fdgrp_idx[gi]!=want_tid))continue; if(pass==1&&gi==0)continue; efi_file_t* e=&g_fdsave[gi][fd]; if(e->used&&e->kind==FK_UNIX){ found=gi; break; } } } if(found>=0){ amni_efi_fdtab_save(g_cur_fdgrp); amni_efi_fdtab_load(found); g_cur_fdgrp=found; { extern int g_wine_test; static int wr=0; if(g_wine_test&&wr++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[WR-FDGRP-RECOVER fd="; for(int z=0;m[z];z++)pc(m[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)fd>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m2=" g="; for(int z=0;m2[z];z++)pc(m2[z]); pc((char)('0'+(found/10))); pc((char)('0'+(found%10))); pc(']'); } } return efi_sys_write(fd,buf,len); } } { extern int g_wine_test; static int wz=0; if(g_wine_test&&wz++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[WR0-FALL fd="; for(int z=0;m[z];z++)pc(m[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)fd>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m2=" used="; for(int z=0;m2[z];z++)pc(m2[z]); pc((char)('0'+((fd>=0&&fd<EFI_NFD&&g_files[fd].used)?1:0))); const char* m3=" kind="; for(int z=0;m3[z];z++)pc(m3[z]); if(fd>=0&&fd<EFI_NFD){int k=g_files[fd].kind; pc((char)('0'+((k/10)%10))); pc((char)('0'+(k%10)));} const char* m4=" grp="; for(int z=0;m4[z];z++)pc(m4[z]); pc((char)('0'+(g_cur_fdgrp/10))); pc((char)('0'+(g_cur_fdgrp%10))); pc(']'); } } return (int64_t)-9; }
    const char* p = (const char*)buf;
    for (uint64_t i = 0; i < len; i++) {
        if (g_syscall_ctx->term && g_syscall_ctx->term_putc) {
            g_syscall_ctx->term_putc(g_syscall_ctx->term, p[i]);
        } else if (g_syscall_ctx->ser_putc) {
            g_syscall_ctx->ser_putc(p[i]);
        }
    }
    return len;
}

void amni_efi_setcwd(const char* path) { /* track cwd so wineserver's chdir + stat(".") work */
    if (!path || !path[0]) return;
    char tmp[256]; int ti = 0;
    if (path[0] == '/') { for (int i = 0; path[i] && ti < 254; i++) tmp[ti++] = path[i]; }
    else { for (int i = 0; g_cwd[i] && ti < 254; i++) tmp[ti++] = g_cwd[i]; if (ti == 0 || tmp[ti-1] != '/') { if (ti < 254) tmp[ti++] = '/'; } const char* rp = path; while (rp[0]=='.' && rp[1]=='/') rp += 2; if (rp[0]=='.' && rp[1]==0) rp++; for (int i = 0; rp[i] && ti < 254; i++) tmp[ti++] = rp[i]; }
    while (ti > 1 && tmp[ti-1] == '/') ti--; tmp[ti] = 0;
    for (int i = 0; i <= ti; i++) g_cwd[i] = tmp[i];
}
static int efi_path_wide(const char* path, efi_char16_t* wp) {
    char abs[260]; int ai = 0;
    if (path[0] == '/') { for (int i = 0; path[i] && ai < 258; i++) abs[ai++] = path[i]; }
    else { for (int i = 0; g_cwd[i] && ai < 258; i++) abs[ai++] = g_cwd[i]; if (ai == 0 || abs[ai-1] != '/') { if (ai < 258) abs[ai++] = '/'; } const char* rp = path; while (rp[0]=='.' && rp[1]=='/') rp += 2; if (rp[0]=='.' && rp[1]==0) rp++; for (int i = 0; rp[i] && ai < 258; i++) abs[ai++] = rp[i]; }
    while (ai > 1 && abs[ai-1] == '/') ai--; abs[ai] = 0;
    char nrm[260]; int ni = 0; /* collapse . and .. components (wine uses /usr/bin/../share/wine/nls/...) */
    for (int i = 0; abs[i]; ) { if (abs[i]=='/') { if (abs[i+1]=='/') { i++; continue; } if (abs[i+1]=='.' && (abs[i+2]=='/'||abs[i+2]==0)) { i+=2; continue; } if (abs[i+1]=='.' && abs[i+2]=='.' && (abs[i+3]=='/'||abs[i+3]==0)) { i+=3; while (ni>0 && nrm[ni-1]!='/') ni--; if (ni>0) ni--; continue; } if (ni<258) nrm[ni++]='/'; i++; } else { if (ni<258) nrm[ni++]=abs[i]; i++; } }
    if (ni==0) nrm[ni++]='/'; nrm[ni]=0;
    const char* p = nrm; while (*p == '/') p++;
    const efi_char16_t pfx[] = {'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
    int wi = 0; for (int i = 0; pfx[i] && wi < 108; i++) wp[wi++] = pfx[i];
    int suf = 0;
    for (int i = 0; p[i] && wi < 126; i++) { wp[wi++] = (efi_char16_t)(p[i]=='/'?'\\':(unsigned char)p[i]); suf = 1; }
    if (!suf && wi > 0 && wp[wi - 1] == '\\') wi--;
    wp[wi] = 0; return wi;
}
static uint64_t efi_path_ino(const efi_char16_t* wp) { /* deterministic inode per path (FNV) so stat(path)==stat(".") for the same dir */
    uint64_t h = 1469598103934665603ull;
    for (int i = 0; wp[i] && i < 128; i++) { h ^= (uint64_t)(unsigned int)(wp[i] & 0xFFFF); h *= 1099511628211ull; }
    h &= 0x7fffffffull; return h ? h : 1ull;
}
static struct{efi_char16_t wp[128];uint8_t* data;uint64_t size;int used;}g_fsc[16];
static uint64_t amni_bs_ap(int ty,int mt,uint64_t pg,efi_physical_address_t* out);
static uint64_t amni_bs_fp(efi_physical_address_t addr, uint64_t pg);
static int fsc_find(const efi_char16_t* wp){for(int i=0;i<16;i++){if(!g_fsc[i].used)continue;int e=1;for(int j=0;j<128;j++){if(g_fsc[i].wp[j]!=wp[j]){e=0;break;}if(!wp[j])break;}if(e)return i;}return -1;}
uint64_t amni_fs_precache(amni_efi_file_ctx_t* ctx,const char* unixpath){if(!ctx)return 0;efi_char16_t wp[128];efi_path_wide(unixpath,wp);int ex=fsc_find(wp);if(ex>=0)return g_fsc[ex].size;uint8_t* d=0;uint64_t s=0;int ok=0;for(int r=0;r<64&&!ok;r++)ok=amni_efi_file_read(ctx,wp,&d,&s);if(!ok)return 0;int i;for(i=0;i<16;i++)if(!g_fsc[i].used)break;if(i==16)return 0;for(int j=0;j<128;j++)g_fsc[i].wp[j]=wp[j];g_fsc[i].data=d;g_fsc[i].size=s;g_fsc[i].used=1;fref_add(d);return s;}
static uint64_t g_warena_base=0,g_warena_top=0,g_warena_end=0;
uint64_t amni_wine_arena_reserve(amni_efi_file_ctx_t* ctx,uint64_t mb){if(!ctx||!ctx->bs||g_warena_base)return g_warena_end-g_warena_base;uint64_t pg=mb*256ull;efi_physical_address_t bp=0x7FFE0000ull;if(amni_bs_ap(1,EfiLoaderData,pg,&bp)==EFI_SUCCESS&&bp&&bp<0x7FFE0000ull){g_warena_base=bp;g_warena_top=bp;g_warena_end=bp+pg*4096ull;return pg*4096ull;}return 0;}
static int64_t efi_sys_open(const char* path, int flags, int mode) {
    (void)mode;
    if (!g_syscall_ctx || !path) return -2;
    if(g_trc&&g_syscall_ctx->ser_putc){ const char* m="[OPEN:"; while(*m)g_syscall_ctx->ser_putc(*m++); for(int i=0;path[i]&&i<40;i++)g_syscall_ctx->ser_putc(path[i]); g_syscall_ctx->ser_putc(']'); }
    if (seqz(path,"/dev/null")||seqz(path,"/dev/zero")||seqz(path,"/dev/full")||seqz(path,"/dev/tty")||seqz(path,"/dev/console")||seqz(path,"/dev/ptmx")) { int fd=efi_fd_alloc(); if(fd<0)return fd; g_files[fd].kind=FK_NULL; g_files[fd].size=0; g_files[fd].pos=0; if(g_trc){ trc("[FKNULL="); trcx((uint64_t)(uint32_t)fd); trc("]"); } return fd; }
    if (g_syscall_ctx->self_exe_data) { const char* a="/proc/self/exe"; const char* b=g_syscall_ctx->self_exe_path; int i=0; while(a[i]&&path[i]==a[i])i++; int m=(!a[i]&&!path[i]); if(!m&&b){ i=0; while(b[i]&&path[i]==b[i])i++; m=(!b[i]&&!path[i]); } if(m){ int fd=efi_fd_alloc(); if(fd<0)return fd; g_files[fd].kind=FK_FILE; g_files[fd].data=g_syscall_ctx->self_exe_data; g_files[fd].size=g_syscall_ctx->self_exe_size; g_files[fd].pos=0; g_files[fd].mmaped=0; g_files[fd].writing=0; g_files[fd].cap=0; return fd; } }
    if (seqz(path,"/sys/fs/cgroup/memory/memory.limit_in_bytes")||seqz(path,"/sys/fs/cgroup/memory/memory.soft_limit_in_bytes")||seqz(path,"/sys/fs/cgroup/memory.max")) { uint8_t* b=(uint8_t*)efi_sys_mmap(0,4096,0,0); if(b&&(uint64_t)(uintptr_t)b<(uint64_t)-4095){ const char* v="2147483648\n"; uint64_t n=0; while(v[n]){b[n]=(uint8_t)v[n];n++;} int fd=efi_fd_alloc(); if(fd>=0){ g_files[fd].kind=FK_FILE; g_files[fd].mmaped=1; g_files[fd].data=b; g_files[fd].size=n; g_files[fd].pos=0; g_files[fd].cap=4096; return fd; } } }
    if (seqz(path,"/proc/self/statm")) { uint8_t* b=(uint8_t*)efi_sys_mmap(0,4096,0,0); if(b&&(uint64_t)(uintptr_t)b<(uint64_t)-4095){ const char* v="131072 16384 4096 8192 0 32768 0\n"; uint64_t n=0; while(v[n]){b[n]=(uint8_t)v[n];n++;} int fd=efi_fd_alloc(); if(fd>=0){ g_files[fd].kind=FK_FILE; g_files[fd].mmaped=1; g_files[fd].data=b; g_files[fd].size=n; g_files[fd].pos=0; g_files[fd].cap=4096; return fd; } } } if(seqz(path,"/sys/devices/system/cpu/online")||seqz(path,"/sys/devices/system/cpu/possible")||seqz(path,"/sys/devices/system/cpu/present")||seqz(path,"/sys/devices/system/cpu/cpu0/online")){ uint8_t* b=(uint8_t*)efi_sys_mmap(0,4096,0,0); if(b&&(uint64_t)(uintptr_t)b<(uint64_t)-4095){ const char* v="0\n"; uint64_t n=0; while(v[n]){b[n]=(uint8_t)v[n];n++;} int fd=efi_fd_alloc(); if(fd>=0){ g_files[fd].kind=FK_FILE; g_files[fd].mmaped=1; g_files[fd].data=b; g_files[fd].size=n; g_files[fd].pos=0; g_files[fd].cap=4096; if(g_syscall_ctx&&g_syscall_ctx->ser_putc){static int sc=0;if(sc++<20){const char* m="[R301-CPU path]";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);}} return fd; } } } if(seqz(path,"/proc/cpuinfo")){ uint8_t* b=(uint8_t*)efi_sys_mmap(0,4096,0,0); if(b&&(uint64_t)(uintptr_t)b<(uint64_t)-4095){ const char* v="processor\t: 0\nvendor_id\t: GenuineIntel\ncpu family\t: 6\nmodel\t\t: 60\nmodel name\t: Amni-Core\nstepping\t: 1\ncpu MHz\t\t: 2000.000\ncache size\t: 8192 KB\nphysical id\t: 0\nsiblings\t: 1\ncore id\t\t: 0\ncpu cores\t: 1\n\n"; uint64_t n=0; while(v[n]){b[n]=(uint8_t)v[n];n++;} int fd=efi_fd_alloc(); if(fd>=0){ g_files[fd].kind=FK_FILE; g_files[fd].mmaped=1; g_files[fd].data=b; g_files[fd].size=n; g_files[fd].pos=0; g_files[fd].cap=4096; return fd; } } }
    if (path[0]=='a'&&path[1]=='m'&&path[2]=='n'&&path[3]=='i'&&path[4]==':'&&path[5]=='/'&&path[6]=='/') {
        if (!g_syscall_ctx->tcp_fetch) return -2;
        const char* p = path + 7; char host[80]; int hl=0; uint8_t ip[4] = {0,0,0,0}; int oct = 0, val = 0, isname = 0;
        while (*p && *p!=':' && *p!='/') { if(hl<79)host[hl++]=*p; if (*p=='.') { if(oct<3) ip[oct++]=(uint8_t)val; val=0; } else if(*p>='0'&&*p<='9') val=val*10+(*p-'0'); else isname=1; p++; } host[hl]=0; ip[oct]=(uint8_t)val;
        uint16_t port = 80; if (*p==':') { p++; port=0; while(*p>='0'&&*p<='9'){ port=(uint16_t)(port*10+(*p-'0')); p++; } }
        if (isname) { if(!g_syscall_ctx->dns_resolve) return -2; if(g_syscall_ctx->dns_resolve(host, ip)!=0) return -113; }
        char rpath[160]; int rpl=0; if (*p=='/') { while (*p && *p!='#' && rpl<159) rpath[rpl++]=*p++; } if (!rpl) rpath[rpl++]='/'; rpath[rpl]=0;
        const char* body = 0; int bodylen = 0; if (*p=='#') { body=p+1; while (body[bodylen]) bodylen++; }
        char req[640]; int rl=0; const char* gg=body?"POST ":"GET "; while(*gg) req[rl++]=*gg++;
        for (int i=0; rpath[i] && rl<300; i++) req[rl++]=rpath[i];
        const char* h1=" HTTP/1.0\r\nHost: "; while(*h1) req[rl++]=*h1++;
        for (int i=0; host[i] && rl<360; i++) req[rl++]=host[i];
        if (body) { const char* ct="\r\nContent-Type: application/json\r\nContent-Length: "; while(*ct) req[rl++]=*ct++; char nb[12]; int ni=0, v=bodylen; if(!v)nb[ni++]='0'; else{char tb[12];int ti=0;while(v){tb[ti++]=(char)('0'+v%10);v/=10;}while(ti)nb[ni++]=tb[--ti];} for(int i=0;i<ni;i++)req[rl++]=nb[i]; }
        const char* h2="\r\nConnection: close\r\n\r\n"; while(*h2) req[rl++]=*h2++;
        if (body) for (int i=0; i<bodylen && rl<620; i++) req[rl++]=body[i];
        uint8_t* buf = (uint8_t*)efi_sys_mmap(0, EFI_WCAP, 0, 0); if (!buf) return -12;
        int got = g_syscall_ctx->tcp_fetch(ip, port, (const uint8_t*)req, (uint32_t)rl, buf, EFI_WCAP);
        if (got < 0) { if (g_syscall_ctx->bs) amni_bs_fp((efi_physical_address_t)buf, EFI_WCAP/4096); return got==-2 ? -113 : got==-3 ? -111 : -101; }
        int fd = efi_fd_alloc(); if (fd < 0) { if (g_syscall_ctx->bs) amni_bs_fp((efi_physical_address_t)buf, EFI_WCAP/4096); return fd; }
        g_files[fd].kind=FK_FILE; g_files[fd].mmaped=1; g_files[fd].data=buf; g_files[fd].size=(uint64_t)got; g_files[fd].pos=0; g_files[fd].cap=EFI_WCAP;
        return fd;
    }
    if (path[0]=='a'&&path[1]=='m'&&path[2]=='n'&&path[3]=='i'&&path[4]=='s'&&((path[5]==':'&&path[6]=='/'&&path[7]=='/')||(path[5]=='v'&&path[6]==':'&&path[7]=='/'&&path[8]=='/'))) {
        if (!g_syscall_ctx->https_req) return -2;
        int require_trust = path[5]=='v'; const char* p = path + (require_trust?9:8); char host[80]; int hl=0; uint8_t ip[4]={0,0,0,0}; int oct=0, val=0, isname=0;
        while (*p && *p!=':' && *p!='/' && *p!='#') { if(hl<79)host[hl++]=*p; if(*p=='.'){ if(oct<3)ip[oct++]=(uint8_t)val; val=0; } else if(*p>='0'&&*p<='9') val=val*10+(*p-'0'); else isname=1; p++; } host[hl]=0; ip[oct]=(uint8_t)val;
        uint16_t port = 443; if (*p==':') { p++; port=0; while(*p>='0'&&*p<='9'){ port=(uint16_t)(port*10+(*p-'0')); p++; } }
        if (isname) { if(!g_syscall_ctx->dns_resolve) return -2; if(g_syscall_ctx->dns_resolve(host, ip)!=0) return -113; }
        char rpath[160]; int rpl=0; if (*p=='/') { while (*p && *p!='#' && rpl<159) rpath[rpl++]=*p++; } if (!rpl) rpath[rpl++]='/'; rpath[rpl]=0;
        const char* method = "GET"; const char* body = 0; uint32_t bodylen = 0; static char hdrbuf[512]; hdrbuf[0]=0;
        if (*p=='#') { method="POST"; const char* after=p+1; int sep=-1;
            for (int i=0; after[i]; i++) { if(after[i]=='\r'&&after[i+1]=='\n'&&after[i+2]=='\r'&&after[i+3]=='\n'){ sep=i; break; } }
            if (sep>=0) { int hl=sep<511?sep:511; for(int i=0;i<hl;i++)hdrbuf[i]=after[i]; hdrbuf[hl]=0; body=after+sep+4; }
            else body=after;
            while (body[bodylen]) bodylen++; }
        uint8_t* buf = (uint8_t*)efi_sys_mmap(0, EFI_WCAP, 0, 0); if (!buf) return -12;
        int got = g_syscall_ctx->https_req(ip, port, host, rpath, method, (const uint8_t*)body, bodylen, hdrbuf, require_trust, buf, EFI_WCAP);
        if (got < 0) { if (g_syscall_ctx->bs) amni_bs_fp((efi_physical_address_t)buf, EFI_WCAP/4096); return got==-2 ? -113 : got==-3 ? -111 : got==-5 ? -71 : -101; }
        int fd = efi_fd_alloc(); if (fd < 0) { if (g_syscall_ctx->bs) amni_bs_fp((efi_physical_address_t)buf, EFI_WCAP/4096); return fd; }
        g_files[fd].kind=FK_FILE; g_files[fd].mmaped=1; g_files[fd].data=buf; g_files[fd].size=(uint64_t)got; g_files[fd].pos=0; g_files[fd].cap=EFI_WCAP;
        return fd;
    }
    { const char* d=path; while(*d=='/'||*d=='.')d++; if(d[0]=='d'&&d[1]=='e'&&d[2]=='v'&&d[3]=='/'){ const char* r=d+4; int isr=(r[0]=='u'&&r[1]=='r'&&r[2]=='a'&&r[3]=='n'&&r[4]=='d'&&r[5]=='o'&&r[6]=='m'&&r[7]==0)||(r[0]=='r'&&r[1]=='a'&&r[2]=='n'&&r[3]=='d'&&r[4]=='o'&&r[5]=='m'&&r[6]==0); if(isr){ int rfd=efi_fd_alloc(); if(rfd<0)return rfd; g_files[rfd].kind=FK_RANDOM; g_files[rfd].size=0; g_files[rfd].pos=0; return rfd; } if(r[0]=='f'&&r[1]=='b'&&r[2]=='0'&&r[3]==0&&g_fb_base){ int ffd=efi_fd_alloc(); if(ffd<0)return ffd; g_files[ffd].kind=FK_FBDEV; g_files[ffd].data=g_fb_base; g_files[ffd].size=(uint64_t)g_fb_stride*4u*g_fb_h; g_files[ffd].pos=0; return ffd; } if(r[0]=='i'&&r[1]=='n'&&r[2]=='p'&&r[3]=='u'&&r[4]=='t'&&r[5]=='/'&&r[6]=='e'&&r[7]=='v'&&r[8]=='e'&&r[9]=='n'&&r[10]=='t'&&r[11]=='0'&&r[12]==0){ int efd=efi_fd_alloc(); if(efd<0)return efd; g_files[efd].kind=FK_INPUT; g_files[efd].pos=0; amni_efi_input_push(1,30,1); amni_efi_input_push(0,0,0); return efd; } } }
    if (!g_syscall_ctx->files) return -2;
    trc("[open "); trc(path);
    efi_char16_t wp[128]; efi_path_wide(path, wp);
    int writing = (flags & 3) || (flags & 0x40);
    if(!writing){int ci=fsc_find(wp);if(ci>=0){int cfd=efi_fd_alloc();if(cfd>=0){g_files[cfd].kind=FK_FILE;g_files[cfd].mmaped=0;g_files[cfd].data=g_fsc[ci].data;g_files[cfd].size=g_fsc[ci].size;g_files[cfd].cap=0;g_files[cfd].cloexec=(flags&0x80000)?1:0;g_files[cfd].evcount=efi_path_ino(wp);fref_add(g_fsc[ci].data);trc(" ->fscache]\n");return cfd;}}}
    int fd = -1; for (int i = 3; i < EFI_NFD; i++) if (!g_files[i].used) { fd = i; break; }
    if (fd < 0) return -24;
    g_files[fd].cloexec = (flags & 0x80000) ? 1 : 0; /* O_CLOEXEC -> close on execve */
    if (writing) {
        uint8_t* buf = (uint8_t*)efi_sys_mmap(0, EFI_WCAP, 0, 0);
        if (!buf) return -12;
        g_files[fd].used = 1; g_files[fd].writing = 1; g_files[fd].isdir = 0; g_files[fd].kind = FK_FILE; g_files[fd].pipe_idx = -1; g_files[fd].data = buf; g_files[fd].size = 0; g_files[fd].pos = 0; g_files[fd].cap = EFI_WCAP;
        for (int i = 0; i < 128; i++) g_files[fd].wpath[i] = wp[i];
        return fd;
    }
    uint8_t* data = 0; uint64_t size = 0;
    if (amni_efi_file_read(g_syscall_ctx->files, wp, &data, &size)) {
        g_files[fd].used = 1; g_files[fd].writing = 0; g_files[fd].isdir = 0; g_files[fd].kind = FK_FILE; g_files[fd].pipe_idx = -1; g_files[fd].data = data; g_files[fd].size = size; g_files[fd].pos = 0; g_files[fd].cap = 0; g_files[fd].evcount = efi_path_ino(wp); fref_add(data);
        trc(" ->fd "); trcx((uint64_t)fd); trc(" sz "); trcx(size); trc("]\n");
        return fd;
    }
    trc(" ->ENOENT]\n");
    amni_efi_dir_entry_t ents[32];
    int ne = amni_efi_file_list(g_syscall_ctx->files, wp, ents, 32);
    if (ne < 0) return -2;
    uint8_t* db = (uint8_t*)efi_sys_mmap(0, EFI_WCAP, 0, 0);
    if (!db) return -12;
    uint64_t off = 0;
    for (int e = 0; e < ne; e++) {
        char nm[80]; int nl = 0;
        for (nl = 0; nl < 64 && ents[e].name[nl]; nl++) nm[nl] = (char)(ents[e].name[nl] & 0xFF);
        uint16_t reclen = (uint16_t)((19 + nl + 1 + 7) & ~7);
        if (off + reclen > EFI_WCAP) break;
        uint8_t* d = db + off;
        *(uint64_t*)(void*)(d + 0) = (uint64_t)(e + 1);
        *(int64_t*)(void*)(d + 8) = (int64_t)(off + reclen);
        *(uint16_t*)(void*)(d + 16) = reclen;
        d[18] = ents[e].is_dir ? 4 : 8;
        for (int k = 0; k < nl; k++) d[19 + k] = (uint8_t)nm[k];
        for (uint64_t k = 19 + (uint64_t)nl; k < reclen; k++) d[k] = 0;
        off += reclen;
    }
    g_files[fd].used = 1; g_files[fd].writing = 0; g_files[fd].isdir = 1; g_files[fd].kind = FK_FILE; g_files[fd].pipe_idx = -1; g_files[fd].data = db; g_files[fd].size = off; g_files[fd].pos = 0; g_files[fd].cap = EFI_WCAP; g_files[fd].evcount = efi_path_ino(wp);
    return fd;
}

static int64_t efi_sys_close(int fd) {
    if(g_trc){ trc("[cl"); trcx((uint64_t)(uint32_t)fd); trc("]"); }
    { extern int g_wine_test; static int clc=0; if(g_wine_test&&clc++<60&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="\n[CLOSE fd="; for(int z=0;m[z];z++)pc(m[z]); for(int sh=28;sh>=0;sh-=4){int dd=(int)(((uint32_t)fd>>sh)&0xf);pc((char)(dd<10?'0'+dd:'a'+dd-10));} const char* k=" kind="; for(int z=0;k[z];z++)pc(k[z]); if(fd>=3&&fd<EFI_NFD&&g_files[fd].used){int kd=g_files[fd].kind; pc((char)('0'+(kd/10))); pc((char)('0'+(kd%10)));} else { pc('-'); pc('1'); } pc(']'); } } /* round 251: unconditional close() trace (capped, g_wine_test-gated) -- rounds 249/250 ruled out fork-wipe, fdgrp exhaustion, and mfs name-collision as the cause of the unix_fd==-1 wall with zero forks involved; this directly tests whether something explicitly closes the USD mapping's own fd before the later failing request, by giving every close() a timestamp-equivalent (capture line order) relative to the existing RWW/RWR/STR fd-numbered traces. */
    if (fd >= 0 && fd < 3) { g_stdio_closed |= (1<<fd); if (g_files[fd].used) g_files[fd].used = 0; return 0; }
    if (fd >= 3 && fd < EFI_NFD && g_files[fd].used) {
        if (g_files[fd].kind == FK_PIPE_R || g_files[fd].kind == FK_PIPE_W) {
            int pi = g_files[fd].pipe_idx;
            if (pi >= 0 && pi < EFI_NPIPE && g_pipes[pi].used && --g_pipes[pi].refs <= 0) { g_pipes[pi].used = 0; g_pipes[pi].shutwr = 0; g_pipes[pi].gen++; }
        } else if (g_files[fd].kind == FK_UNIX) {
            xsrv_close_fd(fd);
            int pw = g_files[fd].pipe_idx, pr = (int)g_files[fd].evcount;
            if (pw >= 0 && pw < EFI_NPIPE && g_pipes[pw].used && --g_pipes[pw].refs <= 0) { g_pipes[pw].used = 0; g_pipes[pw].shutwr = 0; g_pipes[pw].gen++; }
            if (pr >= 0 && pr < EFI_NPIPE && g_pipes[pr].used && --g_pipes[pr].refs <= 0) { g_pipes[pr].used = 0; g_pipes[pr].shutwr = 0; g_pipes[pr].gen++; }
        } else if (g_files[fd].kind == FK_MEMFD) {
        } else if (g_files[fd].kind == FK_FBDEV) {
        } else if (g_files[fd].kind == FK_INPUT) {
        } else if (g_files[fd].kind == FK_EPOLL) {
            int ep = g_files[fd].pipe_idx; if (ep >= 0 && ep < EFI_NEP) g_epolls[ep].used = 0;
        } else if (g_files[fd].kind == FK_SOCKET) {
            if (g_syscall_ctx && g_syscall_ctx->tcp_sclose) g_syscall_ctx->tcp_sclose(g_files[fd].pipe_idx);
        } else if (g_files[fd].kind == FK_UDP) {
            if (g_syscall_ctx && g_syscall_ctx->udp_close) g_syscall_ctx->udp_close(g_files[fd].pipe_idx);
        } else if (g_files[fd].kind == FK_EVENTFD) {
            /* no backing buffer */
        } else if (g_files[fd].mmaped) {
            if (g_syscall_ctx && g_syscall_ctx->bs && g_files[fd].data) amni_bs_fp((efi_physical_address_t)g_files[fd].data, (g_files[fd].cap + 4095) / 4096);
        } else if (g_files[fd].writing || g_files[fd].isdir) {
            if (g_files[fd].writing && g_syscall_ctx && g_syscall_ctx->files && g_files[fd].data) amni_efi_file_write(g_syscall_ctx->files, g_files[fd].wpath, g_files[fd].data, g_files[fd].size);
            if (g_syscall_ctx && g_syscall_ctx->bs && g_files[fd].data) amni_bs_fp((efi_physical_address_t)g_files[fd].data, (g_files[fd].cap + 4095) / 4096);
        } else if (g_syscall_ctx && g_syscall_ctx->files && g_files[fd].data && g_files[fd].data != g_syscall_ctx->self_exe_data && fref_dec(g_files[fd].data) == 0) {
            amni_efi_file_free(g_syscall_ctx->files, g_files[fd].data);
        }
        g_files[fd].used = 0; g_files[fd].writing = 0; g_files[fd].isdir = 0; g_files[fd].kind = FK_FILE; g_files[fd].mmaped = 0; g_files[fd].evcount = 0; g_files[fd].pipe_idx = -1; g_files[fd].data = 0; g_files[fd].size = 0; g_files[fd].pos = 0; g_files[fd].cap = 0;
    }
    return 0;
}
void amni_efi_fdtab_save(int ctx){ if(ctx<0||ctx>=FDTAB_NCTX)return; for(int i=0;i<EFI_NFD;i++)g_fdsave[ctx][i]=g_files[i]; g_fdsave_valid[ctx]=1; }
void amni_efi_fdtab_load(int ctx){ if(ctx<0||ctx>=FDTAB_NCTX||!g_fdsave_valid[ctx])return; for(int i=0;i<EFI_NFD;i++)g_files[i]=g_fdsave[ctx][i]; }
static int amni_efi_accept_ensure_lgrp(int s){ if(s<0||s>=EFI_NUNIX||!g_unixln[s].used)return s; int want=g_unixln[s].lgrp; if(want<0||want>=FDTAB_NCTX||want==g_cur_fdgrp||!g_fdsave_valid[want])return s; amni_efi_fdtab_save(g_cur_fdgrp); amni_efi_fdtab_load(want); g_cur_fdgrp=want; { extern int g_wine_test; static int af=0; if(g_wine_test&&af++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[ACCEPT-FORCE-GRP to="; for(int z=0;m[z];z++)pc(m[z]); pc((char)('0'+(want/10))); pc((char)('0'+(want%10))); pc(']'); } } int ns=-1; for(int i=0;i<EFI_NUNIX;i++)if(g_unixln[i].used&&g_unixln[i].listening&&g_unixln[i].lgrp==want&&g_unixln[i].qn>0){ ns=i; break; } if(ns<0){ for(int i=0;i<EFI_NUNIX;i++)if(g_unixln[i].used&&g_unixln[i].lgrp==want){ ns=i; break; } } return ns>=0?ns:s; }

int amni_efi_find_sockpair_fd(void){ for(int i=3;i<EFI_NFD;i++){ if(g_files[i].used&&g_files[i].kind==FK_UNIX&&g_files[i].ux_role==1){ int pr=(int)g_files[i].evcount; if(g_files[i].pipe_idx>=0&&pr>=0&&g_files[i].pipe_idx!=pr)return i; } } for(int g=0;g<FDTAB_NCTX;g++){ if(!g_fdsave_valid[g])continue; for(int i=3;i<EFI_NFD;i++){ efi_file_t* e=&g_fdsave[g][i]; if(e->used&&e->kind==FK_UNIX&&e->ux_role==1){ int pr=(int)e->evcount; if(e->pipe_idx>=0&&pr>=0&&e->pipe_idx!=pr)return i; } } } return -1; }
void amni_efi_fdtab_fork(int child){ if(child<0||child>=FDTAB_NCTX)return; for(int i=0;i<EFI_NFD;i++){ efi_file_t e=g_files[i]; if(e.used){ int k=e.kind; /* round 260b: do NOT copy connected AF_UNIX (both pipe ends assigned) into child fd groups. wineserver is CLONE_VM+new fdgrp forked from wine64 after connect -- copying the client end into wineserver left PEER dual-ends and partial recvmsg 4. Listening sockets (pipe_idx/evcount unset) still copy. */ if(k==FK_UNIX){ int pr=(int)e.evcount; int connected=(e.pipe_idx>=0&&e.pipe_idx<EFI_NPIPE&&pr>=0&&pr<EFI_NPIPE&&e.pipe_idx!=pr); if(connected){ int pair=0; for(int j=0;j<EFI_NFD;j++){ if(j==i||!g_files[j].used||g_files[j].kind!=FK_UNIX)continue; if(g_files[j].pipe_idx==pr&&(int)g_files[j].evcount==e.pipe_idx){ pair=1; break; } } if(!pair&&e.ux_role==1)pair=1; if(pair){ (e.pipe_idx>=0&&e.pipe_idx<EFI_NPIPE)?(g_pipes[e.pipe_idx].refs++,0):0; (pr>=0&&pr<EFI_NPIPE)?(g_pipes[pr].refs++,0):0; { extern int g_wine_test; static int sp=0; if(g_wine_test&&sp++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[FORK-KEEP-PAIR fd="; for(int z=0;m[z];z++)pc(m[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)i>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc('r'); pc((char)('0'+(e.ux_role%10))); pc(']'); } } } else { for(unsigned z=0;z<sizeof(e);z++)((uint8_t*)&e)[z]=0; } } else { (e.pipe_idx>=0&&e.pipe_idx<EFI_NPIPE)?(g_pipes[e.pipe_idx].refs++,0):0; (pr>=0&&pr<EFI_NPIPE)?(g_pipes[pr].refs++,0):0; } } else (k==FK_PIPE_R||k==FK_PIPE_W)?((e.pipe_idx>=0&&e.pipe_idx<EFI_NPIPE)?(g_pipes[e.pipe_idx].refs++,0):0):(e.mmaped||e.writing||e.isdir||k==FK_SOCKET||k==FK_UDP||k==FK_EPOLL)?({for(unsigned z=0;z<sizeof(e);z++)((uint8_t*)&e)[z]=0;0;}):(k==FK_FILE&&e.data&&(!g_syscall_ctx||e.data!=g_syscall_ctx->self_exe_data))?(fref_add(e.data),0):0; } g_fdsave[child][i]=e; } g_fdsave_valid[child]=1; }
/* round 225: wire the (already-proven-in-linux32) per-process fd-table save/load/fork into the 64-bit path, keyed by CR3 at the single syscall-dispatch choke point. Round 224 confirmed the root defect: the 64-bit path shares one global g_files across all processes, so a forked wineserver closing its inherited epoll (fd 0x10) clobbers wine64's epoll. fdtab_fork already correctly CLEARS epoll/socket fds in the child (so it re-creates its own) while KEEPING unix-socket/pipe fds (so the wine protocol channel + SCM-passed fds stay valid). Lazy per-CR3 table creation: the first CR3 seen is fdgrp 0 (the live g_files); each new CR3 (a forked process) gets its own table forked from the parent's; threads (same CR3) share. Gated on the wine test only, so non-wine 64-bit programs are completely unaffected. */

static int fdgrp_find(uint64_t cr3){ for(int i=0;i<FDTAB_NCTX;i++)if(g_fdsave_valid[i]&&g_fdgrp_cr3[i]==cr3)return i; return -1; }
void amni_efi_fdtab_drop(int g){ if(g<=0||g>=FDTAB_NCTX)return; for(int f=0;f<EFI_NFD;f++){ efi_file_t* e=&g_fdsave[g][f]; if(e->used){ int k=e->kind; int pi=e->pipe_idx; int pr=(int)e->evcount; if((k==FK_PIPE_R||k==FK_PIPE_W||k==FK_UNIX)&&pi>=0&&pi<EFI_NPIPE&&g_pipes[pi].used&&g_pipes[pi].refs>0){ if(--g_pipes[pi].refs<=0){ g_pipes[pi].used=0; g_pipes[pi].shutwr=0; g_pipes[pi].gen++; } } if(k==FK_UNIX&&pr>=0&&pr<EFI_NPIPE&&g_pipes[pr].used&&g_pipes[pr].refs>0){ if(--g_pipes[pr].refs<=0){ g_pipes[pr].used=0; g_pipes[pr].shutwr=0; g_pipes[pr].gen++; } } } for(unsigned z=0;z<sizeof(efi_file_t);z++)((uint8_t*)e)[z]=0; } g_fdsave_valid[g]=0; g_fdgrp_cr3[g]=0; g_fdgrp_idx[g]=-999; }
void amni_efi_fdtab_release(uint64_t cr3,int tidx){ if(!cr3)return; if(tidx<0)tidx=0; for(int i=1;i<FDTAB_NCTX;i++){ if(g_fdsave_valid[i]&&g_fdgrp_cr3[i]==cr3&&g_fdgrp_idx[i]==tidx){ if(i==g_cur_fdgrp){ if(g_fdsave_valid[0]){ amni_efi_fdtab_save(i); amni_efi_fdtab_load(0); g_cur_fdgrp=0; } else return; } amni_efi_fdtab_drop(i); { extern int g_wine_test; static int fr=0; if(g_wine_test&&fr++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[FDGRP-RELEASE g="; for(int z=0;m[z];z++)pc(m[z]); pc((char)('0'+(i/10))); pc((char)('0'+(i%10))); const char* m2=" tidx="; for(int z=0;m2[z];z++)pc(m2[z]); pc((char)('0'+((tidx/10)%10))); pc((char)('0'+(tidx%10))); pc(']'); } } return; } } }
int amni_efi_fdtab_cur(void){ return g_cur_fdgrp; }
void amni_efi_fdtab_restore(int g){ if(g<0||g>=FDTAB_NCTX||!g_fdsave_valid[g]||g==g_cur_fdgrp)return; amni_efi_fdtab_save(g_cur_fdgrp); amni_efi_fdtab_load(g); g_cur_fdgrp=g; }
void amni_efi_fdtab_switch(uint64_t cr3,int tidx){ if(!cr3)return; if(tidx<0)tidx=0; if(g_fdgrp_cr3[0]==0){ g_fdgrp_cr3[0]=cr3; g_fdgrp_idx[0]=1; g_fdsave_valid[0]=1; amni_efi_fdtab_save(0); g_cur_fdgrp=0; if(tidx==0||tidx==1)return; } int g=-1; if(tidx>1){ for(int i=0;i<FDTAB_NCTX;i++)if(g_fdsave_valid[i]&&g_fdgrp_idx[i]==tidx){ g=i; if(g_fdgrp_cr3[i]!=cr3&&cr3)g_fdgrp_cr3[i]=cr3; { extern int g_wine_test; static int tm=0; if(g_wine_test&&tm++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[FDGRP-TID-MATCH g="; for(int z=0;m[z];z++)pc(m[z]); pc((char)('0'+(g/10))); pc((char)('0'+(g%10))); const char* m2=" tid="; for(int z=0;m2[z];z++)pc(m2[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)tidx>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); } } break; } } if(g<0){ for(int i=0;i<FDTAB_NCTX;i++)if(g_fdsave_valid[i]&&g_fdgrp_cr3[i]==cr3&&g_fdgrp_idx[i]==tidx){g=i;break;} } if(g<0){ int best=-1,bestu=-1; for(int i=0;i<FDTAB_NCTX;i++){ if(!g_fdsave_valid[i]||g_fdgrp_cr3[i]!=cr3)continue; if(tidx>1&&i==0)continue; int nu=0; for(int f=0;f<EFI_NFD;f++){ efi_file_t* e=&g_fdsave[i][f]; if(e->used&&(e->kind==FK_UNIX||e->kind==FK_PIPE_W||e->kind==FK_PIPE_R))nu++; } if(nu>bestu){bestu=nu;best=i;} } if(best>=0){ g=best; { extern int g_wine_test; static int cm=0; if(g_wine_test&&cm++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[FDGRP-CR3-BEST g="; for(int z=0;m[z];z++)pc(m[z]); pc((char)('0'+(g/10))); pc((char)('0'+(g%10))); const char* m2=" u="; for(int z=0;m2[z];z++)pc(m2[z]); pc((char)('0'+((bestu/10)%10))); pc((char)('0'+(bestu%10))); pc(']'); } } } } if(g<0){ for(int i=1;i<FDTAB_NCTX;i++)if(!g_fdsave_valid[i]){ g=i; break; } if(g<0){ for(int i=FDTAB_NCTX-1;i>=1;i--){ if(i==g_cur_fdgrp)continue; amni_efi_fdtab_drop(i); g=i; { extern int g_wine_test; static int rc=0; if(g_wine_test&&rc++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[FDGRP-RECLAIM g="; for(int z=0;m[z];z++)pc(m[z]); pc((char)('0'+(i/10))); pc((char)('0'+(i%10))); pc(']'); } } break; } } if(g<0){ extern int g_wine_test; static int fx=0; if(g_wine_test&&fx++<5&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="\n[FDGRP-EXHAUST-HARD cur="; for(int z=0;m[z];z++)pc(m[z]); pc((char)('0'+(g_cur_fdgrp/10))); pc((char)('0'+(g_cur_fdgrp%10))); pc(']'); } return; } amni_efi_fdtab_save(g_cur_fdgrp); g_fdgrp_cr3[g]=cr3; g_fdgrp_idx[g]=tidx; if(g_fdsave_valid[0]&&g_cur_fdgrp!=0){ amni_efi_fdtab_save(g_cur_fdgrp); amni_efi_fdtab_load(0); amni_efi_fdtab_fork(g); { extern int g_wine_test; static int ff=0; if(g_wine_test&&ff++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[FORK-FROM-0 g="; for(int z=0;m[z];z++)pc(m[z]); pc((char)('0'+(g/10))); pc((char)('0'+(g%10))); pc(']'); } } } else amni_efi_fdtab_fork(g); amni_efi_fdtab_load(g); g_cur_fdgrp=g; { extern int g_wine_test; static int nw=0; if(g_wine_test&&nw++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[FDGRP-NEW g="; for(int z=0;m[z];z++)pc(m[z]); pc((char)('0'+(g/10))); pc((char)('0'+(g%10))); const char* m2=" tidx="; for(int z=0;m2[z];z++)pc(m2[z]); pc((char)('0'+((tidx/10)%10))); pc((char)('0'+(tidx%10))); int nu=0; for(int z=0;z<FDTAB_NCTX;z++)if(g_fdsave_valid[z])nu++; const char* m3=" used="; for(int z=0;m3[z];z++)pc(m3[z]); pc((char)('0'+(nu/10))); pc((char)('0'+(nu%10))); pc(']'); } } return; } if(g!=g_cur_fdgrp){ amni_efi_fdtab_save(g_cur_fdgrp); amni_efi_fdtab_load(g); g_cur_fdgrp=g; } }


static int64_t efi_sys_lseek(int fd, int64_t off, int whence) {
    if (fd >= 3 && fd < EFI_NFD && g_files[fd].used) {
        int64_t base = whence == 1 ? (int64_t)g_files[fd].pos : whence == 2 ? (int64_t)g_files[fd].size : 0;
        int64_t np = base + off; np = np < 0 ? 0 : np > (int64_t)g_files[fd].size ? (int64_t)g_files[fd].size : np;
        g_files[fd].pos = (uint64_t)np; return np;
    }
    return 0;
}

static int64_t efi_sys_access(const char* path) { if(!g_syscall_ctx||!g_syscall_ctx->files||!g_syscall_ctx->files->initialized||!path||!path[0])return -2; efi_char16_t wp[128]; efi_path_wide(path, wp); efi_file_protocol_t* f=0; efi_status_t s=g_syscall_ctx->files->root->open(g_syscall_ctx->files->root,&f,(efi_char16_t*)wp,EFI_FILE_MODE_READ,0); if(s!=0||!f)return -2; f->close(f); return 0; }
static int64_t efi_sys_mkdir(const char* path) { if(!g_syscall_ctx||!path||!path[0])return -2; efi_char16_t wp[128]; efi_path_wide(path, wp); return amni_efi_dir_create(g_syscall_ctx->files, wp) ? 0 : 0; }
static int64_t efi_sys_unlink(const char* path) { if(!g_syscall_ctx||!path||!path[0])return -2; efi_char16_t wp[128]; efi_path_wide(path, wp); return amni_efi_file_delete(g_syscall_ctx->files, wp) ? 0 : -2; }
static int64_t efi_sys_rename(const char* oldp, const char* newp) { if(!g_syscall_ctx||!g_syscall_ctx->files||!oldp||!newp||!oldp[0]||!newp[0])return -2; efi_char16_t wo[128],wn[128]; efi_path_wide(oldp,wo); efi_path_wide(newp,wn); uint8_t* data=0; uint64_t size=0; if(!amni_efi_file_read(g_syscall_ctx->files,wo,&data,&size))return -2; int w=amni_efi_file_write(g_syscall_ctx->files,wn,data,size); g_syscall_ctx->files->bs?g_syscall_ctx->files->bs->free_pool(data):0; if(!w)return -1; amni_efi_file_delete(g_syscall_ctx->files,wo); return 0; }
static char g_envbuf[2048];
static int efi_load_env(const char** out, int max) { if(!g_syscall_ctx||!g_syscall_ctx->files||!g_syscall_ctx->files->initialized||!out||max<=0)return 0; efi_char16_t wp[128]; efi_path_wide("/etc/amni_env",wp); uint8_t* data=0; uint64_t size=0; if(!amni_efi_file_read(g_syscall_ctx->files,wp,&data,&size))return 0; uint64_t n=size<sizeof(g_envbuf)-1?size:sizeof(g_envbuf)-1; for(uint64_t i=0;i<n;i++)g_envbuf[i]=(char)data[i]; g_envbuf[n]=0; g_syscall_ctx->files->bs?g_syscall_ctx->files->bs->free_pool(data):0; int cnt=0; char* p=g_envbuf; while(*p&&cnt<max){ char* line=p; while(*p&&*p!='\n'&&*p!='\r')p++; char* end=p; while(*p=='\n'||*p=='\r')p++; *end=0; int eq=0; for(char* q=line;*q;q++)eq=(*q=='=')?1:eq; (eq&&line[0])?(out[cnt++]=line):0; } return cnt; }
static int64_t efi_sys_fsize(int fd) {
    if (fd >= 3 && fd < EFI_NFD && g_files[fd].used) return g_files[fd].isdir ? -2 : (int64_t)g_files[fd].size;
    return -1;
}
static int64_t efi_sys_finode(int fd) {
    if (fd >= 3 && fd < EFI_NFD && g_files[fd].used && g_files[fd].kind == FK_FILE) return (int64_t)g_files[fd].evcount;
    return 0;
}

/* --- sys_read: eventfd/pipe/file fds serve bytes; fd 0 is keyboard (stub) --- */
static uint64_t efi_sys_read(int fd, void* buf, uint64_t len) {
    if(g_trc){ trc("[r"); trcx((uint64_t)(uint32_t)fd); trc(","); trcx(len); trc("]"); }
    if (fd >= 0 && fd < EFI_NFD && g_files[fd].used && buf) {
        if (g_files[fd].kind == FK_NULL) { return 0; }
        if (g_files[fd].kind == FK_RANDOM) { uint64_t s=__builtin_ia32_rdtsc()|1ull; uint8_t* b=(uint8_t*)buf; for(uint64_t i=0;i<len;i++){ s^=s<<13; s^=s>>7; s^=s<<17; b[i]=(uint8_t)s; } return len; }
        if (g_files[fd].kind == FK_EVENTFD) { if (len >= 8) { *(uint64_t*)buf = g_files[fd].evcount; g_files[fd].evcount = 0; return 8; } return (uint64_t)-22; }
        if (g_files[fd].kind == FK_SOCKET) { if (g_syscall_ctx && g_syscall_ctx->tcp_recv) { int r = g_syscall_ctx->tcp_recv(g_files[fd].pipe_idx, (uint8_t*)buf, (uint32_t)len); return (uint64_t)(int64_t)r; } return 0; }
        if (g_files[fd].kind == FK_TIMERFD) { if (len < 8) return (uint64_t)-22; uint64_t now = __builtin_ia32_rdtsc(); if (g_files[fd].evcount == 0 || now < g_files[fd].evcount) return (uint64_t)-11; uint64_t exp = 1; if (g_files[fd].size) { exp += (now - g_files[fd].evcount) / g_files[fd].size; g_files[fd].evcount = now + g_files[fd].size; } else g_files[fd].evcount = 0; *(uint64_t*)buf = exp; return 8; }
        if (g_files[fd].kind == FK_PIPE_R) { int pi = g_files[fd].pipe_idx; if (!pipe_live(pi,g_files[fd].pipe_gen)) return -9; if (g_pipes[pi].wpos == g_pipes[pi].rpos) return (g_pipes[pi].refs > 1) ? (uint64_t)-11 : 0; return (int64_t)efi_pipe_rd(pi,(uint8_t*)buf,len); }
        if (g_files[fd].kind == FK_UNIX) { xsrv_pump_fd(fd); int pi = (int)g_files[fd].evcount; if (!pipe_live(pi,g_files[fd].pipe_gen2)) { extern int g_wine_test; static int pgr2=0; if(g_wine_test&&pgr2++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[PIPE-STALE-RD2 fd="; for(int z=0;m[z];z++)pc(m[z]); for(int z=12;z>=0;z-=4){int d=(int)(((uint32_t)fd>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); } return -9; } if(g_pipes[pi].scmn==0&&len==8&&(g_pipes[pi].wpos-g_pipes[pi].rpos)>=16){ unix_poison_drain(fd,pi); return g_pipes[pi].shutwr?0:-11; } uint64_t avail = g_pipes[pi].wpos - g_pipes[pi].rpos; { extern int g_wine_test; static int rt=0; if(g_wine_test&&avail>0&&rt++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[UXR fd="; for(int z=0;m[z];z++)pc(m[z]); pc((char)('0'+(fd/10))); pc((char)('0'+(fd%10))); const char* p2=" pi="; for(int z=0;p2[z];z++)pc(p2[z]); pc((char)('0'+(pi/10))); pc((char)('0'+(pi%10))); const char* a2=" avail="; for(int z=0;a2[z];z++)pc(a2[z]); for(int z=16;z>=0;z-=4){int dd=(int)((avail>>z)&0xf);pc((char)(dd<10?'0'+dd:'a'+dd-10));} pc(']'); } } if (avail == 0) return g_pipes[pi].shutwr?0:-11; return (int64_t)efi_pipe_rd(pi,(uint8_t*)buf,len); }
        if (g_files[fd].kind == FK_INPUT) { amni_kbd_ps2_poll(); uint64_t got = 0; while (g_inring.rd != g_inring.wr && got + 24 <= len) { uint8_t* e = g_inring.buf + g_inring.rd * 24; for (int i = 0; i < 24; i++) ((uint8_t*)buf)[got + i] = e[i]; g_inring.rd = (g_inring.rd + 1) & 31; got += 24; } return got ? (int64_t)got : -11; }
        if (g_files[fd].kind == FK_FILE) { uint64_t avail = g_files[fd].size - g_files[fd].pos, n = len < avail ? len : avail; if (n) memcpy(buf, g_files[fd].data + g_files[fd].pos, n); g_files[fd].pos += n; return n; }
    }
    (void)buf; (void)len; return 0;
}

/* --- sys_exit: longjmp back to exec engine --- */
static void efi_sys_exit(int code) {
    if (g_syscall_ctx) {
        g_syscall_ctx->exit_code = code;
        if (g_syscall_ctx->exit_target) {
            amni_longjmp(g_syscall_ctx->exit_target, code + 1);
        }
    }
    /* Should never reach here, but just in case: infinite loop */
    for (;;) {}
}

extern int g_lx_mmlog; extern int g_lx_low2g; /* defined in efi_main.c: allocate <2GB for the linux exec (small-code-model relocs) */
/* Map a HIGH virtual address (beyond physical RAM, e.g. wine's 0x7FFFFE... reserve) into the
   ACTIVE page tables (CR3) by allocating fresh low physical pages + creating PML4/PDPT/PD/PT
   entries. UEFI identity-maps RAM, so the page-table memory is reachable at its phys addr. */
static uint64_t g_ppvm_cr3[128]; static int g_ppvm_cr3_n=0; /* registry of fresh per-process-VM CR3s (amni_new_user_cr3); the boot CR3 is never registered -> never misdetected. Replaces the PDPT[1]-huge-page heuristic, which misfired under qemu64 (no pdpe1gb -> OVMF maps 1-2GB as 2MB PD, not a 1GB huge-page) and wrongly flagged the original CR3 as ppvm.
   round 68: was [16], silently exhausted by generation ~6 (every wine exec registers a fresh CR3 here and it's never unregistered) -- once full, amni_cr3_is_ppvm() wrongly returns false for later-generation CR3s, skipping the graceful SIGSEGV-the-spawn fallback in amni_lazy_pf (efi_syscalls.c ~line 1008) and letting the fault genuinely "chain to OVMF" (per that function's own comment) -> execution ends up inside OVMF's own exception/debug-print code (observed directly: RIP>4GB disassembling to a real SerialPortWrite routine), not a missing-page issue at all. */
static void amni_ppvm_cr3_register(uint64_t cr3){ uint64_t c=cr3&0x000FFFFFFFFFF000ull; for(int i=0;i<g_ppvm_cr3_n;i++)if(g_ppvm_cr3[i]==c)return; if(g_ppvm_cr3_n<128)g_ppvm_cr3[g_ppvm_cr3_n++]=c; }
static int amni_cr3_is_ppvm(void){ uint64_t cr3; __asm__ volatile("mov %%cr3,%0":"=r"(cr3)); uint64_t c=cr3&0x000FFFFFFFFFF000ull; for(int i=0;i<g_ppvm_cr3_n;i++)if(g_ppvm_cr3[i]==c)return 1; return 0; }
/* amni_safe_peek: walk the CURRENT cr3's page tables (never dereference until the leaf is confirmed present) and read a u64 at va -- returns 1+*out on success, 0 (out untouched) if any level is not-present. Use for ALL crash-forensics reads of guest memory -- a raw *(uint64_t*)va risks a NESTED #PF (seen once this session reading a garbage stack candidate, interrupting the ISR mid-print). */
static int amni_safe_peek(uint64_t va, uint64_t* out){ uint64_t cr3; __asm__ volatile("mov %%cr3,%0":"=r"(cr3)); uint64_t* t=(uint64_t*)(uintptr_t)(cr3&0x000FFFFFFFFFF000ull); int ix[4]={(int)((va>>39)&0x1ff),(int)((va>>30)&0x1ff),(int)((va>>21)&0x1ff),(int)((va>>12)&0x1ff)}; for(int lv=0;lv<4;lv++){ uint64_t e=t[ix[lv]]; if(!(e&1ull))return 0; if((e&0x80ull)&&lv<3){ *out=*(volatile uint64_t*)(uintptr_t)va; return 1; } t=(uint64_t*)(uintptr_t)(e&0x000FFFFFFFFFF000ull); } *out=*(volatile uint64_t*)(uintptr_t)va; return 1; }
/* amni_safe_dump: print up to n bytes at va as hex via pc(), page-presence-checked per byte (stops early + prints [...trunc] if it hits an unmapped page) -- safe for dumping instruction bytes / candidate pointers found via stack forensics. */
static void amni_safe_dump(uint64_t va, int n, void(*pc)(char)){ for(int i=0;i<n;i++){ uint64_t w; if(!amni_safe_peek((va+(uint64_t)i)&~7ull,&w)){ const char* t="[trunc]"; while(*t)pc(*t++); return; } uint8_t b=(uint8_t)(w>>(((va+(uint64_t)i)&7ull)*8)); pc("0123456789abcdef"[b>>4]); pc("0123456789abcdef"[b&15]); } }
extern uint64_t g_lx_fw_cr3, g_ws_pool_cur, g_ws_pool_end;
static uint64_t amni_bs_ap(int ty,int mt,uint64_t pg,efi_physical_address_t* out){ /* see efi_main.c amni_bs_ap: never enter OVMF allocate_pages from a non-boot (wine) CR3 — its allocator's SSE store to 0x3fe8ab30 faults under QEMU; use the reserved pool. */
    uint64_t cur; __asm__ volatile("mov %%cr3,%0":"=r"(cur)); uint64_t boot=g_lx_fw_cr3&0x000FFFFFFFFFF000ull;
    extern int g_wine_test; if(boot && ((cur&0x000FFFFFFFFFF000ull)!=boot || (g_wine_test && pg<=16)) && g_ws_pool_cur){ /* r320: ALSO pool-serve SMALL (pg<=16) allocs on the BOOT CR3 during wine test -- the preloaded wineserver fast-path runs on the boot CR3, and its #PF-path 1-page allocs (amni_map_high page-by-page + PT pages) entered OVMF allocate_pages whose low heap the wine test already repurposes (round-127 class) -> OVMF free-list corruption -> NEST-PF cr2=fffffffffff8 -> deterministic QEMU boot death at wineserver map_free_area writes 0x6801000+ (r320 runs 1+2, identical). Big allocs (WS/MH pool bootstrap 1GB/768MB at preload) still reach OVMF. */ uint64_t pp=(g_ws_pool_cur+0xFFFull)&~0xFFFull, ln=pg*0x1000ull; if(pp<0x58000000ull && pp+ln>0x40000000ull) pp=0x58000000ull; /* SKIP 0x40000000-0x58000000: amni_new_user_cr3 blanks that range (PD<192 of PDPT[1]) in every wine CR3 for wine's per-process AS, so a pool page there is UNMAPPED in a wine CR3 -> an identity-access of it (amni_cow_fault's memcpy/PT-write) faults [NEST-PF]. Pool pages must live in a wine-CR3-mapped range (0-1GB or the preserved 0x58-0x80). */ if(ln && pp+ln<=g_ws_pool_end){ g_ws_pool_cur=pp+ln; if(out)*out=(efi_physical_address_t)pp; return 0; } return 0x8000000000000009ull; }
    if(!g_syscall_ctx||!g_syscall_ctx->bs) return 0x8000000000000009ull;
    return (uint64_t)(g_syscall_ctx->bs->allocate_pages)(ty,mt,pg,out);
}
static uint64_t amni_bs_fp(efi_physical_address_t addr, uint64_t pg){ /* free_pages ALSO runs OVMF DxeCore -> in a non-boot (wine) CR3 it would fault; skip the free (leak the page) rather than enter OVMF. */
    uint64_t cur; __asm__ volatile("mov %%cr3,%0":"=r"(cur)); uint64_t boot=g_lx_fw_cr3&0x000FFFFFFFFFF000ull;
    if(boot && (cur&0x000FFFFFFFFFF000ull)!=boot) return 0;
    if(!g_syscall_ctx||!g_syscall_ctx->bs) return 0;
    return (uint64_t)(g_syscall_ctx->bs->free_pages)(addr,pg);
}
static uint64_t amni_cow_pool_page(void);
int amni_map_phys(uint64_t va, uint64_t phys, uint64_t pages) { /* per-process VM: map va->given phys (RW) in the CURRENT CR3, non-identity (allocates page-tables as needed; in ppvm mode the page-tables themselves must come from <1GB = the shared PDPT[0], since PDPT[1] is blanked in the fresh CR3) */
    if (!g_syscall_ctx || !g_syscall_ctx->bs || !pages) return -1;
    uint64_t cr3, cr0;
    __asm__ volatile("mov %%cr3,%0":"=r"(cr3));
    __asm__ volatile("mov %%cr0,%0":"=r"(cr0));
    __asm__ volatile("mov %0,%%cr0"::"r"(cr0 & ~0x10000ull):"memory"); /* clear CR0.WP: UEFI maps page tables read-only */
    uint64_t* pml4 = (uint64_t*)(uintptr_t)(cr3 & 0x000FFFFFFFFFF000ull);
    int ppv = amni_cr3_is_ppvm();
    int rc = 0;
    for (uint64_t p = 0; p < pages; p++) {
        uint64_t v = va + p * 0x1000ull, ph = phys + p * 0x1000ull;
        uint64_t i4=(v>>39)&0x1ff, i3=(v>>30)&0x1ff, i2=(v>>21)&0x1ff, i1=(v>>12)&0x1ff;
        if (!(pml4[i4]&1)) { efi_physical_address_t t=0; if(ppv){ extern uint64_t g_ws_pool_cur,g_ws_pool_end; uint64_t pp=(g_ws_pool_cur+0xFFFull)&~0xFFFull; if(g_ws_pool_cur&&pp+0x1000ull<=g_ws_pool_end){ g_ws_pool_cur=pp+0x1000ull; t=(efi_physical_address_t)pp; } } if(!t){ t=ppv?0x40000000ull:0; if (amni_bs_ap(ppv?1:0,EfiLoaderData,1,&t)!=EFI_SUCCESS) { extern uint64_t g_mh_pool_cur,g_mh_pool_end; uint64_t mhp=(g_mh_pool_cur+0xFFFull)&~0xFFFull; if(g_mh_pool_cur&&mhp+0x1000ull<=g_mh_pool_end){ g_mh_pool_cur=mhp+0x1000ull; t=(efi_physical_address_t)mhp; } else { rc=-1; break; } } } memset((void*)(uintptr_t)t,0,4096); pml4[i4]=(t&0x000FFFFFFFFFF000ull)|7ull; }
        uint64_t* pdpt=(uint64_t*)(uintptr_t)(pml4[i4]&0x000FFFFFFFFFF000ull);
        if (!(pdpt[i3]&1)) { efi_physical_address_t t=0; if(ppv){ extern uint64_t g_ws_pool_cur,g_ws_pool_end; uint64_t pp=(g_ws_pool_cur+0xFFFull)&~0xFFFull; if(g_ws_pool_cur&&pp+0x1000ull<=g_ws_pool_end){ g_ws_pool_cur=pp+0x1000ull; t=(efi_physical_address_t)pp; } } if(!t){ t=ppv?0x40000000ull:0; if (amni_bs_ap(ppv?1:0,EfiLoaderData,1,&t)!=EFI_SUCCESS) { extern uint64_t g_mh_pool_cur,g_mh_pool_end; uint64_t mhp=(g_mh_pool_cur+0xFFFull)&~0xFFFull; if(g_mh_pool_cur&&mhp+0x1000ull<=g_mh_pool_end){ g_mh_pool_cur=mhp+0x1000ull; t=(efi_physical_address_t)mhp; } else { rc=-1; break; } } } memset((void*)(uintptr_t)t,0,4096); pdpt[i3]=(t&0x000FFFFFFFFFF000ull)|7ull; }
        if (pdpt[i3]&0x80ull) { rc=-1; break; }
        uint64_t* pd=(uint64_t*)(uintptr_t)(pdpt[i3]&0x000FFFFFFFFFF000ull);
        int pdwasabsent=!(pd[i2]&1);
        { extern int g_wine_test; extern uint64_t g_wine_exec_gen; if(g_wine_test&&v>=0x40000000ull&&v<0x42000000ull&&(p&0x1ffull)==0ull){ raw_ser_puts("[AMP-PDCHK gen="); raw_ser_hex64(g_wine_exec_gen); raw_ser_puts(" v="); raw_ser_hex64(v); raw_ser_puts(" pdptr="); raw_ser_hex64((uint64_t)(uintptr_t)pd); raw_ser_puts(" i2="); raw_ser_hex64(i2); raw_ser_puts(" pdival="); raw_ser_hex64(pd[i2]); raw_ser_puts(" pdptre="); raw_ser_hex64(pdpt[i3]); raw_ser_puts("]"); } }
        if (!(pd[i2]&1)) { efi_physical_address_t t=0; int viapool=0; if(ppv){ extern uint64_t g_ws_pool_cur,g_ws_pool_end; uint64_t pp=(g_ws_pool_cur+0xFFFull)&~0xFFFull; if(g_ws_pool_cur&&pp+0x1000ull<=g_ws_pool_end){ g_ws_pool_cur=pp+0x1000ull; t=(efi_physical_address_t)pp; viapool=1; } } int viafallback=0; if(!t){ t=ppv?0x40000000ull:0; viafallback=1; if (amni_bs_ap(ppv?1:0,EfiLoaderData,1,&t)!=EFI_SUCCESS) { extern uint64_t g_mh_pool_cur,g_mh_pool_end; uint64_t mhp=(g_mh_pool_cur+0xFFFull)&~0xFFFull; if(g_mh_pool_cur&&mhp+0x1000ull<=g_mh_pool_end){ g_mh_pool_cur=mhp+0x1000ull; t=(efi_physical_address_t)mhp; } else { { extern int g_wine_test; extern uint64_t g_wine_exec_gen; if(g_wine_test&&v>=0x40000000ull&&v<0x42000000ull){ raw_ser_puts("[AMP-PDFAIL gen="); raw_ser_hex64(g_wine_exec_gen); raw_ser_puts(" v="); raw_ser_hex64(v); raw_ser_puts(" pool="); raw_ser_hex64((uint64_t)viapool); raw_ser_puts("]"); } } rc=-1; break; } } } memset((void*)(uintptr_t)t,0,4096); pd[i2]=(t&0x000FFFFFFFFFF000ull)|7ull; { extern int g_wine_test; extern uint64_t g_wine_exec_gen; if(g_wine_test&&v>=0x40000000ull&&v<0x42000000ull&&pdwasabsent){ raw_ser_puts("[AMP-PDNEW gen="); raw_ser_hex64(g_wine_exec_gen); raw_ser_puts(" v="); raw_ser_hex64(v); raw_ser_puts(" i2="); raw_ser_hex64(i2); raw_ser_puts(" t="); raw_ser_hex64((uint64_t)t); raw_ser_puts(" pool="); raw_ser_hex64((uint64_t)viapool); raw_ser_puts(" fb="); raw_ser_hex64((uint64_t)viafallback); raw_ser_puts(" pdafter="); raw_ser_hex64(pd[i2]); raw_ser_puts("]"); } } }
        if (pd[i2]&0x80ull) { /* round 129: a huge PDE is already here. If it's one of amni_map_zero_ro2m's own zero-COW entries (identified by the COW bit, 0x200, which only that code ever sets on a huge PDE), SPLIT it into a real PT instead of failing -- a genuine backing request for one specific page inside a region the wine free-space scan already speculatively zero-mapped must still succeed (this is the NORMAL case: the whole point of that scan is to find, then USE, free space). Mirrors amni_cow_fault's own hlv==2 huge-split logic exactly (same pool, same flag masking), just triggered here (an explicit backing request) instead of a COW write fault. Any OTHER huge PDE (not COW-flagged -- a real, deliberate huge mapping from elsewhere) keeps the original safe bail-out, unchanged. */
            if (pd[i2]&0x200ull) {
                uint64_t hbase=pd[i2]&0x000FFFFFFFE00000ull, hfl=pd[i2]&0xFFFull, ptfl=(hfl&~0x80ull&~0x2ull)|0x200ull|4ull;
                efi_physical_address_t ptp=amni_cow_pool_page();
                if (!ptp) { rc=-1; break; }
                uint64_t* npt=(uint64_t*)(uintptr_t)ptp;
                for (int ii=0; ii<512; ii++) npt[ii]=(hbase+(uint64_t)ii*0x1000ull)|ptfl;
                pd[i2]=(ptp&0x000FFFFFFFFFF000ull)|((hfl&~0x80ull&~0x200ull)|2ull|4ull);
            } else { rc=-1; break; }
        }
        uint64_t* pt=(uint64_t*)(uintptr_t)(pd[i2]&0x000FFFFFFFFFF000ull);
        pt[i1]=(ph&0x000FFFFFFFFFF000ull)|7ull;
        __asm__ volatile("invlpg (%0)"::"r"(v):"memory");
    }
    __asm__ volatile("mov %0,%%cr0"::"r"(cr0):"memory"); /* restore CR0.WP */
    return rc;
}
static uint64_t amni_zp_pool_page(void);
static int amni_zero_ro2m_install(uint64_t* pml4, uint64_t va2m) { /* round 129c: core installer, CR0.WP-toggle-free -- the CALLER must already have CR0.WP cleared and pml4 already resolved from CR3. Split out of round 128's own amni_zero_ro2m_one specifically so round 129's own batch loop (below) pays the CR3-read + CR0-toggle pair ONCE per #PF exit instead of once per region -- round 129's own first cut (one full CR0 toggle per region, 64x/batch) measured only a ~3.25x speedup despite a 64x cut in VM-exit count, meaning the redundant per-region CR0/CR3 work was eating a meaningful share of the win; this removes it. Installs ONE PD-level huge zero-COW entry for the 2MB region starting at va2m (must already be 2MB-aligned) -- ONLY when that region's own PD entry is genuinely absent (never clobbers an existing PT with real, individually-backed pages, or an existing huge entry of any kind). Returns 0 on success, -1 if the region isn't safely available. */
    extern uint64_t g_zero_huge_phys;
    uint64_t i4=(va2m>>39)&0x1ff, i3=(va2m>>30)&0x1ff, i2=(va2m>>21)&0x1ff;
    if (!(pml4[i4]&1)) { efi_physical_address_t t=amni_zp_pool_page(); if(!t) return -1; memset((void*)(uintptr_t)t,0,4096); pml4[i4]=(t&0x000FFFFFFFFFF000ull)|7ull; }
    uint64_t* pdpt=(uint64_t*)(uintptr_t)(pml4[i4]&0x000FFFFFFFFFF000ull);
    if (pdpt[i3]&0x80ull) return -1;
    if (!(pdpt[i3]&1)) { efi_physical_address_t t=amni_zp_pool_page(); if(!t) return -1; memset((void*)(uintptr_t)t,0,4096); pdpt[i3]=(t&0x000FFFFFFFFFF000ull)|7ull; }
    uint64_t* pd=(uint64_t*)(uintptr_t)(pdpt[i3]&0x000FFFFFFFFFF000ull);
    if (pd[i2]&1) { /* already present (huge or a real PT with individually-backed pages) -- never clobber */
        { extern int g_wine_test; static int zof=0; if(g_wine_test && zof<30 && g_syscall_ctx && g_syscall_ctx->ser_putc){ zof++; void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[ZP2M-OCC va="; for(int z=0;m[z];z++)pc(m[z]); for(int z=44;z>=0;z-=4){int d=(int)((va2m>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* p=" pdival="; for(int z=0;p[z];z++)pc(p[z]); for(int z=60;z>=0;z-=4){int d=(int)((pd[i2]>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* h=(pd[i2]&0x80ull)?" HUGE":" REALPT"; for(int z=0;h[z];z++)pc(h[z]); pc(']'); } } /* round 131: WHY did the batch's own first-region check fail? Distinguishes an already-huge entry (a PREVIOUS zero-map or something else's own huge page) from a real, individually-populated PT (meaning THIS specific 2MB region was previously touched one 4KB page at a time, via amni_map_zero_ro, not the batch path) -- round 131's own ISR-HB heartbeat showed #PF entries continuing at ~8448/2MB region (matching a one-at-a-time pattern) long after the batch counter (ZP2M-LIVE) stopped climbing at ~516GB, meaning the fast path stopped being TAKEN, not that faulting itself stopped. */
        return -1;
    }
    pd[i2]=(g_zero_huge_phys&0x000FFFFFFFE00000ull)|0x285ull; /* present|US|PS(huge)|COW(0x200), no RW */
    __asm__ volatile("invlpg (%0)"::"r"(va2m):"memory");
    return 0;
}
static int amni_map_zero_ro2m(uint64_t va) { /* round 128: fast path -- if the ENTIRE 2MB region containing va is still completely untouched, install it in one shot via amni_zero_ro2m_install instead of amni_map_zero_ro's own one-PTE-per-touch path below (falls through, returns -1, to let the caller retry via amni_map_zero_ro otherwise). Writes still work correctly with NO new code: they present+RO+COW-fault into the ALREADY-EXISTING amni_cow_fault's own hlv==2 huge-split branch (built for wine's own image COW), and amni_map_phys (round 129) now also splits gracefully if a REAL backing request lands inside a region this pre-mapped -- both need a genuinely-backed 2MB-aligned physical base with real distinct bytes per 4KB slice, which g_zero_huge_phys (efi_main.c) is (an explicitly-memset 2MB carve, not a single page aliased as if it were 2MB).
   round 129: BATCH pre-population -- at ~1.16ms/region measured (v3.633's own writeup), a scan spanning up to 128TB (this repo's own historical worst-case estimate) would take about a day at one-region-per-#PF-exit. The observed pattern is a dense, monotonic, DESCENDING run (confirmed across v3.632's 4KB carve and v3.633's own 2MB path -- always exactly sequential, never skipping), so once the CURRENT region installs cleanly, proactively install the NEXT AMNI_ZP2M_BATCH regions immediately below it too, in the SAME fault handler call -- collapsing what would otherwise be that many separate VM-exits into one. Stops the instant a candidate region isn't safely available (already occupied, or the zp-pool's own structure pages run out) rather than ever forcing it -- a partially-filled batch is still a strict win over one-at-a-time, and safety (never clobbering something real) matters more than batch completeness. */
    extern uint64_t g_zero_huge_phys;
    if (!g_syscall_ctx || !g_syscall_ctx->bs || !g_zero_huge_phys) return -1;
    uint64_t cr3, cr0;
    __asm__ volatile("mov %%cr3,%0":"=r"(cr3));
    __asm__ volatile("mov %%cr0,%0":"=r"(cr0));
    __asm__ volatile("mov %0,%%cr0"::"r"(cr0 & ~0x10000ull):"memory");
    uint64_t* pml4 = (uint64_t*)(uintptr_t)(cr3 & 0x000FFFFFFFFFF000ull);
    uint64_t va2m = va & ~0x1FFFFFull;
    int rc = amni_zero_ro2m_install(pml4, va2m);
    if (rc == 0) {
        static const uint64_t AMNI_ZP2M_BATCH = 4095; /* + the region just installed = 64 total = 128MB per fault */
        for (uint64_t k = 1; k <= AMNI_ZP2M_BATCH; k++) {
            uint64_t nxt = va2m - k*0x200000ull;
            if (nxt > va2m) break; /* underflow guard (va2m near address-space bottom) */
            if (amni_zero_ro2m_install(pml4, nxt) != 0) break;
        }
    }
    __asm__ volatile("mov %0,%%cr0"::"r"(cr0):"memory");
    return rc;
}
int amni_map_zero_ro(uint64_t va) { /* round 127: map va -> the ONE shared g_zero_page_phys, READ-ONLY + COW-bit set, so an unbounded not-present-fault scan (see g_zp_pool_cur's own declaration comment) costs no data-page pool memory at all -- only the occasional new page-table structure page, drawn from the small dedicated zp pool since g_ws_pool/g_mh_pool are already exhausted by the time this fallback is reached. A later WRITE to this va COW-faults normally through the existing amni_cow_fault (present+RO+COW = its own default 4K-copy path), privately copying the (zero) page out -- this function never mutates g_zero_page_phys itself. */
    extern uint64_t g_zero_page_phys;
    if (!g_syscall_ctx || !g_syscall_ctx->bs || !g_zero_page_phys) return -1;
    uint64_t cr3, cr0;
    __asm__ volatile("mov %%cr3,%0":"=r"(cr3));
    __asm__ volatile("mov %%cr0,%0":"=r"(cr0));
    __asm__ volatile("mov %0,%%cr0"::"r"(cr0 & ~0x10000ull):"memory");
    uint64_t* pml4 = (uint64_t*)(uintptr_t)(cr3 & 0x000FFFFFFFFFF000ull);
    uint64_t i4=(va>>39)&0x1ff, i3=(va>>30)&0x1ff, i2=(va>>21)&0x1ff, i1=(va>>12)&0x1ff;
    int rc = 0;
    if (!(pml4[i4]&1)) { efi_physical_address_t t=amni_zp_pool_page(); if(!t){rc=-1;} else { memset((void*)(uintptr_t)t,0,4096); pml4[i4]=(t&0x000FFFFFFFFFF000ull)|7ull; } }
    if (!rc) {
        uint64_t* pdpt=(uint64_t*)(uintptr_t)(pml4[i4]&0x000FFFFFFFFFF000ull);
        if (pdpt[i3]&0x80ull) rc=-1;
        else { if (!(pdpt[i3]&1)) { efi_physical_address_t t=amni_zp_pool_page(); if(!t){rc=-1;} else { memset((void*)(uintptr_t)t,0,4096); pdpt[i3]=(t&0x000FFFFFFFFFF000ull)|7ull; } }
            if (!rc) { uint64_t* pd=(uint64_t*)(uintptr_t)(pdpt[i3]&0x000FFFFFFFFFF000ull);
                if (pd[i2]&0x80ull) rc=-1;
                else {
                    if (!(pd[i2]&1)) { efi_physical_address_t t=amni_zp_pool_page(); if(!t){rc=-1;} else { memset((void*)(uintptr_t)t,0,4096); pd[i2]=(t&0x000FFFFFFFFFF000ull)|7ull; } }
                    if (!rc) { uint64_t* pt=(uint64_t*)(uintptr_t)(pd[i2]&0x000FFFFFFFFFF000ull);
                        for (int j=0; j<512; j++) if (!(pt[j]&1ull)) pt[j]=(g_zero_page_phys&0x000FFFFFFFFFF000ull)|0x205ull; /* round 131d: bulk-fill EVERY still-absent slot in this PT, not just the one actually-faulted entry (i1) -- round 131b's own "only bulk-fill a genuinely FRESH PT" version had a real gap: a PT can also get created by a DIFFERENT function (amni_map_phys, used for genuine data backing -- see its own comment) with just ONE real entry populated, leaving the other 511 absent WITHOUT ever going through this bulk-fill; when the wine probe scan later touched those still-absent siblings one at a time, round 131b's own freshpt gate never re-triggered (the PT already existed), so it silently fell back to the same one-fault-per-page pattern it was meant to eliminate -- confirmed directly via round 131c's own ZP4K-REUSE diagnostic (26 sequential, genuinely-distinct, never-before-present addresses in the SAME PT, not a retry loop). This version is unconditional and safe regardless of who created the PT or why: it ONLY ever writes a slot that is CURRENTLY absent (never touches an already-present entry, whether real backing data or an earlier zero-map), so it can never clobber anything real. Covers i1 too, making the original single-entry write below redundant (removed). */
                        __asm__ volatile("invlpg (%0)"::"r"(va):"memory");
                    }
                }
            }
        }
    }
    __asm__ volatile("mov %0,%%cr0"::"r"(cr0):"memory");
    return rc;
}
/* round 76: variant of amni_map_phys that installs the SAME mapping into an EXPLICIT, non-current target CR3's own page tables (instead of always reading %cr3) -- used to eagerly mirror g_wine_img's high-region allocations into every OTHER already-live wine ppvm CR3 (registered in g_ppvm_cr3[]), since amni_new_user_cr3/amni_cow_clone_table only snapshot PML4 entries at CR3-creation time (a later allocation into ONE cr3's own PML4[3] subtree never becomes visible to a DIFFERENT, already-existing cr3 -- confirmed empirically in round 76, a genuine "different physical PML4 tables, not a live shared view" gap, not fixable by choosing a different snapshot source). No invlpg: the target CR3 is (by construction, since it's a registered ppvm cr3 OTHER than whichever is active right now) not the currently-loaded one, so there is no stale TLB entry for it to flush. */
static int amni_map_phys_in_cr3(uint64_t target_cr3, uint64_t va, uint64_t phys, uint64_t pages) {
    if (!g_syscall_ctx || !g_syscall_ctx->bs || !pages || !target_cr3) return -1;
    uint64_t cr0;
    __asm__ volatile("mov %%cr0,%0":"=r"(cr0));
    __asm__ volatile("mov %0,%%cr0"::"r"(cr0 & ~0x10000ull):"memory");
    uint64_t* pml4 = (uint64_t*)(uintptr_t)(target_cr3 & 0x000FFFFFFFFFF000ull);
    int rc = 0;
    for (uint64_t p = 0; p < pages; p++) {
        uint64_t v = va + p * 0x1000ull, ph = phys + p * 0x1000ull;
        uint64_t i4=(v>>39)&0x1ff, i3=(v>>30)&0x1ff, i2=(v>>21)&0x1ff, i1=(v>>12)&0x1ff;
        if (!(pml4[i4]&1)) { efi_physical_address_t t=0; extern uint64_t g_ws_pool_cur,g_ws_pool_end; uint64_t pp=(g_ws_pool_cur+0xFFFull)&~0xFFFull; if(g_ws_pool_cur&&pp+0x1000ull<=g_ws_pool_end){ g_ws_pool_cur=pp+0x1000ull; t=(efi_physical_address_t)pp; } if(!t){ t=0x40000000ull; if (amni_bs_ap(1,EfiLoaderData,1,&t)!=EFI_SUCCESS) { rc=-1; break; } } memset((void*)(uintptr_t)t,0,4096); pml4[i4]=(t&0x000FFFFFFFFFF000ull)|7ull; }
        uint64_t* pdpt=(uint64_t*)(uintptr_t)(pml4[i4]&0x000FFFFFFFFFF000ull);
        if (!(pdpt[i3]&1)) { efi_physical_address_t t=0; extern uint64_t g_ws_pool_cur,g_ws_pool_end; uint64_t pp=(g_ws_pool_cur+0xFFFull)&~0xFFFull; if(g_ws_pool_cur&&pp+0x1000ull<=g_ws_pool_end){ g_ws_pool_cur=pp+0x1000ull; t=(efi_physical_address_t)pp; } if(!t){ t=0x40000000ull; if (amni_bs_ap(1,EfiLoaderData,1,&t)!=EFI_SUCCESS) { rc=-1; break; } } memset((void*)(uintptr_t)t,0,4096); pdpt[i3]=(t&0x000FFFFFFFFFF000ull)|7ull; }
        if (pdpt[i3]&0x80ull) { rc=-1; break; }
        uint64_t* pd=(uint64_t*)(uintptr_t)(pdpt[i3]&0x000FFFFFFFFFF000ull);
        if (!(pd[i2]&1)) { efi_physical_address_t t=0; extern uint64_t g_ws_pool_cur,g_ws_pool_end; uint64_t pp=(g_ws_pool_cur+0xFFFull)&~0xFFFull; if(g_ws_pool_cur&&pp+0x1000ull<=g_ws_pool_end){ g_ws_pool_cur=pp+0x1000ull; t=(efi_physical_address_t)pp; } if(!t){ t=0x40000000ull; if (amni_bs_ap(1,EfiLoaderData,1,&t)!=EFI_SUCCESS) { rc=-1; break; } } memset((void*)(uintptr_t)t,0,4096); pd[i2]=(t&0x000FFFFFFFFFF000ull)|7ull; }
        if (pd[i2]&0x80ull) { rc=-1; break; }
        uint64_t* pt=(uint64_t*)(uintptr_t)(pd[i2]&0x000FFFFFFFFFF000ull);
        pt[i1]=(ph&0x000FFFFFFFFFF000ull)|7ull;
    }
    __asm__ volatile("mov %0,%%cr0"::"r"(cr0):"memory");
    return rc;
}
/* round 76: mirror ONE g_wine_img allocation (already installed into the CURRENT cr3 by the caller) into every OTHER registered wine ppvm CR3, so a generation/cow-child whose CR3 predates this allocation can still see it. Best-effort (a mirror failure here doesn't undo the caller's own already-successful mapping); g_wine_test-gated diagnostic capped at 40 prints. */
int amni_wine_img_mirror(uint64_t va, uint64_t phys, uint64_t pages) {
    uint64_t cur; __asm__ volatile("mov %%cr3,%0":"=r"(cur)); cur &= 0x000FFFFFFFFFF000ull;
    int fails=0;
    for (int i=0;i<g_ppvm_cr3_n;i++) {
        if (g_ppvm_cr3[i]==cur) continue;
        int rc = amni_map_phys_in_cr3(g_ppvm_cr3[i], va, phys, pages);
        if (rc!=0) fails++;
    }
    { extern int g_wine_test; static int wm=0; if(g_wine_test && wm++<40 && g_syscall_ctx && g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[WIM va="; for(int z=0;m[z];z++)pc(m[z]); for(int z=44;z>=0;z-=4){int d=(int)((va>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m2=" n="; for(int z=0;m2[z];z++)pc(m2[z]); pc((char)('0'+(g_ppvm_cr3_n>9?9:g_ppvm_cr3_n))); const char* m3=" fails="; for(int z=0;m3[z];z++)pc(m3[z]); pc((char)('0'+(fails>9?9:fails))); pc(']'); } }
    return fails;
}
static int amni_map_high(uint64_t va, uint64_t pages) { /* allocate fresh contiguous physical + map va->it non-identity in the current CR3 */
{extern int g_wine_test;extern uint64_t g_wine_exec_gen;if(g_wine_test&&((va>=0x40000000ull&&va<0x58000000ull)||(va>=0x17ff00000000ull&&va<0x18000000000ull))&&g_syscall_ctx&&g_syscall_ctx->ser_putc){static int mhc=0;if(mhc<60){mhc++;void(*pc)(char)=g_syscall_ctx->ser_putc;int ppv=amni_cr3_is_ppvm();uint64_t cr3x;__asm__ volatile("mov %%cr3,%0":"=r"(cr3x));extern uint64_t g_ws_pool_cur,g_ws_pool_end;const char* m="[MH-CHK gen=";for(int z=0;m[z];z++)pc(m[z]);for(int z=28;z>=0;z-=4){int d=(int)((g_wine_exec_gen>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}const char* m1=" va=";for(int z=0;m1[z];z++)pc(m1[z]);for(int z=44;z>=0;z-=4){int d=(int)((va>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}const char* m2=" pages=";for(int z=0;m2[z];z++)pc(m2[z]);for(int z=28;z>=0;z-=4){int d=(int)((pages>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}const char* m3=" ppv=";for(int z=0;m3[z];z++)pc(m3[z]);pc((char)('0'+(ppv&1)));const char* m4=" cr3=";for(int z=0;m4[z];z++)pc(m4[z]);for(int z=28;z>=0;z-=4){int d=(int)((cr3x>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}const char* m5=" wscur=";for(int z=0;m5[z];z++)pc(m5[z]);for(int z=44;z>=0;z-=4){int d=(int)((g_ws_pool_cur>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}pc(']');}}} /* round 122: investigating why amni_map_high's own on-demand backing for the wine per-process private region (0x40000000-0x58000000, where round 120's own confirmed bad address 0x44402000 lives) succeeds for generations 1-5 but not generation 6, per round 121's own finding that the address is INDEPENDENTLY, deterministically recomputed each generation (not inherited). Logs every call into this specific range: which generation, the requested va, whether amni_cr3_is_ppvm() (which branch this function takes) returns true/false, and the live g_ws_pool state. */
    if (!g_syscall_ctx || !g_syscall_ctx->bs || !pages) return -1;
    if (amni_cr3_is_ppvm()) { extern uint64_t g_ws_pool_cur,g_ws_pool_end; uint64_t pp=(g_ws_pool_cur+0xFFFull)&~0xFFFull, ln=pages*0x1000ull; if(g_ws_pool_cur&&pp+ln<=g_ws_pool_end){ g_ws_pool_cur=pp+ln; if(amni_map_phys(va,pp,pages)==0){ memset((void*)(uintptr_t)va,0,ln); return 0; } } } /* ppv: back from the reserved pool (general pool is exhausted on tight RAM); covers the overcommit #PF handler's lazy touches of huge PPVM reservations */
    efi_physical_address_t data = 0;
    if (amni_bs_ap(0, EfiLoaderData, pages, &data) == EFI_SUCCESS && data) { int rc = amni_map_phys(va, (uint64_t)data, pages); if (rc == 0) { memset((void*)(uintptr_t)va, 0, pages * 4096); return 0; } }
    /* contiguous alloc failed (OVMF is fragmented late in boot -> no 740KB-contiguous block even with physical free): map PAGE-BY-PAGE (1-page allocs always succeed) into the contiguous va. The va is contiguous; the backing physical may be scattered (mapping is per-page). Fixes the spawned ntdll.so whole-span mmap (185 pages). */
    for (uint64_t p = 0; p < pages; p++) { efi_physical_address_t d1 = 0; efi_status_t apst = amni_bs_ap(0, EfiLoaderData, 1, &d1); if (apst != EFI_SUCCESS || !d1) { extern uint64_t g_mh_pool_cur,g_mh_pool_end; uint64_t mhp=(g_mh_pool_cur+0xFFFull)&~0xFFFull; int viamh=0; if(g_mh_pool_cur&&mhp+0x1000ull<=g_mh_pool_end){ g_mh_pool_cur=mhp+0x1000ull; d1=(efi_physical_address_t)mhp; viamh=1; } /* round 126: SECOND-LEVEL fallback -- amni_bs_ap's own g_ws_pool source is exhausted (EFI_OUT_OF_RESOURCES); try the SEPARATE, dedicated g_mh_pool instead of failing outright. This pool never shares physical space with g_ws_pool (a genuinely separate efi_alloc reservation), so drawing from it here cannot disturb anything g_ws_pool's own OTHER consumers (lx_high_alloc's own primary path, chiefly) already rely on. */ if(!viamh){ extern int g_wine_test; static int mhf=0; if(g_wine_test&&mhf<20&&g_syscall_ctx&&g_syscall_ctx->ser_putc){mhf++;void(*pc)(char)=g_syscall_ctx->ser_putc;const char* m="[MH-FAIL1 va=";for(int z=0;m[z];z++)pc(m[z]);for(int z=44;z>=0;z-=4){int d=(int)((va>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}const char* m2=" apst=";for(int z=0;m2[z];z++)pc(m2[z]);for(int z=28;z>=0;z-=4){int d=(int)(((uint64_t)apst>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}pc(']');} return -1; } } int mprc = amni_map_phys(va + p * 0x1000ull, (uint64_t)d1, 1); if (mprc != 0) { extern int g_wine_test; static int mhf2=0; if(g_wine_test&&mhf2<20&&g_syscall_ctx&&g_syscall_ctx->ser_putc){mhf2++;void(*pc)(char)=g_syscall_ctx->ser_putc;const char* m="[MH-FAIL2 va=";for(int z=0;m[z];z++)pc(m[z]);for(int z=44;z>=0;z-=4){int d=(int)((va>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}const char* m2=" mprc=";for(int z=0;m2[z];z++)pc(m2[z]);for(int z=28;z>=0;z-=4){int d=(int)(((uint64_t)(int64_t)mprc>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}pc(']');} return -1; } memset((void*)(uintptr_t)(va + p * 0x1000ull), 0, 4096); }
    return 0;
}
/* --- full-VM copy-on-write fork: clone the current CR3's USER half (PML4[0..255]) sharing data
   pages copy-on-write; the kernel half (>=256) is shared as-is. Returns the child PML4 phys (child CR3),
   0 on failure. Writable leaf pages are marked read-only + COW (bit 9) in BOTH parent and child so the
   first write in either triggers amni_cow_fault() which copies the page. This is the general fork()
   needed to spawn wineserver as a concurrent process. (No refcounts yet -> minor page leak when a child
   execve's; functional for wine+wineserver.) */
int g_cow_mark_parent=0;
static uint64_t amni_cow_clone_table(uint64_t tbl, int level, uint64_t base_va) {
    extern uint64_t g_wine_img_base; /* round 166 (reapplying round 163's own reasoning, still correct): cutoff raised from a
       hardcoded 2GB to g_wine_img_base (~1.5TB) so a real per-thread stack in the "gap" between 2GB and g_wine_img_base gets
       its own independently-cloned PD/PDPT structure (not shared with the parent), which amni_uncow_range below now needs
       in order to safely split a huge PDE within it without also mutating the parent's own page tables. Both the gap and
       g_wine_img_base itself sit within the PML4 range amni_fork_cow_cr3 already recurses into (index<256), so this still
       doesn't touch the load-bearing sharing behavior for g_wine_img_base and above. */
    const uint64_t cow_cutoff = g_wine_img_base;
    efi_physical_address_t np = 0;
    if (amni_bs_ap(0, EfiLoaderData, 1, &np) != EFI_SUCCESS || !np) return 0;
    uint64_t* src = (uint64_t*)(uintptr_t)(tbl & 0x000FFFFFFFFFF000ull);
    uint64_t* dst = (uint64_t*)(uintptr_t)np; memset(dst, 0, 4096);
    uint64_t stride = 1ull << (12 + 9 * (level - 1));
    for (int i = 0; i < 512; i++) {
        uint64_t e = src[i];
        if (!(e & 1ull)) continue;
        uint64_t va = base_va + (uint64_t)i * stride;
        if (level > 1 && !(e & 0x80ull) && va < cow_cutoff) { uint64_t c = amni_cow_clone_table(e, level - 1, va); if (!c) return 0; dst[i] = (c & 0x000FFFFFFFFFF000ull) | (e & 0xFFFull); }
        else { /* COW wine's 4K user pages below cow_cutoff; cow_cutoff and above (the actual high wine-reserve region, plus
                  genuine kernel/identity addresses) stays SHARED RW so COW-forked children (wineserver etc.) automatically
                  see each other's allocations there without extra propagation. A huge PDE that reaches here (level>1, PS set)
                  is deliberately left shared, exactly as before -- amni_uncow_range below is where a specific stack window's
                  own huge page gets split, narrowly, not here (splitting broadly here previously regressed the standard
                  baseline by attempting to split the ENTIRE low-memory identity map, most of which is huge-mapped). */
            int cow = (level == 1) && (e & 2ull) && va >= 0x10000ull && va < cow_cutoff;
            if (cow) { uint64_t cw = (e & ~2ull) | 0x200ull; dst[i] = cw; if (g_cow_mark_parent) src[i] = cw; } else dst[i] = e;
        }
    }
    return np;
}
/* In the child PML4, replace COW (read-only) leaf pages over [va_lo,va_hi) with FRESH RW copies, so the
   child can write them without faulting. Used to un-COW the child's stack window -- there is no TSS/IST
   (TR=0), so the #PF handler would push onto a COW'd stack and nest; a fresh stack avoids that. */
static void amni_uncow_range(uint64_t pml4_phys, uint64_t va_lo, uint64_t va_hi) {
    for (uint64_t v = va_lo & ~0xFFFull; v < va_hi; v += 0x1000ull) {
        uint64_t* t = (uint64_t*)(uintptr_t)(pml4_phys & 0x000FFFFFFFFFF000ull);
        int idx[4] = { (int)((v>>39)&0x1ff), (int)((v>>30)&0x1ff), (int)((v>>21)&0x1ff), (int)((v>>12)&0x1ff) };
        int bad = 0;
        for (int lv = 0; lv < 3; lv++) {
            uint64_t e = t[idx[lv]];
            if (!(e & 1ull)) { bad = 1; break; }
            if (e & 0x80ull) {
                /* round 166: a 2MB huge PDE (round 164's own confirmed root cause -- e.g. backing a thread's own stack)
                   at this intermediate level. Split it into a real PT covering the same 2MB range so the walk can reach
                   individual 4K entries below it, reusing amni_cow_fault's own proven split pattern (same amni_cow_pool_page
                   allocator -- NOT amni_bs_ap, which can return low memory overlapping the very huge page being split, per
                   amni_cow_pool_page's own comment -- and the same RO+COW+US flag convention for the 511 non-target pages,
                   so any of THEM that later gets written also correctly COW-splits on-demand via the existing #PF path).
                   Only handles lv==2 (PD level) -- this CPU doesn't support 1GB pages (pdpe1gb, per an existing comment
                   on amni_cow_clone_table), so lv==1 (PDPT) with PS set shouldn't occur; bail safely rather than mis-split
                   with 2MB-specific math if it somehow ever does. Narrowly scoped to [va_lo,va_hi) (the caller's own stack
                   window, not the whole address space) -- an earlier, broader attempt at this same fix (splitting inside
                   amni_cow_clone_table's own general recursion) regressed the standard baseline by attempting to split the
                   entire low-memory identity map, most of which is huge-mapped and touched by every single fork call. */
                if (lv != 2) { bad = 1; break; }
                uint64_t hbase = e & 0x000FFFFFFFE00000ull, hfl = e & 0xFFFull;
                uint64_t ptfl = (hfl & ~0x80ull & ~0x2ull) | 0x200ull | 4ull;
                efi_physical_address_t ptp = amni_cow_pool_page(); if (!ptp) { bad = 1; break; }
                uint64_t* newpt = (uint64_t*)(uintptr_t)ptp;
                for (int j = 0; j < 512; j++) newpt[j] = (hbase + (uint64_t)j * 0x1000ull) | ptfl;
                t[idx[lv]] = (ptp & 0x000FFFFFFFFFF000ull) | ((hfl & ~0x80ull & ~0x200ull) | 2ull | 4ull);
                e = t[idx[lv]];
            }
            t = (uint64_t*)(uintptr_t)(e & 0x000FFFFFFFFFF000ull);
        }
        if (bad) continue;
        uint64_t* pte = &t[idx[3]]; uint64_t e = *pte; if (!(e & 1ull) || !(e & 0x200ull)) continue;
        efi_physical_address_t fp = 0; if (amni_bs_ap(0, EfiLoaderData, 1, &fp) != EFI_SUCCESS || !fp) continue;
        memcpy((void*)(uintptr_t)fp, (void*)(uintptr_t)(e & 0x000FFFFFFFFFF000ull), 4096);
        *pte = (fp & 0x000FFFFFFFFFF000ull) | ((e & 0xFFFull) & ~0x200ull) | 2ull;
    }
}
uint64_t amni_fork_cow_cr3(uint64_t stack_va) {
    if (!g_syscall_ctx || !g_syscall_ctx->bs) return 0;
    uint64_t cr3, cr0;
    __asm__ volatile("mov %%cr3,%0" : "=r"(cr3));
    __asm__ volatile("mov %%cr0,%0" : "=r"(cr0));
    __asm__ volatile("mov %0,%%cr0" :: "r"(cr0 & ~0x10000ull) : "memory");
    uint64_t* pml4 = (uint64_t*)(uintptr_t)(cr3 & 0x000FFFFFFFFFF000ull);
    efi_physical_address_t np = 0;
    if (amni_bs_ap(0, EfiLoaderData, 1, &np) != EFI_SUCCESS || !np) { __asm__ volatile("mov %0,%%cr0" :: "r"(cr0) : "memory"); return 0; }
    uint64_t* npml4 = (uint64_t*)(uintptr_t)np; memset(npml4, 0, 4096);
    int ok = 1;
    for (int i = 0; i < 512; i++) {
        uint64_t e = pml4[i];
        if (i < 256 && (e & 1ull)) { uint64_t c = amni_cow_clone_table(e, 3, (uint64_t)i << 39); if (!c) { ok = 0; npml4[i] = 0; } else npml4[i] = (c & 0x000FFFFFFFFFF000ull) | (e & 0xFFFull); }
        else npml4[i] = e;
    }
    if (ok && stack_va) amni_uncow_range(np, stack_va - 0x80000ull, stack_va + 0x10000ull); /* fresh 512KB-below + 64KB-above stack window for the child */
    if (ok && stack_va && g_cow_mark_parent) amni_uncow_range(cr3 & 0x000FFFFFFFFFF000ull, stack_va - 0x80000ull, stack_va + 0x10000ull); /* proper-COW (nested fork): keep the PARENT's stack RW so the #PF handler doesn't nest, while data/bss stay COW so parent post-fork writes don't leak into the child */
    if (g_syscall_ctx->ser_putc && stack_va) { /* DIAG: parent vs child read of [stack_va] -> localize the COW fidelity gap */
        uint64_t pv = *(volatile uint64_t*)(uintptr_t)stack_va, cv = 0xdead0;
        uint64_t* t = (uint64_t*)(uintptr_t)(np & 0x000FFFFFFFFFF000ull); int b=0;
        int ix[4] = {(int)((stack_va>>39)&0x1ff),(int)((stack_va>>30)&0x1ff),(int)((stack_va>>21)&0x1ff),(int)((stack_va>>12)&0x1ff)};
        for(int lv=0;lv<3;lv++){ uint64_t e=t[ix[lv]]; if(!(e&1ull)){cv=0xdead1;b=1;break;} if(e&0x80ull){ uint64_t pm=(lv==1)?0x3FFFFFFFull:0x1FFFFFull; cv=*(volatile uint64_t*)(uintptr_t)(((e&0x000FFFFFFFFFF000ull)&~pm)+(stack_va&pm)); b=2; break; } t=(uint64_t*)(uintptr_t)(e&0x000FFFFFFFFFF000ull); }
        if(!b){ uint64_t e=t[ix[3]]; if(!(e&1ull))cv=0xdead2; else cv=*(volatile uint64_t*)(uintptr_t)((e&0x000FFFFFFFFFF000ull)+(stack_va&0xFFFull)); }
        const char* m="[fkvfy pv="; for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]); for(int z=60;z>=0;z-=4){int d=(int)((pv>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));} const char* m2=" cv="; for(int z=0;m2[z];z++)g_syscall_ctx->ser_putc(m2[z]); for(int z=60;z>=0;z-=4){int d=(int)((cv>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));} const char* m3=" sv="; for(int z=0;m3[z];z++)g_syscall_ctx->ser_putc(m3[z]); for(int z=60;z>=0;z-=4){int d=(int)((stack_va>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));} const char* m4=" ok="; for(int z=0;m4[z];z++)g_syscall_ctx->ser_putc(m4[z]); g_syscall_ctx->ser_putc((char)('0'+(ok&1))); g_syscall_ctx->ser_putc(']');
    }
    __asm__ volatile("mov %0,%%cr0" :: "r"(cr0) : "memory");
    if (g_cow_mark_parent) { __asm__ volatile("mov %0,%%cr3" :: "r"(cr3) : "memory"); g_cow_mark_parent = 0; } /* proper-COW: parent leaf PTEs were COW-marked in-place -> flush TLB so parent's writes now fault+copy */
    return ok ? np : 0;
}
/* per-process VM keystone: a fresh CR3 with the kernel half (PML4[256..511]) shared + an EMPTY user half
   (PML4[0..255]). A Linux process exec'd into this gets its OWN independent virtual->physical user AS, so
   multiple wine instances can each reserve the SAME low virtual range backed by DIFFERENT physical
   (amni_map_high maps mmap'd pages non-identity into the current CR3). Returns the new PML4 phys, 0 on fail. */
uint64_t amni_new_user_cr3(void) {
    if (!g_syscall_ctx || !g_syscall_ctx->bs) return 0;
    uint64_t cr3, cr0;
    __asm__ volatile("mov %%cr3,%0" : "=r"(cr3));
    __asm__ volatile("mov %%cr0,%0" : "=r"(cr0));
    __asm__ volatile("mov %0,%%cr0" :: "r"(cr0 & ~0x10000ull) : "memory");
    uint64_t* pml4 = (uint64_t*)(uintptr_t)(cr3 & 0x000FFFFFFFFFF000ull);
    efi_physical_address_t np = 0;
    if (amni_bs_ap(0, EfiLoaderData, 1, &np) != EFI_SUCCESS || !np) { __asm__ volatile("mov %0,%%cr0" :: "r"(cr0) : "memory"); return 0; }
    uint64_t* npml4 = (uint64_t*)(uintptr_t)np;
    for (int i = 0; i < 512; i++) npml4[i] = pml4[i]; /* share EVERYTHING (kernel+EFI+page-tables live in PML4[0]'s 2-4GB PDPTs) */
    /* carve wine's user region in PDPT[1] (virtual 1-2GB). Earlier this BLANKED entry[1] entirely, but VBox-EFI
       loads the RUNNING kernel/firmware/pool/stack INTO 1-2GB (code 0x6E.., pool 0x5C.., GDT/IDT/fw/stack 0x7B-0x7F)
       -> blanking it unmaps the kernel and the mov cr3 #PFs. Instead: clone/split PDPT[1]'s PD and blank ONLY the LOW
       half (PD<192 = 0x40000000-0x57FFFFFF = wine's per-process region, mapped on demand via amni_map_high) while
       PRESERVING the top (PD>=192 = 0x58000000-0x7FFFFFFF = kernel+firmware). Handles a 1GB huge PDPT entry by
       re-emitting 2MB identity entries for the preserved range. */
    if (pml4[0] & 1) {
        efi_physical_address_t pp = 0;
        if (amni_bs_ap(0, EfiLoaderData, 1, &pp) == EFI_SUCCESS && pp) {
            uint64_t* opdpt = (uint64_t*)(uintptr_t)(pml4[0] & 0x000FFFFFFFFFF000ull);
            uint64_t* npdpt = (uint64_t*)(uintptr_t)pp;
            for (int i = 0; i < 512; i++) npdpt[i] = opdpt[i];
            { extern uint64_t g_wine_img_base; if (g_wine_img_base) { /* wine reserve (2-3GB) map: this CPU lacks pdpe1gb (CPUID.80000001:EDX[26]=0), so a 1GB huge page here (PS at PDPT level) is a RESERVED bit -> RSVD #PF on every reserve access. Instead CLONE OVMF's honored 2MB-page PD (opdpt[2], which already maps the reserve since it was allocated via OVMF) into a private page and set US on each present entry so ring-3 walks aren't blocked. 2MB pages (PS at PD level) ARE supported. */
              efi_physical_address_t p2=0;
              if(amni_bs_ap(0,EfiLoaderData,1,&p2)==EFI_SUCCESS && p2){
                uint64_t* npd2=(uint64_t*)(uintptr_t)p2;
                uint64_t* opd2=(uint64_t*)(uintptr_t)(opdpt[2]&0x000FFFFFFFFFF000ull);
                for(int i=0;i<512;i++){ uint64_t e=opd2[i]; if(e&1) e|=0x4ull; npd2[i]=e; }
                npdpt[2]=(p2&0x000FFFFFFFFFF000ull)|0x07ull;
              }
            } } /* wine near-null fix: force PDPT[2] (2-3GB, the wine reserve) to a 1GB IDENTITY huge page (US+RW) in every wine ppvm CR3. ld-musl's ring-3 GOT relocations then reach the SAME physical wine reads -> relocations stick -> no unrelocated near-null jump. MUST be a huge page: a freshly-built PD here is NOT honored on walk under VBox/VT-x (proven: an all-US identity PD with the same mapping still left the GOT unrelocated, only the 1GB huge entry works). Wine-test-only (g_wine_img_base set only in preload). */
            if ((opdpt[0] & 1) && !(opdpt[0] & 0x80)) { /* clone the 0-1GB PD PRIVATE + set US: wine's low-2MB access (0x7ffff) walks PDPT[0][0] here. PD[0] stays RW-supervisor so the COW splits it PRIVATE in THIS clone (not the shared boot PD -> no corruption), and the upper entry gets US so a ring-3 walk isn't blocked at a supervisor level. */
                efi_physical_address_t p0 = 0;
                if (amni_bs_ap(0, EfiLoaderData, 1, &p0) == EFI_SUCCESS && p0) {
                    uint64_t* npd0 = (uint64_t*)(uintptr_t)p0; uint64_t* opd0 = (uint64_t*)(uintptr_t)(opdpt[0] & 0x000FFFFFFFFFF000ull);
                    for (int i = 0; i < 512; i++) npd0[i] = opd0[i];
                    if ((npd0[0] & 1ull) && (npd0[0] & 0x80ull)) { /* PD[0] = VA 0-0x1FFFFF as a single PRESENT 2MB huge identity page (physical base 0) -> a wine null-pointer bug (jmp/deref through an unresolved 0 pointer) silently executes/reads/writes raw physical memory at address 0 instead of faulting, producing exactly the confusing near-null-jump crashes seen at RIP~0x6/0x37e. SPLIT into a private 4K page table so VA 0x0-0xFFF (the actual null-guard page) is NOT PRESENT (a real null deref correctly #PFs -> our existing kill/reexec path), while VA 0x1000-0x1FFFFF (incl. 0x7ffff, needed by the v3.624 low-2MB fix) stays identity-mapped exactly as before. */
                        efi_physical_address_t pt0 = 0;
                        if (amni_bs_ap(0, EfiLoaderData, 1, &pt0) == EFI_SUCCESS && pt0) {
                            uint64_t* npt0 = (uint64_t*)(uintptr_t)pt0; uint64_t hf0 = npd0[0] & 0xFFFull;
                            for (int j = 0; j < 512; j++) npt0[j] = (j == 0) ? 0ull : (((uint64_t)j * 0x1000ull) | (hf0 & ~0x80ull));
                            npd0[0] = (pt0 & 0x000FFFFFFFFFF000ull) | (hf0 & ~0x80ull);
                        }
                    }
                    npdpt[0] = (p0 & 0x000FFFFFFFFFF000ull) | (opdpt[0] & 0xFFFull) | 4ull;
                }
            }
            if (opdpt[1] & 1) {
                efi_physical_address_t pdp = 0;
                if (amni_bs_ap(0, EfiLoaderData, 1, &pdp) == EFI_SUCCESS && pdp) {
                    uint64_t* npd = (uint64_t*)(uintptr_t)pdp;
                    int huge = (opdpt[1] & 0x80) ? 1 : 0;
                    uint64_t* opd = huge ? 0 : (uint64_t*)(uintptr_t)(opdpt[1] & 0x000FFFFFFFFFF000ull);
                    uint64_t hf = opdpt[1] & 0xFFFull;
                    for (int i = 0; i < 512; i++) npd[i] = (i < 192) ? 0 : (huge ? ((0x40000000ull + (uint64_t)i * 0x200000ull) | hf) : opd[i]);
                    npdpt[1] = (pdp & 0x000FFFFFFFFFF000ull) | 0x3;
                }
            }
            npml4[0] = (pp & 0x000FFFFFFFFFF000ull) | (pml4[0] & 0xFFFull) | 4ull; /* US: PML4[0] (0-512GB) covers wine's range; lower levels still gate the kernel (0x58-0x80 stays supervisor), so ring-3 reaches only its own low/user pages */
        }
    }
    __asm__ volatile("mov %0,%%cr0" :: "r"(cr0) : "memory");
    amni_ppvm_cr3_register(np);
    return np;
}
void amni_dump_pml4(void){
    if(!g_syscall_ctx||!g_syscall_ctx->ser_putc) return;
    void(*sp)(char)=g_syscall_ctx->ser_putc;
    uint64_t cr3; __asm__ volatile("mov %%cr3,%0":"=r"(cr3));
    uint64_t* pml4=(uint64_t*)(uintptr_t)(cr3&0x000FFFFFFFFFF000ull);
    const char* m="\n[MM pml4 "; while(*m)sp(*m++);
    for(int i=0;i<6;i++){ sp('P');sp("012345"[i]);sp('='); for(int z=60;z>=0;z-=4)sp("0123456789abcdef"[(pml4[i]>>z)&0xf]); sp(' '); }
    if(pml4[0]&1){ uint64_t* pd=(uint64_t*)(uintptr_t)(pml4[0]&0x000FFFFFFFFFF000ull); m="| pdpt0[0-7]: "; while(*m)sp(*m++); for(int i=0;i<8;i++){ sp("01234567"[i]);sp(':'); for(int z=60;z>=0;z-=4)sp("0123456789abcdef"[(pd[i]>>z)&0xf]); sp(' '); } }
    sp(']');sp('\n');
}
void amni_ppvm_selftest(void){
    if(!g_syscall_ctx||!g_syscall_ctx->ser_putc) return;
    void(*sp)(char)=g_syscall_ctx->ser_putc; const char* m;
    uint64_t orig; __asm__ volatile("mov %%cr3,%0":"=r"(orig));
    uint64_t va=0x60000000ull; /* 1.5GB, inside wine's PDPT[1] (blanked per-process) */
    uint64_t a=amni_new_user_cr3(); if(!a){ m="[PPVM cr3a FAIL]\n"; while(*m)sp(*m++); return; }
    __asm__ volatile("mov %0,%%cr3"::"r"(a):"memory");
    if(amni_map_high(va,1)!=0){ __asm__ volatile("mov %0,%%cr3"::"r"(orig):"memory"); m="[PPVM map-a FAIL]\n"; while(*m)sp(*m++); return; }
    *(volatile uint32_t*)(uintptr_t)va=0xaaaa1111u;
    uint64_t b=amni_new_user_cr3(); if(!b){ __asm__ volatile("mov %0,%%cr3"::"r"(orig):"memory"); m="[PPVM cr3b FAIL]\n"; while(*m)sp(*m++); return; }
    __asm__ volatile("mov %0,%%cr3"::"r"(b):"memory");
    if(amni_map_high(va,1)!=0){ __asm__ volatile("mov %0,%%cr3"::"r"(orig):"memory"); m="[PPVM map-b FAIL]\n"; while(*m)sp(*m++); return; }
    *(volatile uint32_t*)(uintptr_t)va=0xbbbb2222u;
    uint32_t vb=*(volatile uint32_t*)(uintptr_t)va;
    __asm__ volatile("mov %0,%%cr3"::"r"(a):"memory");
    uint32_t vaa=*(volatile uint32_t*)(uintptr_t)va;
    __asm__ volatile("mov %0,%%cr3"::"r"(orig):"memory");
    m=(vb==0xbbbb2222u&&vaa==0xaaaa1111u)?"[PPVM SELFTEST PASS per-process isolation works":"[PPVM SELFTEST FAIL";
    while(*m)sp(*m++); m=" vb="; while(*m)sp(*m++); for(int z=28;z>=0;z-=4)sp("0123456789abcdef"[(vb>>z)&0xf]); m=" va="; while(*m)sp(*m++); for(int z=28;z>=0;z-=4)sp("0123456789abcdef"[(vaa>>z)&0xf]); sp(']'); sp('\n');
}
/* COW write-protection fault: present + write to a COW-marked (bit 9) page -> copy + remap RW in the
   faulting CR3. Returns 1 if handled. */
uint64_t g_flt_rip=0, g_flt_rip_ptr=0, g_flt_rsp=0;
uint64_t g_isr_entry_n=0; /* round 72: truly-unconditional counter, incremented at the very top of amni_lazy_pf (before even g_reent) -- lets us detect whether a SECOND #PF (or any other IST1-routed exception) fired and clobbered the shared g_flt_rip/g_pf_* globals in between this invocation's own entry and its later use of g_flt_rip in the mov-store-emulator block. */
uint64_t g_pf_rax=0,g_pf_rcx=0,g_pf_rsi=0,g_pf_rdi=0,g_pf_rbx=0,g_pf_rdx=0;
uint64_t g_pf_cr2_veryearly=0; /* round 124: %cr2 read as the VERY FIRST instruction of amni_lazy_pf_isr, via a safe push/pop-%rax borrow, before any of the other diagnostic captures or the push sequence run -- tests whether a nested #PF during the later push sequence (before the existing "mov %cr2,%rdi" at its own, later position) can overwrite the hardware %cr2 register before the cr2 PARAMETER passed to amni_lazy_pf is ever read, even though g_flt_rip/g_pf_rax (both stack-based, captured from the already-pushed frame) remain correct regardless */
uint64_t g_pf_rbp=0,g_pf_r8=0,g_pf_r9=0,g_pf_r10=0,g_pf_r11=0,g_pf_r12=0,g_pf_r13=0,g_pf_r14=0,g_pf_r15=0;
uint8_t g_xmm_save[512] __attribute__((aligned(16)));
/* TCG-only workaround: QEMU TCG mis-faults a 16-byte SSE store (movups/movaps) to a writable page (a regular mov to the same VA succeeds). On real silicon this fault never occurs. When it does, emulate the store: write the saved xmm reg to the dest + advance RIP past the instruction. */
static int amni_cow_fault(uint64_t cr2);
/* LOAD emulator (mov reg,[mem], opcode 0x8B): mirrors amni_emulate_sse_store but for the load direction --
   read cr2 with WP off, write the value into the destination register's PUSHED stack slot (see
   amni_lazy_pf_isr's prologue) so it survives the ISR's pop+iretq epilogue, exactly how g_flt_rip_ptr
   already patches the pushed RIP. Only rax/rcx/rdx/rsi/rdi/r8-r11/rbp are ever pushed there and thus
   patchable; rbx/rsp/r12-r15 are diagnostic-only globals never restored before iretq, so a load
   targeting one of those is refused rather than silently doing nothing. */
static int amni_emulate_gpr_load(uint64_t cr2) {
    uint8_t* ip=(uint8_t*)(uintptr_t)g_flt_rip;
    { static int gld=0; if(gld++<60 && g_syscall_ctx && g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[GLD cr2="; for(int z=0;m[z];z++)pc(m[z]); for(int z=44;z>=0;z-=4){int dd=(int)((cr2>>z)&0xf);pc((char)(dd<10?'0'+dd:'a'+dd-10));} const char* r2=" rip="; for(int z=0;r2[z];z++)pc(r2[z]); for(int z=44;z>=0;z-=4){int dd=(int)((g_flt_rip>>z)&0xf);pc((char)(dd<10?'0'+dd:'a'+dd-10));} const char* pp=" ripptr="; for(int z=0;pp[z];z++)pc(pp[z]); for(int z=44;z>=0;z-=4){int dd=(int)((g_flt_rip_ptr>>z)&0xf);pc((char)(dd<10?'0'+dd:'a'+dd-10));} const char* ib=" b="; for(int z=0;ib[z];z++)pc(ib[z]); amni_safe_dump(g_flt_rip,4,pc); pc(']'); } }
    if(!ip || !g_flt_rip_ptr) return 0;
    int p=0, o16=0, rexW=0, rexR=0;
    while(ip[p]==0x66||ip[p]==0x67||ip[p]==0xF2||ip[p]==0xF3){ if(ip[p]==0x66)o16=1; p++; }
    if((ip[p]&0xF0)==0x40){ rexW=(ip[p]>>3)&1; rexR=(ip[p]>>2)&1; p++; }
    if(ip[p]!=0x8B) return 0; p++;
    uint8_t mr=ip[p]; p++; int mod=mr>>6, rm=mr&7;
    if(mod==3) return 0;
    if(rm==4) p++; /* SIB */
    if(mod==1) p+=1; else if(mod==2) p+=4; else if(mod==0 && rm==5) p+=4; else if(mod==0 && rm==4 && (ip[p-1]&7)==5) p+=4; /* disp */
    int size=(o16?2:(rexW?8:4));
    int reg=((mr>>3)&7)+(rexR?8:0);
    static const int16_t off[16]={-24,-32,-40,999,999,-16,-48,-56,-64,-72,-80,-88,999,999,999,999}; /* rax,rcx,rdx,rbx(x),rsp(x),rbp,rsi,rdi,r8,r9,r10,r11,r12-15(x) */
    if(off[reg]==999) return 0;
    uint64_t c0; __asm__ volatile("mov %%cr0,%0":"=r"(c0)); __asm__ volatile("mov %0,%%cr0"::"r"(c0&~0x10000ull):"memory");
    uint64_t val=0;
    if(size==2)val=*(volatile uint16_t*)(uintptr_t)cr2; else if(size==4)val=*(volatile uint32_t*)(uintptr_t)cr2; else val=*(volatile uint64_t*)(uintptr_t)cr2;
    __asm__ volatile("mov %0,%%cr0"::"r"(c0):"memory");
    uint64_t* slot=(uint64_t*)(uintptr_t)(g_flt_rip_ptr+(int64_t)off[reg]);
    uint64_t oldv=*slot; uint64_t mask=(size==2)?0xFFFFull:(size==4)?0xFFFFFFFFull:~0ull;
    *slot=(oldv & ~mask) | (val & mask);
    *(uint64_t*)(uintptr_t)g_flt_rip_ptr = g_flt_rip + (uint64_t)p;
    return 1;
}
/* CMP r/m,imm8 emulator (opcode 0x83 /7, sign-extended imm8): the same VBox guest-access quirk also hits
   plain memory-operand compares (wine's own null/version-check style code), which don't write a register
   at all -- they just read cr2 and set RFLAGS. RFLAGS lives on the CPU-pushed interrupt frame at
   g_flt_rip_ptr+16 (RIP is at +88 from the post-push rsp per amni_lazy_pf_isr, RFLAGS at +104 -- diff +16),
   so patch it there the same way g_flt_rip_ptr already patches RIP. Only handles reg==7 (CMP); other
   Group-1 ops (ADD/OR/ADC/SBB/AND/SUB/XOR) would also need their destination WRITTEN back to memory,
   which the quirk would presumably also block -- not yet needed/implemented. */
static int amni_emulate_cmp83(uint64_t cr2) {
    uint8_t* ip=(uint8_t*)(uintptr_t)g_flt_rip; if(!ip || !g_flt_rip_ptr) return 0;
    int p=0, o16=0, rexW=0;
    while(ip[p]==0x66||ip[p]==0x67||ip[p]==0xF2||ip[p]==0xF3){ if(ip[p]==0x66)o16=1; p++; }
    if((ip[p]&0xF0)==0x40){ rexW=(ip[p]>>3)&1; p++; }
    if(ip[p]!=0x83) return 0; p++;
    uint8_t mr=ip[p]; p++; int mod=mr>>6, reg=(mr>>3)&7, rm=mr&7;
    if(mod==3 || reg!=7) return 0;
    if(rm==4) p++; /* SIB */
    if(mod==1) p+=1; else if(mod==2) p+=4; else if(mod==0 && rm==5) p+=4; else if(mod==0 && rm==4 && (ip[p-1]&7)==5) p+=4; /* disp */
    int size=(o16?2:(rexW?8:4));
    int8_t imm8=(int8_t)ip[p]; p+=1;
    uint64_t c0; __asm__ volatile("mov %%cr0,%0":"=r"(c0)); __asm__ volatile("mov %0,%%cr0"::"r"(c0&~0x10000ull):"memory");
    uint64_t a=0;
    if(size==2)a=*(volatile uint16_t*)(uintptr_t)cr2; else if(size==4)a=*(volatile uint32_t*)(uintptr_t)cr2; else a=*(volatile uint64_t*)(uintptr_t)cr2;
    __asm__ volatile("mov %0,%%cr0"::"r"(c0):"memory");
    uint64_t mask=(size==2)?0xFFFFull:(size==4)?0xFFFFFFFFull:~0ull;
    uint64_t av=a&mask, bv=(uint64_t)(int64_t)imm8&mask, res=(av-bv)&mask;
    int signbit=(size==2)?15:(size==4)?31:63;
    int cf=(av<bv)?1:0, zf=(res==0)?1:0, sf=(int)((res>>signbit)&1), of=(int)(((av^bv)&(av^res))>>signbit)&1;
    int pf; { uint8_t lb=(uint8_t)res; int cnt=0; for(int k=0;k<8;k++) if((lb>>k)&1) cnt++; pf=(cnt%2==0)?1:0; }
    uint64_t* flp=(uint64_t*)(uintptr_t)(g_flt_rip_ptr+16);
    *flp=(*flp & ~0x8C5ull) | (uint64_t)cf | ((uint64_t)pf<<2) | ((uint64_t)zf<<6) | ((uint64_t)sf<<7) | ((uint64_t)of<<11);
    *(uint64_t*)(uintptr_t)g_flt_rip_ptr = g_flt_rip + (uint64_t)p;
    { static int cmpn=0; cmpn++; if(cmpn<=4 && g_syscall_ctx && g_syscall_ctx->ser_putc){ const char* m="\n[CMP83-SYSHIST-SNAPSHOT n="; for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]); g_syscall_ctx->ser_putc((char)('0'+cmpn)); g_syscall_ctx->ser_putc(']'); extern void amni_lx_dump_syshist(void); amni_lx_dump_syshist(); } }
    return 1;
}
static int amni_emulate_sse_store(uint64_t cr2, uint64_t* pte) {
    if (!pte || (*pte & 1ull)==0 || (*pte & 2ull)==0) return 0; /* present + writable only */
    const uint8_t* ip = (const uint8_t*)(uintptr_t)g_flt_rip; if (!ip) return 0;
    int i=0, rexR=0;
    while (ip[i]==0x66||ip[i]==0xF2||ip[i]==0xF3) i++;
    if ((ip[i]&0xF0)==0x40){ if(ip[i]&4) rexR=8; i++; }
    if (ip[i]!=0x0F) return 0; i++;
    uint8_t opc=ip[i]; i++;
    if (opc!=0x11 && opc!=0x29) return 0; /* movups/movaps [mem],xmm store */
    uint8_t modrm=ip[i]; i++;
    int mod=modrm>>6, reg=((modrm>>3)&7)+rexR, rm=modrm&7;
    if (mod==3) return 0; /* reg->reg, not a memory store */
    if (rm==4) i++; /* SIB */
    if (mod==1) i+=1; else if (mod==2) i+=4; else if (mod==0 && rm==5) i+=4; /* disp */
    if (((cr2 + 15ull) & ~0xFFFull) != (cr2 & ~0xFFFull)) amni_cow_fault((cr2 & ~0xFFFull) + 0x1000ull); /* the 16-byte XMM store SPANS into the next page (cr2 near a page boundary). The faulting page was just COW'd RW, but the next page is still RO+COW (one of the huge-split's 511 pages) -> this memcpy would nested-fault writing it. COW it first so the write completes in one shot. */
    memcpy((void*)(uintptr_t)cr2, &g_xmm_save[160+reg*16], 16);
    if (g_flt_rip_ptr) *(uint64_t*)(uintptr_t)g_flt_rip_ptr = g_flt_rip + (uint64_t)i;
    return 1;
}
static uint64_t amni_zp_pool_page(void) { /* round 127: page-table STRUCTURE / private-copy allocator for the zero-page fallback path, drawing from the small dedicated g_zp_pool -- used once g_ws_pool (and g_mh_pool) are already fully spent, which is exactly when amni_map_zero_ro's own fallback gets reached. */
    extern uint64_t g_zp_pool_cur, g_zp_pool_end;
    if (!g_zp_pool_cur) return 0;
    uint64_t pp = (g_zp_pool_cur + 0xFFFull) & ~0xFFFull;
    if (pp + 0x1000ull > g_zp_pool_end) return 0;
    g_zp_pool_cur = pp + 0x1000ull;
    return pp;
}
static uint64_t amni_cow_pool_page(void) {
    /* COW page allocator: draw a 4KB page DIRECTLY from g_ws_pool, never entering OVMF allocate_pages
       (amni_bs_ap enters OVMF when cur==boot, returning LOW ~0x1000 pages that overlap the low-2MB huge
       page the COW splits -> self-corruption / not-present NEST-PF). Applies the 0x40-0x58 skip. 0 if full. */
    extern uint64_t g_ws_pool_cur, g_ws_pool_end;
    if (g_ws_pool_cur) {
        uint64_t pp = (g_ws_pool_cur + 0xFFFull) & ~0xFFFull;
        if (pp < 0x58000000ull && pp + 0x1000ull > 0x40000000ull) pp = 0x58000000ull;
        if (pp + 0x1000ull <= g_ws_pool_end) { g_ws_pool_cur = pp + 0x1000ull; return pp; }
    }
    return amni_zp_pool_page(); /* round 127: g_ws_pool exhausted (now a real, reachable case once a big zero-mapped scan region starts taking writes) -- fall back to the zp pool rather than failing the COW-split outright. */
}
static int amni_cow_fault(uint64_t cr2) {
    uint64_t cr3; __asm__ volatile("mov %%cr3,%0" : "=r"(cr3));
    uint64_t* t = (uint64_t*)(uintptr_t)(cr3 & 0x000FFFFFFFFFF000ull);
    uint64_t v = cr2; int idx[4] = { (int)((v>>39)&0x1ff), (int)((v>>30)&0x1ff), (int)((v>>21)&0x1ff), (int)((v>>12)&0x1ff) };
    uint64_t* pte = 0; int hlv = -1;
    for (int lv = 0; lv < 4; lv++) { uint64_t e = t[idx[lv]]; if (!(e & 1ull)) return 0; if (lv == 3) { pte = &t[idx[lv]]; break; } if (e & 0x80ull) { pte = &t[idx[lv]]; hlv = lv; break; } t = (uint64_t*)(uintptr_t)(e & 0x000FFFFFFFFFF000ull); }
    /* Try the software load/store emulators FIRST, before any COW-split machinery: the documented VBox
       guest-store quirk on preserved-region pages (see amni_emulate_sse_store's comment) faults EVEN ON
       a genuinely present+writable page (no WP/COW involved at all) -- a real 2MB-huge COW split (below)
       would not fix that, since the resulting page is still hit by the same quirk. This also covers the
       err-bits-disagree-with-reality case where a LOAD gets reported with a write-looking error code. */
    if (amni_emulate_sse_store(cr2, pte)) return 1;
    if (amni_emulate_gpr_load(cr2)) return 1;
    if (amni_emulate_cmp83(cr2)) return 1;
    if (hlv != 2 && (!pte || !(*pte & 0x200ull))) {
        /* non-huge no-COW page: if present but not RW+US (RO or supervisor) and a non-boot (wine) CR3
           write faulted on it, give it a PRIVATE RW-user copy so the write sticks instead of emulating
           every store forever. Gated on a non-boot CR3 (g_lx_fw_cr3 set only during the wine test) so the
           boot/default CR3 is untouched. RW+US pages (the QEMU-TCG OVMF SSE-store bug) skip + emulate. */
        extern uint64_t g_lx_fw_cr3;
        if (pte && (*pte & 1ull) && ((*pte & 6ull) != 6ull) && cr2 >= 0x10000ull && cr2 < 0x800000000000ull
            && g_lx_fw_cr3 && (cr3 & 0x000FFFFFFFFFF000ull) != (g_lx_fw_cr3 & 0x000FFFFFFFFFF000ull)) {
            efi_physical_address_t np2 = amni_cow_pool_page();
            if (np2) {
                memcpy((void*)(uintptr_t)np2, (void*)(uintptr_t)((*pte) & 0x000FFFFFFFFFF000ull), 4096);
                uint64_t cr0b; __asm__ volatile("mov %%cr0,%0" : "=r"(cr0b)); __asm__ volatile("mov %0,%%cr0" :: "r"(cr0b & ~0x10000ull) : "memory");
                *pte = (np2 & 0x000FFFFFFFFFF000ull) | ((*pte & 0xFFFull & ~0x200ull) | 6ull); /* present|RW|US, no COW */
                __asm__ volatile("mov %0,%%cr0" :: "r"(cr0b) : "memory");
                __asm__ volatile("invlpg (%0)" :: "r"(v) : "memory");
                return 1;
            }
        }
        if (amni_emulate_sse_store(cr2, pte)) return 1;
        if (amni_emulate_gpr_load(cr2)) return 1;
        return 0;
    }
    if (hlv == 2) { /* 2MB HUGE-PAGE COW: split the PDE into a 4KB page table (the other 511 pages stay COW/RO pointing at the original 2MB), then COW the faulting 4KB into a private RW copy. The old code copied 4KB but kept the 2MB huge bit -> corruption. */
        uint64_t hbase = (*pte) & 0x000FFFFFFFE00000ull, hfl = (*pte) & 0xFFFull, ptfl = (hfl & ~0x80ull & ~0x2ull) | 0x200ull | 4ull; /* the 511 non-faulting split pages: drop huge bit, FORCE RO+COW+US so a later ring-3 write to one of them COWs it privately (was sharing the original RW low-2MB identity -> corruption / or RW-supervisor -> ring-3 re-fault loop) */
        efi_physical_address_t ptp = amni_cow_pool_page(); if (!ptp) return 0;
        uint64_t* npt = (uint64_t*)(uintptr_t)ptp; for (int i = 0; i < 512; i++) npt[i] = (hbase + (uint64_t)i*0x1000ull) | ptfl;
        int pti = idx[3]; efi_physical_address_t np = amni_cow_pool_page(); if (!np) return 0;
        memcpy((void*)(uintptr_t)np, (void*)(uintptr_t)(hbase + (uint64_t)pti*0x1000ull), 4096);
        npt[pti] = (np & 0x000FFFFFFFFFF000ull) | ((ptfl & ~0x200ull) | 2ull); /* faulting page: present|RW|US, no COW */
        uint64_t cr0; __asm__ volatile("mov %%cr0,%0" : "=r"(cr0)); __asm__ volatile("mov %0,%%cr0" :: "r"(cr0 & ~0x10000ull) : "memory");
        *pte = (ptp & 0x000FFFFFFFFFF000ull) | ((hfl & ~0x80ull & ~0x200ull) | 2ull | 4ull); /* PDE -> PT, present|RW|US, no huge, no COW (US was missing -> ring-3 fault loop) */
        __asm__ volatile("mov %0,%%cr0" :: "r"(cr0) : "memory");
        __asm__ volatile("invlpg (%0)" :: "r"(v) : "memory");
        return 1;
    }
    efi_physical_address_t np = amni_cow_pool_page(); if (!np) return 0;
    memcpy((void*)(uintptr_t)np, (void*)(uintptr_t)((*pte) & 0x000FFFFFFFFFF000ull), 4096);
    uint64_t cr0; __asm__ volatile("mov %%cr0,%0" : "=r"(cr0)); __asm__ volatile("mov %0,%%cr0" :: "r"(cr0 & ~0x10000ull) : "memory");
    *pte = (np & 0x000FFFFFFFFFF000ull) | ((*pte & 0xFFFull) & ~0x200ull) | 2ull | 4ull; /* present|RW|US (force US: a ring-3 COW write must land on a user-accessible page) */
    __asm__ volatile("mov %0,%%cr0" :: "r"(cr0) : "memory");
    __asm__ volatile("invlpg (%0)" :: "r"(v) : "memory");
    return 1;
}
/* --- demand-paging / overcommit for huge sparse anon mmaps (wine's 32GB view-block etc.) ---
   A huge anonymous RW mmap is relocated to a fresh HIGH vaddr (>1TB, beyond RAM) and recorded as a
   lazy region; it returns UNBACKED. A #PF whose CR2 is in a lazy region maps one page on demand. */
static struct { uint64_t base, end; } g_lazy[32]; static int g_lazy_n = 0; static uint64_t g_lazy_bump = 0x200000000ull;
uint64_t g_ovmf_pf_handler = 0;
unsigned long g_lazy_faults = 0;
int g_lazy_pfdiag=0;
/* On a not-present fault inside a forked CHILD CR3, replicate the BOOT CR3's real mapping for the same VA
   (the firmware/OVMF working set + Boot-Services pool buffers OVMF allocates during an execve load aren't in
   the child's COW snapshot -> mapping a BLANK page corrupts OVMF's own structures). Only acts in a non-boot
   CR3 and only if the VA is actually mapped in the boot CR3; else the caller falls back to a fresh page. */
extern uint64_t g_lx_fw_cr3;
static uint64_t* mfb_child_table(uint64_t* parent, int idx) {
    if (parent[idx] & 0x80ull) return 0;
    if (!(parent[idx] & 1ull)) { efi_physical_address_t t=0; if (amni_bs_ap(0,EfiLoaderData,1,&t)!=EFI_SUCCESS||!t) return 0; memset((void*)(uintptr_t)t,0,4096); parent[idx]=(t&0x000FFFFFFFFFF000ull)|7ull; }
    return (uint64_t*)(uintptr_t)(parent[idx]&0x000FFFFFFFFFF000ull);
}
static void mfb_trc(uint64_t va, int stage, uint64_t be) { static int n=0; if(n>=20 || va<0x80000000ull || va>=0x90000000ull || !g_syscall_ctx || !g_syscall_ctx->ser_putc) return; n++; void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[MFB-TRC va="; for(int z=0;m[z];z++)pc(m[z]); for(int z=28;z>=0;z-=4){int d=(int)((va>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m3=" stage="; for(int z=0;m3[z];z++)pc(m3[z]); pc((char)('0'+stage)); const char* m2=" be="; for(int z=0;m2[z];z++)pc(m2[z]); for(int z=60;z>=0;z-=4){int d=(int)((be>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); }
static int amni_map_from_boot(uint64_t va) {
    uint64_t cur; __asm__ volatile("mov %%cr3,%0":"=r"(cur));
    uint64_t boot = g_lx_fw_cr3 & 0x000FFFFFFFFFF000ull;
    if (!boot || (cur & 0x000FFFFFFFFFF000ull) == boot) { mfb_trc(va,0,boot); return -1; }
    int i4=(va>>39)&0x1ff,i3=(va>>30)&0x1ff,i2=(va>>21)&0x1ff,i1=(va>>12)&0x1ff;
    uint64_t* bt=(uint64_t*)(uintptr_t)boot; uint64_t be=bt[i4]; if(!(be&1ull)) { mfb_trc(va,4,be); return -1; }
    bt=(uint64_t*)(uintptr_t)(be&0x000FFFFFFFFFF000ull); be=bt[i3]; if(!(be&1ull)) { mfb_trc(va,3,be); return -1; }
    uint64_t pa, fl;
    if (be & 0x80ull) { pa=(be&0x000FFFFFC0000000ull)|(va&0x3FFFF000ull); fl=be&0xFFFull; }
    else { bt=(uint64_t*)(uintptr_t)(be&0x000FFFFFFFFFF000ull); be=bt[i2]; if(!(be&1ull)) { mfb_trc(va,2,be); return -1; }
        if (be & 0x80ull) { pa=(be&0x000FFFFFFFE00000ull)|(va&0x1FF000ull); fl=be&0xFFFull; }
        else { bt=(uint64_t*)(uintptr_t)(be&0x000FFFFFFFFFF000ull); be=bt[i1]; if(!(be&1ull)) { mfb_trc(va,1,be); return -1; } pa=be&0x000FFFFFFFFFF000ull; fl=be&0xFFFull; } }
    fl = (fl & ~0x80ull) | 3ull;
    uint64_t cr0; __asm__ volatile("mov %%cr0,%0":"=r"(cr0)); __asm__ volatile("mov %0,%%cr0"::"r"(cr0&~0x10000ull):"memory");
    uint64_t* ct=(uint64_t*)(uintptr_t)(cur&0x000FFFFFFFFFF000ull);
    uint64_t* cpdpt=mfb_child_table(ct,i4); uint64_t* cpd=cpdpt?mfb_child_table(cpdpt,i3):0; uint64_t* cpt=cpd?mfb_child_table(cpd,i2):0;
    int ok=0; if (cpt) { cpt[i1]=(pa&0x000FFFFFFFFFF000ull)|fl; ok=1; } else mfb_trc(va,5,(cpdpt?4ull:0)|(cpd?2ull:0)|(cpt?1ull:0));
    __asm__ volatile("mov %0,%%cr0"::"r"(cr0):"memory");
    if (ok) __asm__ volatile("invlpg (%0)"::"r"(va):"memory");
    return ok?0:-1;
}
static int amni_map_phys_force(uint64_t,uint64_t,uint64_t);
static int amni_lastpage_rw(void){uint64_t va=0xfffffffffffff000ull;uint64_t cr3,cr0;__asm__ volatile("mov %%cr3,%0":"=r"(cr3));__asm__ volatile("mov %%cr0,%0":"=r"(cr0));__asm__ volatile("mov %0,%%cr0"::"r"(cr0&~0x10000ull):"memory");uint64_t* pml4=(uint64_t*)(uintptr_t)(cr3&0x000FFFFFFFFFF000ull);int ok=0;if((pml4[0x1ff]&1ull)&&!(pml4[0x1ff]&0x80ull)){uint64_t* pdpt=(uint64_t*)(uintptr_t)(pml4[0x1ff]&0x000FFFFFFFFFF000ull);if((pdpt[0x1ff]&1ull)&&!(pdpt[0x1ff]&0x80ull)){uint64_t* pd=(uint64_t*)(uintptr_t)(pdpt[0x1ff]&0x000FFFFFFFFFF000ull);if((pd[0x1ff]&1ull)&&!(pd[0x1ff]&0x80ull)){uint64_t* pt=(uint64_t*)(uintptr_t)(pd[0x1ff]&0x000FFFFFFFFFF000ull);if(pt[0x1ff]&1ull){pt[0x1ff]|=2ull;pt[0x1ff]&=~0x200ull;ok=1;}}}}__asm__ volatile("mov %0,%%cr0"::"r"(cr0):"memory");if(ok){__asm__ volatile("invlpg (%0)"::"r"(va):"memory");return 0;}extern uint64_t g_ws_pool_cur,g_ws_pool_end;uint64_t pp=(g_ws_pool_cur+0xfffull)&~0xfffull;if(!g_ws_pool_cur||pp+0x1000ull>g_ws_pool_end)return -1;if(amni_map_phys_force(va,pp,1ull)!=0)return -1;g_ws_pool_cur=pp+0x1000ull;return 0;}
static int amni_nls_keep_go(void){extern int amni_linux_nls_keep(void);extern uint64_t amni_linux_ud_resume_rip(void);extern void amni_linux_ud_yield(void);if(!amni_linux_nls_keep())return 0;if(g_syscall_ctx&&g_syscall_ctx->ser_putc){static int kg;if(kg++<8){const char*m="[R333-NOSK-GO]";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);}}{uint64_t go=amni_linux_ud_resume_rip();uint64_t yld=(uint64_t)(uintptr_t)amni_linux_ud_yield;if(!go||go==g_flt_rip||(go>=0x3f000000ull&&go<0x40000000ull)){extern int amni_linux_saw_sevent(void);if(amni_linux_saw_sevent()){go=0x180005c32e9ull;if(g_syscall_ctx&&g_syscall_ctx->ser_putc){static int sg;if(sg++<8){const char*m="[R333-SEVGO]";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);}}}else{go=yld;if(g_syscall_ctx&&g_syscall_ctx->ser_putc){static int yl;if(yl++<8){const char*m="[R333-YLD]";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);}}}}if(g_flt_rip_ptr)*(volatile uint64_t*)(uintptr_t)g_flt_rip_ptr=go;}return 1;}
static int amni_pf1_yld(void){extern int amni_linux_nls_keep(void);extern void amni_linux_ud_yield(void);extern void amni_linux_wake_all(void);extern uint64_t amni_linux_ud_resume_rip(void);if(!amni_linux_nls_keep())return 0;uint64_t yld=(uint64_t)(uintptr_t)amni_linux_ud_yield;uint64_t go=amni_linux_ud_resume_rip();uint64_t fr=g_flt_rip;if(fr>=0x6ffffff40000ull&&fr<0x700000000000ull)go=fr+2ull;if(!go||go==yld||(go>=0x3f000000ull&&go<0x40000000ull)){extern int amni_linux_saw_sevent(void);if(amni_linux_saw_sevent()){go=0x180005c32e9ull;if(g_syscall_ctx&&g_syscall_ctx->ser_putc){static int sg;if(sg++<8){const char*m="[R333-SEVGO]";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);}}}else{if(g_syscall_ctx&&g_syscall_ctx->ser_putc){static int yl;if(yl++<8){const char*m="[R333-YLD]";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);}}go=yld;}}else{if(g_syscall_ctx&&g_syscall_ctx->ser_putc){static int yg;if(yg++<8){const char*m="[R333-PF1-GO]";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);}}}amni_linux_wake_all();if(g_flt_rip_ptr)*(volatile uint64_t*)(uintptr_t)g_flt_rip_ptr=go;return 1;}
int amni_lazy_pf(uint64_t cr2, uint64_t err) {
    uint64_t my_entry_n = ++g_isr_entry_n; /* round 72: captured BEFORE g_reent check, so even a bail-out NEST-PF entry counts */
    { extern int g_wine_test; extern int amni_linux_saw_sevent(void); if(g_wine_test && !amni_linux_saw_sevent() && (my_entry_n&0xFFull)==0 && g_syscall_ctx && g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[ISR-HB n="; for(int z=0;m[z];z++)pc(m[z]); for(int z=44;z>=0;z-=4){int d=(int)((my_entry_n>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* c=" cr2="; for(int z=0;c[z];z++)pc(c[z]); for(int z=44;z>=0;z-=4){int d=(int)((cr2>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* e=" err="; for(int z=0;e[z];z++)pc(e[z]); pc((char)('0'+(int)(err&7))); pc(']'); } } /* round 131: unconditional (independent of which branch of amni_lazy_pf later handles this specific fault, and NOT gated on cr2/err like every other diagnostic in this function) heartbeat -- round 130's own 90s/600s tests both showed the zero-page-specific ZP2M-LIVE counter (and literally every other diagnostic in this whole kernel) go completely silent after reaching the exact same n=0xfc0/~516GB point, regardless of test duration, which is a genuinely different signature than "still working, just capped prints" (round 128's own earlier false alarm) -- ALL serial output stopped, not just this one counter's own prints. This tests directly whether amni_lazy_pf itself is still being ENTERED at all after that point (a different kind of fault elsewhere, not yet diagnosed) or whether the whole system has gone fault-silent (a pure spin/hang with no faulting, or legitimately busy doing something that involves no page faults at all). */
    uint64_t my_flt_rip_early = g_flt_rip; /* round 72: g_flt_rip as seen the instant THIS invocation starts, before any of its own diagnostic printing (which could itself trigger a nested #PF) runs */
    uint64_t my_pf_rax_early = g_pf_rax; /* round 123: same early-capture pattern as my_flt_rip_early above, applied to g_pf_rax -- round 122 found g_pf_rax, read LATE (inside [RBC-CHK], after the memory-touching [WI-PRE] block already ran), did not match cr2-0x10 the way the disassembly says it should for the currently-active faulting instruction (movq %r12,0x10(%rax) at file offset 0x45983) -- suspected a nested #PF (possibly self-inflicted by [WI-PRE]'s own amni_safe_peek/amni_safe_dump calls) clobbers g_pf_rax before the late read, per round 72's own already-documented reentrancy-clobbering risk. Capturing here, immediately, before ANY diagnostic code below can touch memory, tests this directly. */
    uint64_t my_cr2_veryearly = g_pf_cr2_veryearly; /* round 124b: captured here too, before anything else can touch it */
    { static int rvv=0; if(rvv<8 && my_flt_rip_early==0x1800f878983ull && g_syscall_ctx && g_syscall_ctx->ser_putc){ rvv++; void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[RVV cr2param="; for(int z=0;m[z];z++)pc(m[z]); for(int z=44;z>=0;z-=4){int d=(int)((cr2>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m2=" cr2veryearly="; for(int z=0;m2[z];z++)pc(m2[z]); for(int z=44;z>=0;z-=4){int d=(int)((my_cr2_veryearly>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m3=" match="; for(int z=0;m3[z];z++)pc(m3[z]); pc((char)('0'+(cr2==my_cr2_veryearly?1:0))); pc(']'); } } /* round 124b: gated on my_flt_rip_early (stack-sourced, immune to the push-sequence contamination this diagnostic itself tests for) instead of cr2, so this catches EVERY instance of the 0x45983 fault -- including any where cr2 itself was already corrupted before the existing "mov %cr2,%rdi" read, which the OLD cr2-gated [RBC-CHK] could silently miss entirely (its own gate depends on the very value under test). If cr2param ever differs from cr2veryearly here, that's the smoking gun: this whole investigation's cr2 (0x1800f889523) was never the original fault's own address. */
    { static int pair=0; if(pair<5 && cr2>=0x80000000ull && cr2<0x90000000ull && g_syscall_ctx && g_syscall_ctx->ser_putc){ pair++; void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[PAIR n="; for(int z=0;m[z];z++)pc(m[z]); for(int z=28;z>=0;z-=4){int d=(int)((my_entry_n>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m2=" cr2="; for(int z=0;m2[z];z++)pc(m2[z]); for(int z=44;z>=0;z-=4){int d=(int)((cr2>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m3=" err="; for(int z=0;m3[z];z++)pc(m3[z]); for(int z=28;z>=0;z-=4){int d=(int)((err>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m4=" flt_rip="; for(int z=0;m4[z];z++)pc(m4[z]); for(int z=44;z>=0;z-=4){int d=(int)((my_flt_rip_early>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); } }
    { extern int g_wine_test; static int en=0; if(g_wine_test && en++<40){ raw_ser_puts("[LPF-ENTRY cr2="); raw_ser_hex64(cr2); raw_ser_puts(" err="); raw_ser_hex64(err); raw_ser_puts(" ctx="); raw_ser_hex64((uint64_t)(uintptr_t)g_syscall_ctx); raw_ser_puts("]"); } }
    static int g_reent=0; {extern int amni_linux_nls_keep(void);extern int amni_linux_saw_sevent(void);if(!g_reent&&amni_linux_nls_keep()&&amni_linux_saw_sevent()&&cr2>=0x18000000000ull&&cr2<0x19000000000ull){if(g_syscall_ctx&&g_syscall_ctx->ser_putc){static int p8;if(p8++<8){const char*m="[R333-PF18]";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);}}uint64_t fr=g_flt_rip?g_flt_rip:my_flt_rip_early;if(fr>=0x1000ull&&g_flt_rip_ptr){*(volatile uint64_t*)(uintptr_t)g_flt_rip_ptr=fr+2ull;return 1;}return 1;}} if(g_reent){ if(g_syscall_ctx&&g_syscall_ctx->ser_putc){ const char* mn="[NEST-PF c="; for(int z=0;mn[z];z++)g_syscall_ctx->ser_putc(mn[z]); for(int z=44;z>=0;z-=4){int d=(int)((cr2>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));} const char* e9=" e="; for(int z=0;e9[z];z++)g_syscall_ctx->ser_putc(e9[z]); g_syscall_ctx->ser_putc((char)('0'+(int)(err&7))); g_syscall_ctx->ser_putc(']'); } return 0; } g_reent=1;
    if(cr2==~0ull||cr2==0xfffffffffffffff8ull||cr2==0xfffffffffffffffeull||cr2>=0xffffffff00000000ull||cr2==0x0000ffffffffffffull||(cr2>=0x0000800000000000ull&&cr2<0xffff800000000000ull)||((my_flt_rip_early==0)&&(cr2&0x8000000000000000ull))){int nc=(((cr2>>47)&1ull)?((cr2>>48)!=0xffffull):((cr2>>48)!=0ull));if(nc){if(g_syscall_ctx&&g_syscall_ctx->ser_putc){static int nc1;if(nc1++<8){const char* m="[R333-PF1-NC]";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);}}if(amni_pf1_yld()){g_reent=0;return 1;}uint64_t fr=g_flt_rip?g_flt_rip:my_flt_rip_early;if(fr>=0x1000ull&&g_flt_rip_ptr){*(volatile uint64_t*)(uintptr_t)g_flt_rip_ptr=fr+8ull;g_reent=0;return 1;}g_reent=0;return 1;}uint64_t pg=cr2&~0xfffull;if(pg>=0xffffffffffff0000ull){if(amni_lastpage_rw()==0){if(g_syscall_ctx&&g_syscall_ctx->ser_putc){static int rw;if(rw++<8){const char* m="[R333-PF1-RW]";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);}}g_reent=0;return 1;}}if(g_syscall_ctx&&g_syscall_ctx->ser_putc){static int oc;if(oc++<8){const char* m="[R333-PF1-SKIP]";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);}}if(amni_pf1_yld()){g_reent=0;return 1;}uint64_t fr=g_flt_rip?g_flt_rip:my_flt_rip_early;if(fr>=0x1000ull&&g_flt_rip_ptr){*(volatile uint64_t*)(uintptr_t)g_flt_rip_ptr=fr+8ull;g_reent=0;return 1;}g_reent=0;return 1;}
    { extern uint64_t g_wine_img_base,g_wine_img_cur,g_wine_img_end; static int wic=0; if(wic<10 && cr2>=g_wine_img_base && cr2<g_wine_img_end && g_syscall_ctx && g_syscall_ctx->ser_putc){ wic++; void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[WIC cr2="; for(int z=0;m[z];z++)pc(m[z]); for(int z=44;z>=0;z-=4){int d=(int)((cr2>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m2=" wicur="; for(int z=0;m2[z];z++)pc(m2[z]); for(int z=44;z>=0;z-=4){int d=(int)((g_wine_img_cur>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m3=(cr2>=g_wine_img_cur)?" BEYOND-BUMP":" within-allocated"; for(int z=0;m3[z];z++)pc(m3[z]); pc(']'); } } /* round 82: is the new g_wine_img-internal livelock's fault address beyond g_wine_img_cur's own live bump position (never allocated) or within an already-allocated span (a real mapping bug)? */
    { extern uint64_t g_wine_img_base,g_wine_img_end,g_lx_fw_cr3; static int wpre=0; if(wpre<10 && cr2>=g_wine_img_base && cr2<g_wine_img_end && g_syscall_ctx && g_syscall_ctx->ser_putc){ wpre++; void(*pc)(char)=g_syscall_ctx->ser_putc;
      uint64_t curc; __asm__ volatile("mov %%cr3,%0":"=r"(curc)); uint64_t bootc = g_lx_fw_cr3 & 0x000FFFFFFFFFF000ull;
      int i4=(int)((cr2>>39)&0x1ffull),i3=(int)((cr2>>30)&0x1ffull),i2=(int)((cr2>>21)&0x1ffull),i1=(int)((cr2>>12)&0x1ffull);
      const char* m="[WI-PRE cr2="; for(int z=0;m[z];z++)pc(m[z]); for(int z=44;z>=0;z-=4){int d=(int)((cr2>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}
      uint64_t* t=(uint64_t*)(uintptr_t)bootc; uint64_t e4=t[i4]; const char* mp4=" boot_L4="; for(int z=0;mp4[z];z++)pc(mp4[z]); for(int z=60;z>=0;z-=4){int d=(int)((e4>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}
      uint64_t e3=0,e2=0,e1=0; int have3=0,have2=0,have1=0;
      if(e4&1){ t=(uint64_t*)(uintptr_t)(e4&0x000FFFFFFFFFF000ull); e3=t[i3]; have3=1;
        if((e3&1)&&!(e3&0x80)){ t=(uint64_t*)(uintptr_t)(e3&0x000FFFFFFFFFF000ull); e2=t[i2]; have2=1;
          if((e2&1)&&!(e2&0x80)){ t=(uint64_t*)(uintptr_t)(e2&0x000FFFFFFFFFF000ull); e1=t[i1]; have1=1; } } }
      const char* mp3=" L3="; for(int z=0;mp3[z];z++)pc(mp3[z]); if(have3){ for(int z=60;z>=0;z-=4){int d=(int)((e3>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} } else { pc('-'); }
      const char* mp2=" L2="; for(int z=0;mp2[z];z++)pc(mp2[z]); if(have2){ for(int z=60;z>=0;z-=4){int d=(int)((e2>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} } else { pc('-'); }
      const char* mp1=" L1="; for(int z=0;mp1[z];z++)pc(mp1[z]); if(have1){ for(int z=60;z>=0;z-=4){int d=(int)((e1>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} } else { pc('-'); }
      const char* mpr=(have1&&(e1&1))?" BOOT-PT-PRESENT":" BOOT-PT-NOT-PRESENT"; for(int z=0;mpr[z];z++)pc(mpr[z]);
      if(have1&&(e1&1)){ uint64_t ppa=e1&0x000FFFFFFFFFF000ull; const char* mpp=" ppa="; for(int z=0;mpp[z];z++)pc(mpp[z]); for(int z=44;z>=0;z-=4){int d=(int)((ppa>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}
        uint64_t rv=*(volatile uint64_t*)(uintptr_t)ppa; const char* mrv=" phys_read_ok val="; for(int z=0;mrv[z];z++)pc(mrv[z]); for(int z=60;z>=0;z-=4){int d=(int)((rv>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} }
      { const char* ms=" samepage="; for(int z=0;ms[z];z++)pc(ms[z]); pc((char)('0'+((cr2>>12ull)==(g_flt_rip>>12ull)?1:0)));
        int j4=(int)((g_flt_rip>>39)&0x1ffull),j3=(int)((g_flt_rip>>30)&0x1ffull),j2=(int)((g_flt_rip>>21)&0x1ffull),j1=(int)((g_flt_rip>>12)&0x1ffull);
        uint64_t* rt=(uint64_t*)(uintptr_t)bootc; uint64_t r4=rt[j4]; uint64_t r3=0,r2=0,r1=0; int rh3=0,rh2=0,rh1=0;
        if(r4&1){ rt=(uint64_t*)(uintptr_t)(r4&0x000FFFFFFFFFF000ull); r3=rt[j3]; rh3=1;
          if((r3&1)&&!(r3&0x80)){ rt=(uint64_t*)(uintptr_t)(r3&0x000FFFFFFFFFF000ull); r2=rt[j2]; rh2=1;
            if((r2&1)&&!(r2&0x80)){ rt=(uint64_t*)(uintptr_t)(r2&0x000FFFFFFFFFF000ull); r1=rt[j1]; rh1=1; } } }
        const char* mrp=" rip_boot_L1="; for(int z=0;mrp[z];z++)pc(mrp[z]); if(rh1){ for(int z=60;z>=0;z-=4){int d=(int)((r1>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} } else { pc('-'); }
        const char* mrpr=(rh1&&(r1&1))?" RIP-PT-PRESENT":" RIP-PT-NOT-PRESENT"; for(int z=0;mrpr[z];z++)pc(mrpr[z]);
      }
      { static int spawntest=0; uint64_t mlwlo=g_wine_img_base+0xf000000ull,mlwhi=g_wine_img_base+0xfc00000ull; if(!spawntest&&cr2>=mlwlo&&cr2<=mlwhi){ spawntest=1; /* round 98: widened the upper bound from +0xf800000 to +0xfc00000 -- round 96's own kept [INTERP-PAD] relocation shifts the livelock's own address by +4MB (0xf489523->0xf889523), which fell OUTSIDE this gate's original range, causing round 98's own new [FLT-WIDE]/[FLT-INSN] diagnostics to never fire this round. */
        const char* mst0=" [SPAWN-BISECT2 cr3="; for(int z=0;mst0[z];z++)pc(mst0[z]); for(int z=44;z>=0;z-=4){int d=(int)((curc>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); pc('\n'); /* round 89: gated to fire only when THIS specific cr2 falls within +0xf000000-+0xf800000 (the main, thousands-of-times-repeating livelock's own ~246MB neighborhood) -- NOT any g_wine_img fault. Round 89's own first attempt at this bisection found it had been firing on a DIFFERENT, rare (~4-occurrence), unrelated fault (a zombie-process-cleanup event at ~184MB, round 85's own finding) whenever THAT happened to occur before the main livelock in a given boot's own non-deterministic ordering -- since g_wine_img_cur is a single global bump pointer, "how far allocations have progressed by the time of the FIRST g_wine_img fault of any kind" varies with WHICH fault fires first, conflating two different questions. This gate ensures the bisection specifically characterizes the main livelock's own neighborhood, not whatever incidental fault happens to be first. */
        uint64_t exactoff=cr2-g_wine_img_base;
        uint64_t offs[7]={exactoff-0x1000ull,exactoff-0x8ull,exactoff,exactoff+0x8ull,exactoff+0x1000ull,0xf430000ull,0xf480000ull};
        for(int oi=0;oi<7;oi++){
          uint64_t bva=g_wine_img_base+offs[oi];
          const char* mb0="[SB3 idx="; for(int z=0;mb0[z];z++)pc(mb0[z]); pc((char)('0'+(oi/10))); pc((char)('0'+(oi%10)));
          const char* mb1=" bva="; for(int z=0;mb1[z];z++)pc(mb1[z]); for(int z=44;z>=0;z-=4){int d=(int)((bva>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}
          const char* mb2=" starting]"; for(int z=0;mb2[z];z++)pc(mb2[z]); pc('\n');
          uint64_t bv=*(volatile uint64_t*)(uintptr_t)bva;
          const char* mb3="[SB3 idx="; for(int z=0;mb3[z];z++)pc(mb3[z]); pc((char)('0'+(oi/10))); pc((char)('0'+(oi%10)));
          const char* mb4=" OK val="; for(int z=0;mb4[z];z++)pc(mb4[z]); for(int z=60;z>=0;z-=4){int d=(int)((bv>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); pc('\n');
        }
        { const char* mi="[FLT-INSN rip="; for(int z=0;mi[z];z++)pc(mi[z]); for(int z=44;z>=0;z-=4){int d=(int)((g_flt_rip>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}
          const char* mib=" bytes="; for(int z=0;mib[z];z++)pc(mib[z]); amni_safe_dump(g_flt_rip,15,pc); pc(']'); pc('\n');
        }
        { uint64_t wstart=g_flt_rip-64ull; const char* mw0="[FLT-WIDE start="; for(int z=0;mw0[z];z++)pc(mw0[z]); for(int z=44;z>=0;z-=4){int d=(int)((wstart>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}
          const char* mw1=" before="; for(int z=0;mw1[z];z++)pc(mw1[z]); amni_safe_dump(wstart,64,pc);
          const char* mw2=" after="; for(int z=0;mw2[z];z++)pc(mw2[z]); amni_safe_dump(g_flt_rip,48,pc); pc(']'); pc('\n');
        } /* round 98: LIVE dump of 64 bytes BEFORE g_flt_rip plus 48 bytes AFTER, from actual guest memory at fault time -- round 97's own theory about what sets rbp was built from a SEPARATE, offline llvm-objdump session of the on-disk ld-musl-x86_64.so.1 file, then tested and refuted; this reads the AUTHORITATIVE, live bytes directly, so any relocations/patches/differences from the on-disk file are visible, and the actual preceding instructions that set rbp for THIS SPECIFIC execution can be identified rather than assumed from static analysis. */
        { uint64_t ilb=g_flt_rip-0x29cdbull; const char* mg0="[BSS-GLOBALS load_base="; for(int z=0;mg0[z];z++)pc(mg0[z]); for(int z=44;z>=0;z-=4){int d=(int)((ilb>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}
          const char* mg1=" flag@a2ac8="; for(int z=0;mg1[z];z++)pc(mg1[z]); amni_safe_dump(ilb+0xa2ac8ull,8,pc);
          const char* mg2=" freelist@a2ad0="; for(int z=0;mg2[z];z++)pc(mg2[z]); amni_safe_dump(ilb+0xa2ad0ull,8,pc);
          const char* mg3=" a2ae0="; for(int z=0;mg3[z];z++)pc(mg3[z]); amni_safe_dump(ilb+0xa2ae0ull,8,pc);
          const char* mg4=" r12cache@a2ae8="; for(int z=0;mg4[z];z++)pc(mg4[z]); amni_safe_dump(ilb+0xa2ae8ull,8,pc);
          const char* mg5=" rbpcache@a2b08="; for(int z=0;mg5[z];z++)pc(mg5[z]); amni_safe_dump(ilb+0xa2b08ull,8,pc); pc(']'); pc('\n');
        } /* round 104: LIVE dump of the cursed allocator function's own gating .bss globals (flag@0xa2ac8, freelist-head@0xa2ad0, remaining-count@0xa2ae0, r12-cache@0xa2ae8, cached-rbp@0xa2b08 -- all relative to the interpreter's own load_base, itself derived from g_flt_rip minus the known static rip offset 0x29cdb), read AT THE MOMENT OF THE FAULT. Cannot retroactively prove pre-call state (this SPECIFIC call's own execution may have already written some of these before reaching the cursed write), but directly shows whether their CURRENT state is consistent with a genuine first-call pattern (freelist-head should be exactly 0 throughout the entire first call, since nothing is ever freed before the first allocation) or reveals an unexpected anomaly -- round 102's own mathematical proof (no runtime allocator can produce an address within the image's own span) directly contradicts the disassembled mmap/brk/cache-reuse code that should otherwise compute rbp on a first call, and rounds 100/103 already ruled out several other explanations for this contradiction. */
        { uint64_t exactva=g_wine_img_base+exactoff; uint64_t orig=*(volatile uint64_t*)(uintptr_t)exactva;
          const char* mw0="[WRITE-TEST va="; for(int z=0;mw0[z];z++)pc(mw0[z]); for(int z=44;z>=0;z-=4){int d=(int)((exactva>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}
          const char* mw1=" orig="; for(int z=0;mw1[z];z++)pc(mw1[z]); for(int z=60;z>=0;z-=4){int d=(int)((orig>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}
          const char* mw2=" writing]"; for(int z=0;mw2[z];z++)pc(mw2[z]); pc('\n');
          *(volatile uint64_t*)(uintptr_t)exactva=0xDEADBEEFCAFEBABEull;
          uint64_t after=*(volatile uint64_t*)(uintptr_t)exactva;
          const char* mw3="[WRITE-TEST-OK readback="; for(int z=0;mw3[z];z++)pc(mw3[z]); for(int z=60;z>=0;z-=4){int d=(int)((after>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); pc('\n');
          *(volatile uint64_t*)(uintptr_t)exactva=orig;
        }
        { uint64_t scratch=g_wine_img_base+0x2000ull; uint64_t sorig=*(volatile uint64_t*)(uintptr_t)scratch;
          uint8_t* sp=(uint8_t*)(uintptr_t)scratch; sp[0]=0x48;sp[1]=0x89;sp[2]=0x45;sp[3]=0x00;sp[4]=0xc3; /* mov [rbp],rax; ret */
          uint64_t exactva=g_wine_img_base+exactoff;
          uint64_t testrbp=exactva; uint64_t testrax=0xFEEDFACECAFEBEEFull; uint64_t before2=*(volatile uint64_t*)(uintptr_t)exactva;
          const char* mr0="[RIP-TEST scratch="; for(int z=0;mr0[z];z++)pc(mr0[z]); for(int z=44;z>=0;z-=4){int d=(int)((scratch>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}
          const char* mr1=" testrbp="; for(int z=0;mr1[z];z++)pc(mr1[z]); for(int z=44;z>=0;z-=4){int d=(int)((testrbp>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}
          const char* mr2=" calling]"; for(int z=0;mr2[z];z++)pc(mr2[z]); pc('\n');
          __asm__ volatile("push %%rbp\n\tpush %%rax\n\tmov %0,%%rbp\n\tmov %1,%%rax\n\tcall *%2\n\tpop %%rax\n\tpop %%rbp\n\t"::"r"(testrbp),"r"(testrax),"r"(scratch):"memory","cc");
          uint64_t after2=*(volatile uint64_t*)(uintptr_t)exactva;
          const char* mr3="[RIP-TEST-OK before="; for(int z=0;mr3[z];z++)pc(mr3[z]); for(int z=60;z>=0;z-=4){int d=(int)((before2>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}
          const char* mr4=" after="; for(int z=0;mr4[z];z++)pc(mr4[z]); for(int z=60;z>=0;z-=4){int d=(int)((after2>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); pc('\n');
          *(volatile uint64_t*)(uintptr_t)exactva=before2; *(volatile uint64_t*)(uintptr_t)scratch=sorig;
        }
      } } /* round 91: the decisive same-instruction-different-rip test. Round 90 decoded the faulting instruction as `mov [rbp],rax` (48 89 45 00) and showed a FRESH write to the exact faulting address, from THIS diagnostic's own code, succeeds cleanly -- ruling out address-unreadability and write-vs-read. This test copies the EXACT SAME instruction bytes (plus a ret, 0xc3) into a scratch buffer at g_wine_img_base+0x2000 (a DIFFERENT physical rip than the original 0x1800f45ccdb, but within the SAME g_wine_img mechanism/CR3 context, already proven present+writable+executable -- NX clear per round 84's own PTE dump), sets up rbp=exactva (the same faulting address) and rax=a sentinel via push/pop-guarded inline asm (rbp/rax saved and restored around the call so this diagnostic's own C stack frame is undisturbed regardless of compiler frame-pointer conventions), calls into the scratch copy, and reads back the result. If this succeeds (readback shows the sentinel value, matching [RIP-TEST-OK]'s own 'after' field), this DEFINITIVELY proves the bug is tied to the specific rip/code-location (0x1800f45ccdb itself), not the instruction bytes, the address, or the operation -- since executing the IDENTICAL bytes from elsewhere works fine. Restores both the faulting address's own original value and the scratch buffer's own original bytes afterward (non-destructive). round 90: decode-the-failure-first per this session's own established methodology (feedback_decode_debug_first.md) -- [FLT-INSN] dumps 15 raw bytes at g_flt_rip (the ORIGINAL, persistently-faulting instruction, not this diagnostic's own code) to identify its actual x86-64 encoding (read vs write, operand size, addressing mode, lock prefix). [WRITE-TEST] directly tests round 89's own open write-vs-read hypothesis: round 89 only ever READ the exact faulting address (always succeeded); this WRITES a sentinel value to the exact same address, reads it back to confirm the write took effect, then restores the original value (non-destructive, safe to leave permanently) -- if this also succeeds cleanly, writes are not the issue either, narrowing the remaining explanation space further. Superseding note: rounds 87-88's own [SPAWN-BISECT]/[SB]/[SPAWN-BISECT2]/[SB2] sequences were measuring the WRONG thing (round 89's own methodological correction: the trigger gate previously fired on an unrelated, rare fault, not the main livelock). With the gate corrected (round 89) to only fire on the main livelock's own cr2 (+0xf000000-+0xf800000), round 89's own [SB3] read-probe already showed the exact address reads cleanly; this round adds the instruction decode and the write test on top. */
      pc(']');
    } } /* round 84: read the boot CR3's own PT entry for this exact cr2 BEFORE amni_map_from_boot ever runs -- is the underlying mapping already present in the shared chain (meaning the initial CPU fault itself is the anomaly) or genuinely absent at this point (meaning the original allocation never reached this shared subtree)? */
    { if(g_lazy_pfdiag<2000 && g_syscall_ctx && g_syscall_ctx->ser_putc){ g_lazy_pfdiag++; const char* m="[pf c="; for(int z=0;m[z];z++) g_syscall_ctx->ser_putc(m[z]); for(int z=44;z>=0;z-=4){int d=(int)((cr2>>z)&0xf); g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));} const char* ee=" e="; for(int z=0;ee[z];z++) g_syscall_ctx->ser_putc(ee[z]); g_syscall_ctx->ser_putc((char)('0'+(int)(err&7))); const char* rr=" r="; for(int z=0;rr[z];z++) g_syscall_ctx->ser_putc(rr[z]); for(int z=44;z>=0;z-=4){int d=(int)((g_flt_rip>>z)&0xf); g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));} { uint64_t pfcr3; __asm__ volatile("mov %%cr3,%0":"=r"(pfcr3)); const char* c3m=" cr3="; for(int z=0;c3m[z];z++) g_syscall_ctx->ser_putc(c3m[z]); for(int z=28;z>=0;z-=4){int d=(int)((pfcr3>>z)&0xf); g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));} } /* round 115: does the repeating post-[HLT-SCAN] page-fault livelock (offset 0x56523 within gen6's own interpreter copy) come from a SINGLE cr3 that never gets fixed, or does cr3 change across occurrences (multiple contexts faulting on the same shared VA, only one of which amni_map_from_boot actually fixes)? */ if(cr2<0x10000ull){ const char* rg[6]={" ax="," bx="," cx="," dx="," si="," di="}; uint64_t rv[6]={g_pf_rax,g_pf_rbx,g_pf_rcx,g_pf_rdx,g_pf_rsi,g_pf_rdi}; for(int k=0;k<6;k++){ for(int z=0;rg[k][z];z++)g_syscall_ctx->ser_putc(rg[k][z]); for(int z=60;z>=0;z-=4){int d=(int)((rv[k]>>z)&0xf); g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));} } } if(cr2<0x1000ull){ extern int g_wine_test; static int npc=0; if(g_wine_test&&npc++<10){ void(*pc2)(char)=g_syscall_ctx->ser_putc; const char* m2=" [NULLPF code@"; /* round 242: widened the gate from cr2==0 to cr2<0x1000 -- round 241's own new crash (cr2=0x378) is a small-offset near-null fault (very likely another lazily-initialized structure field, the same general shape as the just-fixed tsd bug), reusing all the same decode/dump machinery. */ for(int z=0;m2[z];z++)pc2(m2[z]); for(int z=44;z>=0;z-=4){int d=(int)((g_flt_rip>>z)&0xf); pc2((char)(d<10?'0'+d:'a'+d-10));} pc2(':'); amni_safe_dump(g_flt_rip>16?g_flt_rip-16:0,48,pc2); pc2(']'); { const char* m4=" [NULLPF-WIDE code@"; for(int z=0;m4[z];z++)pc2(m4[z]); uint64_t wstart=(g_flt_rip>200ull)?g_flt_rip-200ull:0; for(int z=44;z>=0;z-=4){int d=(int)((wstart>>z)&0xf); pc2((char)(d<10?'0'+d:'a'+d-10));} pc2(':'); amni_safe_dump(wstart,216,pc2); pc2(']'); } { uint64_t fsbase; { uint32_t lo,hi; __asm__ volatile("rdmsr":"=a"(lo),"=d"(hi):"c"(0xC0000100u)); fsbase=((uint64_t)hi<<32)|lo; } const char* m5=" [TCB fsbase="; for(int z=0;m5[z];z++)pc2(m5[z]); for(int z=44;z>=0;z-=4){int d=(int)((fsbase>>z)&0xf); pc2((char)(d<10?'0'+d:'a'+d-10));} const char* m6=" self@fsbase="; for(int z=0;m6[z];z++)pc2(m6[z]); amni_safe_dump(fsbase,0x90,pc2); pc2(']'); } { uint8_t cb2[5]; int cok2=1; for(int z=0;z<5;z++){ uint64_t addr=(g_flt_rip-11ull)+(uint64_t)z; uint64_t w; if(!amni_safe_peek(addr&~7ull,&w)){cok2=0;break;} cb2[z]=(uint8_t)(w>>((addr&7ull)*8)); } if(cok2&&cb2[0]==0xe8){ int32_t rel2=(int32_t)((uint32_t)cb2[1]|((uint32_t)cb2[2]<<8)|((uint32_t)cb2[3]<<16)|((uint32_t)cb2[4]<<24)); uint64_t callee2=(g_flt_rip-6ull)+(uint64_t)(int64_t)rel2; const char* m7=" [PRECALL callee="; for(int z=0;m7[z];z++)pc2(m7[z]); for(int z=44;z>=0;z-=4){int d=(int)((callee2>>z)&0xf); pc2((char)(d<10?(char)(48+d):(char)(87+d)));} const char* m8=" bytes="; for(int z=0;m8[z];z++)pc2(m8[z]); amni_safe_dump(callee2,96,pc2); pc2(93); } uint64_t gv=0; amni_safe_peek(0x402b80c0ull,&gv); const char* m9=" GLOBAL@402b80c0="; for(int z=0;m9[z];z++)pc2(m9[z]); for(int z=60;z>=0;z-=4){int d=(int)((gv>>z)&0xf);pc2((char)(d<10?(char)(48+d):(char)(87+d)));} uint64_t iatv=0; amni_safe_peek(0x40282aa8ull,&iatv); const char* m10=" IATSLOT@40282aa8="; for(int z=0;m10[z];z++)pc2(m10[z]); for(int z=60;z>=0;z-=4){int d=(int)((iatv>>z)&0xf);pc2((char)(d<10?(char)(48+d):(char)(87+d)));} const char* m11=" bytes="; for(int z=0;m11[z];z++)pc2(m11[z]); amni_safe_dump(iatv,64,pc2); { const char* mIF=" [IATFN@"; for(int z=0;mIF[z];z++)pc2(mIF[z]); for(int z=44;z>=0;z-=4){int d=(int)((iatv>>z)&0xf);pc2((char)(d<10?(char)(48+d):(char)(87+d)));} pc2(93); } { const char* mS=" [ERRSTR@40285440="; for(int z=0;mS[z];z++)pc2(mS[z]); for(int z=0;z<80;z++){ uint64_t addr=0x40285440ull+(uint64_t)z; uint64_t w; if(!amni_safe_peek(addr&~7ull,&w))break; uint8_t ch=(uint8_t)(w>>((addr&7ull)*8)); if(ch==0)break; pc2((ch>=32&&ch<127)?(char)ch:46); } pc2(93); } } /* round 241: independently read the CURRENT FS_BASE MSR (not derived from the crash's own already-overwritten register state) and dump the first 0x90 bytes of the TCB it points at -- if the TCB is otherwise coherent (self@0 equals fsbase itself, dtv@8 looks like a plausible pointer, tid@0x30 is a small sane integer) then only the specific tsd@0x80 field (round 240) is missing, narrowing this to a single-field gap; if the WHOLE TCB looks garbage/zeroed, that points to a more fundamental TCB-setup problem instead. */ /* round 239: dump a MUCH wider window (200 bytes before, 16 after) straddling the crash, raw, with NO pattern-matching heuristic layered on top -- round 238's own lesson was that a clever-but-unverified heuristic (the stack address-range filter) produced a confident false positive. Rather than risk a SECOND heuristic (auto-detecting a function prologue), dump enough raw bytes to let a human/manual decode trace the function's own structure backward from the crash by hand. */ if(g_flt_rsp>0x10000ull && g_flt_rsp<0x800000000000ull){ const char* mrs=" rsp="; for(int z=0;mrs[z];z++)pc2(mrs[z]); for(int z=44;z>=0;z-=4){int d=(int)((g_flt_rsp>>z)&0xf);pc2((char)(d<10?'0'+d:'a'+d-10));} int found=0,verified=0; for(int k=0;k<512 && found<80 && verified<4;k++){ uint64_t v; if(!amni_safe_peek(g_flt_rsp+(uint64_t)k*8ull,&v))continue; int inold=(v>=0x140000000ull&&v<0x200000000ull); int innew=(v>=0x1000000ull&&v<0x80000000ull); if(!inold&&!innew)continue; found++; /* round 242: widened to ALSO cover the 0x1000000-0x80000000 range -- this round's new crash (cr2=0x37c) lives at g_flt_rip~0x402331e8, a much LOWER address than the OLD crash's own 0x180000000+ region, so the prior filter would have found nothing here at all. */ uint8_t cbyte[6]; int cok=1; for(int z=0;z<6;z++){ uint64_t addr=(v-6ull)+(uint64_t)z; uint64_t w; if(!amni_safe_peek(addr&~7ull,&w)){cok=0;break;} cbyte[z]=(uint8_t)(w>>((addr&7ull)*8)); } if(!cok)continue; int is_e8=(cbyte[1]==0xe8); int is_ff15=(cbyte[0]==0xff&&cbyte[1]==0x15); if(!is_e8&&!is_ff15)continue; /* round 238: ONLY report a candidate if it genuinely decodes as a real call site -- either `e8 rel32` (direct call, 5 bytes) or `ff 15 rel32` (indirect call through a RIP-relative IAT slot, 6 bytes -- the standard pattern for calling imported functions in a PE binary). An unverified address-range match can just as easily be a coincidental DATA pointer (round 238's own first attempt printed one that turned out to be readable import-name strings, not code). */ verified++; uint64_t callee; const char* mtag; if(is_e8){ int32_t rel=(int32_t)((uint32_t)cbyte[2]|((uint32_t)cbyte[3]<<8)|((uint32_t)cbyte[4]<<16)|((uint32_t)cbyte[5]<<24)); callee=v+(int64_t)rel; mtag="[RA-E8 k="; } else { int32_t rel=(int32_t)((uint32_t)cbyte[2]|((uint32_t)cbyte[3]<<8)|((uint32_t)cbyte[4]<<16)|((uint32_t)cbyte[5]<<24)); uint64_t iatslot=v+(int64_t)rel; uint64_t iv=0; amni_safe_peek(iatslot,&iv); callee=iv; mtag="[RA-FF15 k="; } for(int z=0;mtag[z];z++)pc2(mtag[z]); for(int z=8;z>=0;z-=4){int d=(int)((k>>z)&0xf);pc2((char)(d<10?'0'+d:'a'+d-10));} const char* vv=" retaddr="; for(int z=0;vv[z];z++)pc2(vv[z]); for(int z=44;z>=0;z-=4){int d=(int)((v>>z)&0xf);pc2((char)(d<10?'0'+d:'a'+d-10));} const char* cc=" callee="; for(int z=0;cc[z];z++)pc2(cc[z]); for(int z=44;z>=0;z-=4){int d=(int)((callee>>z)&0xf);pc2((char)(d<10?'0'+d:'a'+d-10));} const char* cby=" callee_bytes="; for(int z=0;cby[z];z++)pc2(cby[z]); amni_safe_dump(callee,64,pc2); pc2(']'); } } } } /* round 238: verify each stack candidate is a GENUINE return address (its own preceding 5 bytes decode as a real e8 rel32 CALL) before reporting it, rather than trusting any value merely IN the image's address range -- round 238's own first attempt printed a candidate that turned out to be a coincidental pointer into readable import-name strings, not a code return address; this rules out that false-positive class and computes+dumps the actual CALLEE for genuine hits. */ /* round 237: the null-pointer crash (cr2=0) round 236's own fix exposed, right after init_first_thread succeeds -- dump 48 code bytes straddling the faulting RIP (16 before, 32 after) to decode the actual instruction dereferencing address 0, now that the deep cross-process fd-passing bug is fixed and this is the new front line. */ g_syscall_ctx->ser_putc(']'); } }
    { static int rib=0; if(rib<10 && cr2==0x1800f889523ull && g_syscall_ctx && g_syscall_ctx->ser_putc){ rib++; void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[RIB rip="; for(int z=0;m[z];z++)pc(m[z]); for(int z=44;z>=0;z-=4){int d=(int)((g_flt_rip>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m2=" bytes="; for(int z=0;m2[z];z++)pc(m2[z]); amni_safe_dump(g_flt_rip,12,pc); pc(']'); } } /* round 117: round 116 proved the fix's own PTE write genuinely lands and is genuinely readable, with no scheduler code running between the fix and the retry -- so is the RETRIED instruction genuinely byte-identical (same rip, same encoding) on every single one of these ~2000 occurrences, or does it subtly differ despite reporting the same cr2? Hardcoded to this investigation's own specific, already-known problematic cr2 (0x1800f889523) rather than a general address-range gate, since this is a narrowly-targeted follow-up test, not a general-purpose diagnostic. */
    { static int rbc=0; if(rbc<5 && cr2==0x1800f889523ull && g_syscall_ctx && g_syscall_ctx->ser_putc){ rbc++; void(*pc)(char)=g_syscall_ctx->ser_putc; uint64_t loadbase=cr2-0x56523ull; uint64_t rbcva=loadbase+0xa2b08ull; uint64_t rbcva0=loadbase+0xa2b00ull; extern uint64_t g_ws_pool_cur,g_ws_pool_end; uint64_t rbcval=0; int ok=amni_safe_peek(rbcva,&rbcval); uint64_t rbcval0=0; int ok0=amni_safe_peek(rbcva0,&rbcval0); const char* m="[RBC-CHK loadbase="; for(int z=0;m[z];z++)pc(m[z]); for(int z=44;z>=0;z-=4){int d=(int)((loadbase>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m2=" rbc08="; for(int z=0;m2[z];z++)pc(m2[z]); if(ok){for(int z=60;z>=0;z-=4){int d=(int)((rbcval>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}}else pc('-'); const char* m2b=" rbc00="; for(int z=0;m2b[z];z++)pc(m2b[z]); if(ok0){for(int z=60;z>=0;z-=4){int d=(int)((rbcval0>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}}else pc('-'); const char* m3=" cr2m10="; for(int z=0;m3[z];z++)pc(m3[z]); for(int z=44;z>=0;z-=4){int d=(int)(((cr2-0x10ull)>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m4=" wscur="; for(int z=0;m4[z];z++)pc(m4[z]); for(int z=44;z>=0;z-=4){int d=(int)((g_ws_pool_cur>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m5=" pf_rax_late="; for(int z=0;m5[z];z++)pc(m5[z]); for(int z=60;z>=0;z-=4){int d=(int)((g_pf_rax>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m6=" pf_rax_early="; for(int z=0;m6[z];z++)pc(m6[z]); for(int z=60;z>=0;z-=4){int d=(int)((my_pf_rax_early>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m7=" flt_rip="; for(int z=0;m7[z];z++)pc(m7[z]); for(int z=44;z>=0;z-=4){int d=(int)((g_flt_rip>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m8=" pre="; for(int z=0;m8[z];z++)pc(m8[z]); amni_safe_dump(g_flt_rip-8ull,8,pc); const char* m9=" post="; for(int z=0;m9[z];z++)pc(m9[z]); amni_safe_dump(g_flt_rip,8,pc); const char* m10=" cr2param="; for(int z=0;m10[z];z++)pc(m10[z]); for(int z=44;z>=0;z-=4){int d=(int)((cr2>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m11=" cr2veryearly="; for(int z=0;m11[z];z++)pc(m11[z]); for(int z=44;z>=0;z-=4){int d=(int)((g_pf_cr2_veryearly>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); } } /* round 124b: added cr2param (the cr2 PARAMETER this specific amni_lazy_pf invocation received, i.e. what was read via the existing "mov %cr2,%rdi" AFTER the ISR's own 10-register push sequence) alongside cr2veryearly (g_pf_cr2_veryearly, %cr2 read as the VERY FIRST instruction of the ISR, before ANY pushes, via a safe push/pop-%rax borrow) -- tests whether a nested #PF during the push sequence overwrites the hardware %cr2 register before the existing, later read ever happens, even though g_flt_rip/g_pf_rax (both stack-based) stay correct regardless. If cr2veryearly != cr2param, this is the answer: the cr2 this whole investigation has been chasing is not the original fault's own address at all. */ /* round 124: added flt_rip (read from within THIS SAME print, atomically alongside pf_rax_early/pf_rax_late/rbc08/rbc00, eliminating any possibility that separate [RIB]/[RBC-CHK] diagnostics captured from different underlying #PF events despite sharing the same cr2 gate) plus pre/post live byte dumps straddling g_flt_rip, to directly re-verify the instruction boundary and rule out a stray prefix byte, independent of the on-disk file comparison done earlier this round. */ /* round 123: added pf_rax_early (my_pf_rax_early, captured at the VERY TOP of amni_lazy_pf, before any diagnostic/memory-touching code including [WI-PRE] runs) alongside the existing LATE g_pf_rax read (pf_rax_late, unchanged from round 122, taken here after [WI-PRE] has already run) -- if these two differ, it directly confirms round 72's own documented nested-#PF-clobbering risk is what corrupted round 122's own read; if they're identical, that theory is refuted and the rax/cr2 mismatch needs a different explanation. */ /* round 122: CORRECTION -- round 120's own [RBC-CHK] only read 0xa2b08 (0x44402000, a low address, structurally unrelated in magnitude to cr2 itself, 0x1800f889523). Round 117's own disassembly actually showed the fault chain reads FROM 0xa2b00 (29cdf: movq 0xa2b00(rip),%rax), a DIFFERENT, nearby global -- 0xa2b08 gets read once early (29bae) then OVERWRITTEN mid-function (29cb2, advancing to the NEXT arena's own look-ahead base) BEFORE the fault occurs, so round 120's own read may have caught the "next allocation" cache, not the value actually driving the current, faulting chunk. This adds rbc00 (0xa2b00's own live value) and cr2m10 (cr2-0x10, the expected value if 0xa2b00 IS what directly feeds the fault) side by side, to directly resolve which global (or neither) actually explains the fault's own specific high address. */
    if (g_flt_rip < 0x10000ull) { { static int zp=0; if(zp++<6 && g_syscall_ctx && g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; uint64_t cr3w; __asm__ volatile("mov %%cr3,%0":"=r"(cr3w)); uint64_t* t=(uint64_t*)(uintptr_t)(cr3w&0x000FFFFFFFFFF000ull); const char* m="[NP0 pv="; for(int z=0;m[z];z++)pc(m[z]); pc((char)('0'+amni_cr3_is_ppvm())); const char* c3="cr3="; for(int z=0;c3[z];z++)pc(c3[z]); for(int z=44;z>=0;z-=4){int dd=(int)((cr3w>>z)&0xf);pc((char)(dd<10?'0'+dd:'a'+dd-10));} for(int lv=0;lv<4;lv++){ uint64_t e=t[0]; pc(' ');pc('L');pc((char)('4'-lv));pc('='); for(int z=60;z>=0;z-=4){int dd=(int)((e>>z)&0xf);pc((char)(dd<10?'0'+dd:'a'+dd-10));} if(!(e&1)){const char* np=" NP";for(int z=0;np[z];z++)pc(np[z]);break;} if((e&0x80)&&lv<3){const char* hp=" HUGE";for(int z=0;hp[z];z++)pc(hp[z]);break;} t=(uint64_t*)(uintptr_t)(e&0x000FFFFFFFFFF000ull);} pc(']'); } } { static int sf=0; if(sf++<10 && g_syscall_ctx && g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m0="[SAFE-RIP bytes="; for(int z=0;m0[z];z++)pc(m0[z]); amni_safe_dump(g_flt_rip,16,pc); pc(']'); if(g_flt_rsp>0x10000ull && g_flt_rsp<0x800000000000ull){ int found=0; for(int k=0;k<600 && found<6;k++){ uint64_t v; if(!amni_safe_peek(g_flt_rsp+(uint64_t)k*8ull,&v))continue; if(v<0x1000ull||v>=0x200000000ull)continue; found++; const char* m="[RA k="; for(int z=0;m[z];z++)pc(m[z]); for(int z=8;z>=0;z-=4){int dd=(int)((k>>z)&0xf);pc((char)(dd<10?'0'+dd:'a'+dd-10));} const char* vv=" v="; for(int z=0;vv[z];z++)pc(vv[z]); for(int z=36;z>=0;z-=4){int dd=(int)((v>>z)&0xf);pc((char)(dd<10?'0'+dd:'a'+dd-10));} const char* bb=" b="; for(int z=0;bb[z];z++)pc(bb[z]); amni_safe_dump(v-8ull,10,pc); pc(']'); { uint8_t buf[10]; int ok9=1; for(int z=0;z<10 && ok9;z++){ uint64_t w; if(!amni_safe_peek((v-8ull+(uint64_t)z)&~7ull,&w)){ok9=0;break;} buf[z]=(uint8_t)(w>>((((v-8ull+(uint64_t)z))&7ull)*8)); } if(ok9){ for(int o=0;o<=3;o++){ if(buf[o]==0xFF && (buf[o+1]==0x15||buf[o+1]==0x25)){ int32_t disp=(int32_t)((uint32_t)buf[o+2]|((uint32_t)buf[o+3]<<8)|((uint32_t)buf[o+4]<<16)|((uint32_t)buf[o+5]<<24)); uint64_t nextrip=(v-8ull)+(uint64_t)o+6ull; uint64_t got=nextrip+(int64_t)disp; const char* gg=" GOT@="; for(int z=0;gg[z];z++)pc(gg[z]); for(int z=44;z>=0;z-=4){int dd=(int)((got>>z)&0xf);pc((char)(dd<10?'0'+dd:'a'+dd-10));} uint64_t gval=0; int gok=amni_safe_peek(got,&gval); const char* gv=" gotval="; for(int z=0;gv[z];z++)pc(gv[z]); if(gok){ for(int z=60;z>=0;z-=4){int dd=(int)((gval>>z)&0xf);pc((char)(dd<10?'0'+dd:'a'+dd-10));} } else { const char* na="NP"; while(*na)pc(*na++); } } } } } } } } } extern int amni_linux_kill_current_spawn(int); extern int amni_linux_reexec_on_crash(void); g_reent=0; if(!amni_linux_kill_current_spawn(139)){if(amni_nls_keep_go())return 1;amni_linux_reexec_on_crash();} g_reent=1; } /* RIP executing at near-null = the process jumped through a garbage GOT/IAT slot or clobbered return. Forkstyle CHILD -> SIGSEGV (longjmp away). The MAIN wine proc (work done) -> staged REEXEC so it still hands off to the user .exe (/hellowin.exe) instead of halting. Both longjmp/exec away on success; if neither applies, restore g_reent + fall through to OVMF. */
    { extern uint64_t g_wine_img_base,g_wine_img_end; if((err&0x10ull)&&cr2>=g_wine_img_base&&cr2<g_wine_img_end){ { extern int g_wine_test; static int ifc=0; if(g_wine_test&&ifc<20&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ ifc++; void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[WI-IFETCH-CRASH cr2="; for(int z=0;m[z];z++)pc(m[z]); for(int z=44;z>=0;z-=4){int d=(int)((cr2>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* r=" rip="; for(int z=0;r[z];z++)pc(r[z]); for(int z=44;z>=0;z-=4){int d=(int)((g_flt_rip>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); { extern void amni_lx_dbg_crashctx(void); amni_lx_dbg_crashctx(); } /* round 205: identify WHICH process (tid) is crashing and dump its own saved fork-resume state, to test whether this is the same class of bug the case-57/58 fork-creation comment (linuxabi.c) already describes -- a transient register-save getting clobbered before a forked child resumes. */
              { extern uint64_t g_pf_r12; uint64_t liver12=g_pf_r12; const char* mr12=" liver12="; for(int z=0;mr12[z];z++)pc(mr12[z]); for(int z=44;z>=0;z-=4){int d=(int)((liver12>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} uint64_t f28=0,f48=0; int ok28=amni_safe_peek(liver12+0x28ull,&f28); int ok48=amni_safe_peek(liver12+0x48ull,&f48); const char* m28=" [r12+28]="; for(int z=0;m28[z];z++)pc(m28[z]); if(ok28){for(int z=60;z>=0;z-=4){int d=(int)((f28>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}}else pc('-'); const char* m48=" [r12+48]="; for(int z=0;m48[z];z++)pc(m48[z]); if(ok48){for(int z=60;z>=0;z-=4){int d=(int)((f48>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}}else pc('-'); const char* mm=" R48EQCR2="; for(int z=0;mm[z];z++)pc(mm[z]); pc((char)('0'+(int)(ok48&&f48==cr2))); } /* round 211: g_pf_r12 is the ISR's own prologue-saved LIVE r12 (efi_syscalls.c ~line 1366, "mov %r12, g_pf_r12"), the ACTUAL register the crashing function's own code was using at fault time -- NOT the unrelated fk_r12 from amni_lx_dbg_crashctx (that's a different r12, saved/restored across the OUTER fork-resume mechanism, not this inner function's own runtime state). Directly reads the two fields round 210's own decode identified ([r12+0x28], the accumulating field, and [r12+0x48], the eventual jmp-rax target) to verify their own live values at the exact moment of the crash, testing whether [r12+0x48] itself already holds something close to cr2 (confirming it as the direct source of the bad jump) and whether [r12+0x28]'s own value is consistent with round 209's own N*base+offset numeric pattern. */
              { uint64_t curc3; __asm__ volatile("mov %%cr3,%0":"=r"(curc3)); int i4=(int)((cr2>>39)&0x1ffull),i3=(int)((cr2>>30)&0x1ffull),i2=(int)((cr2>>21)&0x1ffull),i1=(int)((cr2>>12)&0x1ffull);
                uint64_t* t3=(uint64_t*)(uintptr_t)(curc3&0x000FFFFFFFFFF000ull); uint64_t w4=t3[i4]; uint64_t w3=0,w2=0,w1=0; int hw3=0,hw2=0,hw1=0;
                if(w4&1){ t3=(uint64_t*)(uintptr_t)(w4&0x000FFFFFFFFFF000ull); w3=t3[i3]; hw3=1;
                  if((w3&1)&&!(w3&0x80)){ t3=(uint64_t*)(uintptr_t)(w3&0x000FFFFFFFFFF000ull); w2=t3[i2]; hw2=1;
                    if((w2&1)&&!(w2&0x80)){ t3=(uint64_t*)(uintptr_t)(w2&0x000FFFFFFFFFF000ull); w1=t3[i1]; hw1=1; } } }
                const char* mw="[WI-LIVEPT cr3="; for(int z=0;mw[z];z++)pc(mw[z]); for(int z=44;z>=0;z-=4){int d=(int)((curc3>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}
                const char* mw4=" L4="; for(int z=0;mw4[z];z++)pc(mw4[z]); for(int z=60;z>=0;z-=4){int d=(int)((w4>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}
                const char* mw3=" L3="; for(int z=0;mw3[z];z++)pc(mw3[z]); if(hw3){for(int z=60;z>=0;z-=4){int d=(int)((w3>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}}else pc('-');
                const char* mw2=" L2="; for(int z=0;mw2[z];z++)pc(mw2[z]); if(hw2){for(int z=60;z>=0;z-=4){int d=(int)((w2>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}}else pc('-');
                const char* mw1=" L1="; for(int z=0;mw1[z];z++)pc(mw1[z]); if(hw1){for(int z=60;z>=0;z-=4){int d=(int)((w1>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}}else pc('-');
                const char* mwr=(hw1&&(w1&1))?" LIVE-PT-PRESENT":" LIVE-PT-NOT-PRESENT"; for(int z=0;mwr[z];z++)pc(mwr[z]); pc(']');
              } /* round 206: the existing WI-PRE diagnostic (a few lines above this whole block) only ever walks the BOOT/ORIGINAL image's own page tables (g_lx_fw_cr3) -- it reads the live cr3 into a local (curc) but never actually uses it for a walk. This is the missing half: walk the ACTUAL, LIVE cr3 that's active right now, at the exact moment of this crash (the crashing CHILD's own, real, COW'd page tables) -- directly answers whether cr2's own page is genuinely unmapped in the child's own address space (a real COW-fork gap) or whether it IS mapped (meaning the crash isn't about missing memory at all -- the child is executing genuine garbage that happens to already be backed by real memory). */
              { extern uint64_t amni_lx_dbg_crash_retrip(void); uint64_t rr=amni_lx_dbg_crash_retrip(); const char* mr="[WI-RETRIP rr="; for(int z=0;mr[z];z++)pc(mr[z]); for(int z=44;z>=0;z-=4){int d=(int)((rr>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* mb=" bytes="; for(int z=0;mb[z];z++)pc(mb[z]); amni_safe_dump(rr,32,pc); pc(']'); } /* round 207: with both the fs-base (round 205) and COW-mapping-gap (round 206) theories now ruled out, dump the raw instruction bytes at the crashing process's own fork-return point (ret_rip) -- the exact place it resumed executing before eventually crashing at cr2 -- to manually trace the actual computation that produces the bad jump target, rather than continuing to test kernel-side state theories. */
              { if(g_flt_rsp>0x10000ull && g_flt_rsp<0x800000000000ull){ const char* mrs=" rsp="; for(int z=0;mrs[z];z++)pc(mrs[z]); for(int z=44;z>=0;z-=4){int d=(int)((g_flt_rsp>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} int found=0; for(int k=0;k<64 && found<8;k++){ uint64_t v; if(!amni_safe_peek(g_flt_rsp+(uint64_t)k*8ull,&v))continue; if(v<0x1000ull||v>=0x800000000000ull)continue; found++; const char* m2="[WI-STK k="; for(int z=0;m2[z];z++)pc(m2[z]); for(int z=8;z>=0;z-=4){int d=(int)((k>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* v2=" v="; for(int z=0;v2[z];z++)pc(v2[z]); for(int z=44;z>=0;z-=4){int d=(int)((v>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} if(k==0){ const char* pb=" precall="; for(int z=0;pb[z];z++)pc(pb[z]); amni_safe_dump(v-16ull,16,pc); uint8_t cb[5]; int cok=1; for(int z=0;z<5;z++){ uint64_t addr=(v-5ull)+(uint64_t)z; uint64_t w; if(!amni_safe_peek(addr&~7ull,&w)){cok=0;break;} cb[z]=(uint8_t)(w>>((addr&7ull)*8)); } if(cok && cb[0]==0xe8){ int32_t disp=(int32_t)((uint32_t)cb[1]|((uint32_t)cb[2]<<8)|((uint32_t)cb[3]<<16)|((uint32_t)cb[4]<<24)); uint64_t callee=v+(int64_t)disp; const char* ct=" callee="; for(int z=0;ct[z];z++)pc(ct[z]); for(int z=44;z>=0;z-=4){int d=(int)((callee>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* cby=" callee_bytes="; for(int z=0;cby[z];z++)pc(cby[z]); amni_safe_dump(callee,160,pc); } } pc(']'); } } } /* round 210: widened round 208's own 32-byte callee dump to 160 bytes -- the decoded prologue's own "test rax,rax; je +0x3b" branch (at callee+24) jumps to callee+0x55 (85), past the original 32-byte window; this wider dump covers both the fallthrough continuation AND the je-target in one pass, looking specifically for an imul (0x0f 0xaf, or 0x69/0x6b immediate-multiply forms) involving a counter/index register and a base-address-sized value, per round 209's own N*base+offset numerical finding. */ /* round 208: the kernel now computes the call target itself (parsing the e8 rel32 call opcode directly from the precall bytes) and dumps code at that computed callee, rather than relying on error-prone manual hex arithmetic across a round boundary -- continues round 207's own trace one level deeper in the same test cycle. */ /* round 207: also scan the stack near g_flt_rsp (the live RSP at the exact moment of the crash) for plausible pointer-sized values -- if the crash came from a RET instruction popping a garbage return address, or a CALL through a garbage function-table entry, this may reveal the immediate calling context (e.g. a genuine return address one frame up, showing where the bad jump was actually issued from). */
              } } extern int amni_linux_kill_current_spawn(int); extern int amni_linux_reexec_on_crash(void); g_reent=0; if(!amni_linux_kill_current_spawn(139)){if(amni_nls_keep_go())return 1;amni_linux_reexec_on_crash();} g_reent=1; } } /* round 203: re-applying rounds 195-197's own instruction-fetch-crash-detection fix -- needed so the cascade can reach the point where the downstream #UD (round 199's own finding) actually happens, now that round 202's own IST2 fix makes recovering from THAT #UD meaningfully safer to also attempt in the same round. */
    /* overcommit: back any NOT-PRESENT (err bit0==0) fault in the user address range on demand.
       Covers lazy regions, .bss tails, and any Linux-overcommit reliance. Protection faults
       (err bit0==1) and null/low/kernel-half addresses chain to OVMF (real faults). */
    if ((err & 3ull) == 3ull && cr2 >= 0x10000ull && cr2 < 0x800000000000ull) { /* present+write = COW write-protect fault */
        if (amni_cow_fault(cr2)) { g_lazy_faults++; g_reent=0; return 1; }
    }
    if ((err & 1ull) == 0 && cr2 >= 0x10000ull && cr2 < 0x800000000000ull) {
        { extern int g_wine_test; extern uint64_t g_wine_img_base,g_wine_img_end;
          if(g_wine_test&&cr2>=0x100000000ull&&!(cr2>=g_wine_img_base&&cr2<g_wine_img_end)){
            int ntdll_band=(cr2>=0x6ffffff40000ull&&cr2<0x700000000000ull);
            int pe_mod=(cr2>=0x170000000ull&&cr2<0x180000000ull);
            if(ntdll_band||pe_mod){
              int zr2=amni_map_zero_ro2m(cr2&~0xFFFull);
              if(zr2==0){ static int zf=0; if(zf++<80&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[R317-ZP2M cr2=";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);for(int z=44;z>=0;z-=4){int d=(int)((cr2>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}g_syscall_ctx->ser_putc(']');} g_lazy_faults++; g_reent=0; return 1; }
              int zr=amni_map_zero_ro(cr2&~0xFFFull);
              if(zr==0){ static int zf4=0; if(zf4++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[R317-ZP4K cr2=";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);for(int z=44;z>=0;z-=4){int d=(int)((cr2>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}g_syscall_ctx->ser_putc(']');} g_lazy_faults++; g_reent=0; return 1; }
            }
            static uint64_t bulk_cur=0; uint64_t bot=0x100000000ull; uint64_t span=0x200000ull*4096ull;
            if(!bulk_cur||cr2>bulk_cur) bulk_cur=cr2&~0x1FFFFFull;
            if(bulk_cur>=bot){ uint64_t n=0,f=0; uint64_t v=bulk_cur;
              for(int k=0;k<32&&v>=bot;k++){ if(amni_map_zero_ro2m(v)==0)n++; else f++; if(v<bot+span){v=bot;break;} v-=span; }
              bulk_cur=v;
              if(g_syscall_ctx&&g_syscall_ctx->ser_putc){static int bc=0;if(bc++<40){const char* m="[R305-BULK n=";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);
                for(int z=28;z>=0;z-=4){int d=(int)((n>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}
                const char* m2=" f=";for(int z=0;m2[z];z++)g_syscall_ctx->ser_putc(m2[z]);
                for(int z=28;z>=0;z-=4){int d=(int)((f>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}
                const char* m3=" cur=";for(int z=0;m3[z];z++)g_syscall_ctx->ser_putc(m3[z]);
                for(int z=44;z>=0;z-=4){int d=(int)((bulk_cur>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}
                g_syscall_ctx->ser_putc(']');}}
              g_lazy_faults++; g_reent=0; return 1; }
          }
        }
        int mfb_rc = amni_map_from_boot(cr2 & ~0xFFFull);
        if (mfb_rc == 0) { { extern uint64_t g_wine_img_base,g_wine_img_end; static int wis=0; if(wis<10 && cr2>=g_wine_img_base && cr2<g_wine_img_end && g_syscall_ctx && g_syscall_ctx->ser_putc){ wis++; void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[WI-MFB-OK cr2="; for(int z=0;m[z];z++)pc(m[z]); for(int z=44;z>=0;z-=4){int d=(int)((cr2>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}
            { uint64_t curc; __asm__ volatile("mov %%cr3,%0":"=r"(curc)); uint64_t bootc = g_lx_fw_cr3 & 0x000FFFFFFFFFF000ull; int i4=(int)((cr2>>39)&0x1ffull);
              uint64_t* bt=(uint64_t*)(uintptr_t)bootc; uint64_t bpml4e=bt[i4];
              uint64_t* ct=(uint64_t*)(uintptr_t)(curc&0x000FFFFFFFFFF000ull); uint64_t cpml4e=ct[i4];
              const char* mb=" boot_pml4e="; for(int z=0;mb[z];z++)pc(mb[z]); for(int z=60;z>=0;z-=4){int d=(int)((bpml4e>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}
              const char* mc=" cur_pml4e="; for(int z=0;mc[z];z++)pc(mc[z]); for(int z=60;z>=0;z-=4){int d=(int)((cpml4e>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}
              const char* ms=(bpml4e==cpml4e)?" SAME":" DIFFERENT"; for(int z=0;ms[z];z++)pc(ms[z]);
            }
            { uint64_t curc2; __asm__ volatile("mov %%cr3,%0":"=r"(curc2)); int i4=(int)((cr2>>39)&0x1ffull),i3=(int)((cr2>>30)&0x1ffull),i2=(int)((cr2>>21)&0x1ffull),i1=(int)((cr2>>12)&0x1ffull);
              uint64_t* t2=(uint64_t*)(uintptr_t)(curc2&0x000FFFFFFFFFF000ull); uint64_t v4=t2[i4]; uint64_t v3=0,v2=0,v1=0; int hv3=0,hv2=0,hv1=0;
              if(v4&1){ t2=(uint64_t*)(uintptr_t)(v4&0x000FFFFFFFFFF000ull); v3=t2[i3]; hv3=1;
                if((v3&1)&&!(v3&0x80)){ t2=(uint64_t*)(uintptr_t)(v3&0x000FFFFFFFFFF000ull); v2=t2[i2]; hv2=1;
                  if((v2&1)&&!(v2&0x80)){ t2=(uint64_t*)(uintptr_t)(v2&0x000FFFFFFFFFF000ull); v1=t2[i1]; hv1=1; } } }
              const char* mv="[WI-MFB-VERIFY cr2="; for(int z=0;mv[z];z++)pc(mv[z]); for(int z=44;z>=0;z-=4){int d=(int)((cr2>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}
              const char* mv3="  cur_L3="; for(int z=0;mv3[z];z++)pc(mv3[z]); if(hv3){for(int z=60;z>=0;z-=4){int d=(int)((v3>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}}else pc('-');
              const char* mv2=" cur_L2="; for(int z=0;mv2[z];z++)pc(mv2[z]); if(hv2){for(int z=60;z>=0;z-=4){int d=(int)((v2>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}}else pc('-');
              const char* mv1=" cur_L1="; for(int z=0;mv1[z];z++)pc(mv1[z]); if(hv1){for(int z=60;z>=0;z-=4){int d=(int)((v1>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));}}else pc('-');
              const char* mvr=(hv1&&(v1&1))?" CUR-PT-PRESENT":" CUR-PT-NOT-PRESENT"; for(int z=0;mvr[z];z++)pc(mvr[z]);
              { uint64_t rbv=*(volatile uint64_t*)(uintptr_t)cr2; const char* mrb=" readback_ok val="; for(int z=0;mrb[z];z++)pc(mrb[z]); for(int z=60;z>=0;z-=4){int d=(int)((rbv>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} }
              pc(']');
            } /* round 116: does the PTE amni_map_from_boot JUST installed (per [WI-MFB-OK]'s own success path, printed immediately above) actually show PRESENT when the CURRENT cr3's own page tables are re-walked right here, microseconds later, before returning from the fault handler? If CUR-PT-NOT-PRESENT here, the fix's own write never actually took effect despite reporting success (a false positive in amni_map_from_boot's own success path) -- round 83's own kept comment below ("the underlying PTE amni_map_from_boot installs is genuinely wrong/not-present, not a caching artifact") already suspected exactly this for the ORIGINAL livelock; this directly tests it for THIS new one. If CUR-PT-PRESENT here yet the readback (a live, direct memory read of cr2 performed right here, in the SAME cr3/TLB context the CPU will resume into) also succeeds, then the mapping genuinely IS valid at this exact moment -- meaning whatever undoes it must happen LATER, after this handler returns and before the retried instruction re-faults. */
/* round 117: tested a full CR3 reload here (mov cr3,reg; mov reg,cr3, flushing the entire non-global TLB, more aggressive than amni_map_from_boot's own existing invlpg), right after round 116's own [WI-MFB-VERIFY] confirmed the fix's own PTE write genuinely lands and is genuinely readable microseconds after install -- did NOT resolve the fault (identical [pf] count, ~1998, unchanged). Matches round 83's own historical result for the ORIGINAL, different livelock (below) -- this rules out hypervisor/TLB-level staleness beyond invlpg as the explanation for THIS bug too. Reverted (harmless but pointless overhead). Superseded: round 117's own [RIB] diagnostic (added the same round) decisively found the real explanation -- see the round 117 writeup in project_amni_core_wine_real_state.md: g_flt_rip is NOT within the mmap-adjacent code round 115 mistakenly disassembled (that was cr2's own offset, not g_flt_rip's), it's at offset 0x29ce6, 11 bytes past round 106's own cursed-write NOP at 0x29cdb -- movl $0x65,0x10(%rax), where %rax is reloaded from global 0xa2b00 immediately after that SAME global is cached with %rbp's own value at 0x29cd4 (a sibling instruction round 106 never touched). This new fault IS the same still-unexplained bad-rbp mystery from rounds 89-105, surfacing through a different downstream write. */
            pc(']'); } } /* round 83: tested a full CR3 reload here (flush all non-global TLB + paging-structure caches) -- did NOT resolve the fault (identical [pf] livelock persisted), ruling out TLB-staleness. Reverted -- the underlying PTE amni_map_from_boot installs is genuinely wrong/not-present, not a caching artifact. */
        /* round 92: tested a targeted clflush here (BOTH the ORIGINAL faulting instruction's own rip and the faulting cr2's own cache line, right before letting the ISR retry the SAME instruction) -- built cleanly, boot-tested round 94 after a 5-interruption delay, did NOT resolve the fault (identical [pf] livelock persisted, ~1300 occurrences, statistically consistent with every prior round). Reverted -- cache-LINE-level staleness (clflush invalidates a line from all cache levels) is ruled out, joining round 83's own TLB/paging-structure ruling-out. The mystery remains a pure rip-specific phenomenon (rounds 89-91) with no caching-layer explanation found so far. */
        g_lazy_faults++; g_reent=0; return 1; }
        int mh_rc = amni_map_high(cr2 & ~0xFFFull, 1);
        if (mh_rc == 0) { { extern uint64_t g_wine_img_base,g_wine_img_end; static int wis2=0; if(wis2<10 && cr2>=g_wine_img_base && cr2<g_wine_img_end && g_syscall_ctx && g_syscall_ctx->ser_putc){ wis2++; void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[WI-MH-OK cr2="; for(int z=0;m[z];z++)pc(m[z]); for(int z=44;z>=0;z-=4){int d=(int)((cr2>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); } } g_lazy_faults++; g_reent=0; return 1; }
        if (mh_rc != 0) { /* round 127: g_ws_pool AND g_mh_pool both spent (a real, reachable case -- see g_zp_pool_cur's own declaration comment for the ~1.7GB downward-scan pattern that gets here) -- last resort before the FW2/PFfail crash-report path below: map this one page onto a shared zero page instead of failing outright. */
            static int zrc2=0; int zr2 = amni_map_zero_ro2m(cr2 & ~0xFFFull); /* round 128: try the WHOLE-2MB-region fast path first -- succeeds silently on almost every touch (each 2MB region's own first touch backs the rest, so later touches in the same region never even fault again) */
            if (zr2 == 0) { static uint64_t z2n=0; z2n++; if (zrc2++<20 && g_syscall_ctx && g_syscall_ctx->ser_putc) { void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[ZP-MAP2M cr2="; for(int z=0;m[z];z++)pc(m[z]); for(int z=44;z>=0;z-=4){int d=(int)((cr2>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); } else if ((z2n&0x3Full)==0 && g_syscall_ctx && g_syscall_ctx->ser_putc) { /* round 129b: every 64th OUTER-fault call (was every 4096th, round 128b) -- round 129's own batch pre-population (up to 64 regions/fault) cuts the outer-fault count by ~64x for the same coverage, so the old 4096 threshold could go a full test run without ever firing (round 129's own first test: exactly this happened, z2n stayed under 4096 the whole 300s, leaving throughput ambiguous). an UNCAPPED-FREQUENCY liveness ping, separate from the capped-at-20 diagnostic above -- distinguishes "still silently churning through the scan" from "genuinely hung/stuck" during a long test, which the capped print alone can't do (round 128's own first two boot tests, 300s and 600s, both stopped producing ANY new serial output at nearly the identical byte offset -- ambiguous without this). */ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[ZP2M-LIVE n="; for(int z=0;m[z];z++)pc(m[z]); for(int z=44;z>=0;z-=4){int d=(int)((z2n>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* c="c="; for(int z=0;c[z];z++)pc(c[z]); for(int z=44;z>=0;z-=4){int d=(int)((cr2>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); } g_lazy_faults++; g_reent=0; return 1; }
            static int zrc=0; int zr = amni_map_zero_ro(cr2 & ~0xFFFull); /* round 127: falls back here when the 2MB region wasn't fully untouched (e.g. straddles a partially-mapped span) */
            if (zr == 0) { if (zrc++<20 && g_syscall_ctx && g_syscall_ctx->ser_putc) { void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[ZP-MAP cr2="; for(int z=0;m[z];z++)pc(m[z]); for(int z=44;z>=0;z-=4){int d=(int)((cr2>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); } g_lazy_faults++; g_reent=0; return 1; }
        }
        { static int mhdbg=0; if(mhdbg++<10 && cr2>=0x8ff00000ull && cr2<0x90000000ull && g_syscall_ctx && g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[MHDBG mfb="; for(int z=0;m[z];z++)pc(m[z]); for(int z=28;z>=0;z-=4){int d=(int)(((uint64_t)(int64_t)mfb_rc>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m2=" mh="; for(int z=0;m2[z];z++)pc(m2[z]); for(int z=28;z>=0;z-=4){int d=(int)(((uint64_t)(int64_t)mh_rc>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m3=" gwib="; for(int z=0;m3[z];z++)pc(m3[z]); extern uint64_t g_wine_img_base,g_wine_img_end; for(int z=28;z>=0;z-=4){int d=(int)((g_wine_img_base>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m4="-"; for(int z=0;m4[z];z++)pc(m4[z]); for(int z=28;z>=0;z-=4){int d=(int)((g_wine_img_end>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); } }
        if (g_syscall_ctx && g_syscall_ctx->ser_putc) { const char* m="[PFfail@0x"; for(int z=0;m[z];z++) g_syscall_ctx->ser_putc(m[z]); for(int z=44;z>=0;z-=4){int d=(int)((cr2>>z)&0xf); g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));} g_syscall_ctx->ser_putc(']'); }
        if (amni_cr3_is_ppvm()) { extern int amni_linux_kill_current_spawn(int); extern int amni_linux_reexec_on_crash(void); g_reent=0; if(!amni_linux_kill_current_spawn(139)){if(amni_nls_keep_go())return 1;amni_linux_reexec_on_crash();} g_reent=1; } /* unbackable fault inside a ppvm spawn (e.g. the cowfork-child loses the shared pool mapping -> cr2=0xd5f2000) -> SIGSEGV that spawn gracefully so wineboot --init continues, not an OS halt.
           round 68: added the "else reexec" fallback (mirrors the cr2<0x10000 branch just below, which already had this). kill_current_spawn is a no-op (returns 0) whenever the CURRENT context isn't a scheduled g_lx_pend[] forkstyle entry -- which is exactly the state round 66's own fix deliberately puts a fresh top-level wine exec in (g_lx_cur_idx=-1, g_lx_clone_cur=0). Verified via a [PFDBG pv=1 kr=0] diagnostic: amni_cr3_is_ppvm() correctly identifies the CR3 as ppvm, but kill_current_spawn silently does nothing for the top-level process itself -- so the SAME unbacked page fault re-fires forever (the #PF handler resumes the same faulting instruction), which is the real mechanism behind the "spin that eventually corrupts into OVMF" observed at fmn=18 -- not a firmware-jump on the first failure, but an infinite loop with no escape hatch for a top-level (non-spawn) context. Reexec is the SAME safe escape hatch already used for c2000018-class errors (rounds 62-63). */
    }
    if ((err & 1ull) == 0 && cr2 < 0x10000ull) { extern int amni_linux_kill_current_spawn(int); extern int amni_linux_reexec_on_crash(void); g_reent=0; if(!amni_linux_kill_current_spawn(139)){if(amni_nls_keep_go())return 1;amni_linux_reexec_on_crash();} g_reent=1; } /* unhandled near-null DATA deref (cr2<0x10000, e.g. a null-object vtable call). Dropped the amni_cr3_is_ppvm() gate here: kill_current_spawn (cowfork2-forkstyle guard) and reexec_on_crash (g_lx_cur_idx<0 + g_lx_cow2_live guard) are ALREADY self-gated on linux-personality liveness, independent of ppvm-ness -- the ppvm check was over-restrictive and silently skipped a real crash (RIP=0x8005014A CR2=0, observed NOT ppvm) that both fallbacks would otherwise have handled safely. SIGSEGV a forkstyle spawn gracefully (kill longjmps away); else fall back to the staged REEXEC (wineboot->the user .exe) instead of an OVMF halt. Mirrors the g_flt_rip<0x10000 branch's kill-then-reexec pattern. */
    if (cr2 >= 0x10000ull && cr2 < 0xC0000000ull && amni_cr3_is_ppvm()) { /* FALLBACK: an unhandled fault in wine's user range under a ppvm CR3 (the err bits disagreed with reality -- handler saw e=1 present, OVMF saw e=2 not-present). Try COW/emulate then overcommit regardless of err so the page gets backed instead of an OS halt. TEMP widened 0x80000000->0xC0000000 (2026-07-01) to test the new load emulator -- revert to 0x80000000 before ending this round unless proven safe across a full 100s run. */
        { /* GENERAL mov-store emulator: these wine-image stores keep write-faulting on present pages (NOT a WP fault -- clearing CR0.WP doesn't help; a VBox guest-store quirk on the preserved-region pages). Decode `[66/F2/F3/67]* [REX] {88|89|C6|C7} modrm [SIB] [disp] [imm]`, do the store in software (WP off) to cr2 (= the already-computed target), advance RIP past the insn so it can't re-fault. */
            { static int rrc=0; if(rrc<20 && cr2>=0x80000000ull && cr2<0x90000000ull && g_syscall_ctx && g_syscall_ctx->ser_putc){ rrc++; void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[ISR-RACE myn="; for(int z=0;m[z];z++)pc(m[z]); for(int z=28;z>=0;z-=4){int d=(int)((my_entry_n>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m2=" curn="; for(int z=0;m2[z];z++)pc(m2[z]); for(int z=28;z>=0;z-=4){int d=(int)((g_isr_entry_n>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m3=" earlyrip="; for(int z=0;m3[z];z++)pc(m3[z]); for(int z=44;z>=0;z-=4){int d=(int)((my_flt_rip_early>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m4=" nowrip="; for(int z=0;m4[z];z++)pc(m4[z]); for(int z=44;z>=0;z-=4){int d=(int)((g_flt_rip>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']');
                const char* m5="[STACK-DUMP ptr="; for(int z=0;m5[z];z++)pc(m5[z]); for(int z=44;z>=0;z-=4){int d=(int)((g_flt_rip_ptr>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(' ');
                for(int qi=-2;qi<=6;qi++){ uint64_t addr=g_flt_rip_ptr+(uint64_t)(int64_t)(qi*8); uint64_t val=0; int gok=amni_safe_peek(addr,&val); const char* mo="q["; for(int z=0;mo[z];z++)pc(mo[z]); if(qi<0)pc('-'); int aq=qi<0?-qi:qi; pc((char)('0'+aq)); const char* me="]="; for(int z=0;me[z];z++)pc(me[z]); if(gok){ for(int z=60;z>=0;z-=4){int d=(int)((val>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} } else { const char* np="NP"; for(int z=0;np[z];z++)pc(np[z]); } pc(' '); }
                pc(']'); } }
            uint8_t* ip=(uint8_t*)(uintptr_t)g_flt_rip; int p=0, o16=0, ok=0;
            { static int mse=0; if(mse++<60 && g_syscall_ctx && g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[MSE cr2="; for(int z=0;m[z];z++)pc(m[z]); for(int z=44;z>=0;z-=4){int dd=(int)((cr2>>z)&0xf);pc((char)(dd<10?'0'+dd:'a'+dd-10));} const char* r2=" rip="; for(int z=0;r2[z];z++)pc(r2[z]); for(int z=44;z>=0;z-=4){int dd=(int)((g_flt_rip>>z)&0xf);pc((char)(dd<10?'0'+dd:'a'+dd-10));} const char* ib=" ip0-4="; for(int z=0;ib[z];z++)pc(ib[z]); amni_safe_dump(g_flt_rip,4,pc); pc(']'); } }
            if(ip){
                while(ip[p]==0x66||ip[p]==0x67||ip[p]==0xF2||ip[p]==0xF3){ if(ip[p]==0x66)o16=1; p++; }
                int rexW=0,rexR=0; if((ip[p]&0xF0)==0x40){ rexW=(ip[p]>>3)&1; rexR=(ip[p]>>2)&1; p++; }
                uint8_t op=ip[p];
                if(op==0x88||op==0x89||op==0xC6||op==0xC7){
                    p++; uint8_t mr=ip[p]; p++; int mod=mr>>6, rm=mr&7;
                    if(mod!=3){
                        if(rm==4) p++; /* SIB */
                        if(mod==1) p+=1; else if(mod==2) p+=4; else if(mod==0 && rm==5) p+=4; else if(mod==0 && rm==4 && (ip[p-1]&7)==5) p+=4; /* disp */
                        int size=(op==0x88||op==0xC6)?1:(o16?2:(rexW?8:4));
                        uint64_t val=0;
                        if(op==0xC6){ val=ip[p]; p+=1; }
                        else if(op==0xC7){ val=(uint64_t)(int64_t)(*(int32_t*)(ip+p)); p+=4; }
                        else { int reg=((mr>>3)&7)+(rexR?8:0); uint64_t r[16]={g_pf_rax,g_pf_rcx,g_pf_rdx,g_pf_rbx,0,g_pf_rbp,g_pf_rsi,g_pf_rdi,g_pf_r8,g_pf_r9,g_pf_r10,g_pf_r11,g_pf_r12,g_pf_r13,g_pf_r14,g_pf_r15}; val=r[reg]; }
                        uint64_t c0; __asm__ volatile("mov %%cr0,%0":"=r"(c0)); __asm__ volatile("mov %0,%%cr0"::"r"(c0&~0x10000ull):"memory");
                        if(size==1)*(volatile uint8_t*)(uintptr_t)cr2=(uint8_t)val; else if(size==2)*(volatile uint16_t*)(uintptr_t)cr2=(uint16_t)val; else if(size==4)*(volatile uint32_t*)(uintptr_t)cr2=(uint32_t)val; else *(volatile uint64_t*)(uintptr_t)cr2=val;
                        __asm__ volatile("mov %0,%%cr0"::"r"(c0):"memory");
                        if(g_flt_rip_ptr)*(uint64_t*)(uintptr_t)g_flt_rip_ptr = g_flt_rip + (uint64_t)p;
                        ok=1;
                    }
                } else if(op==0x8B){ if(amni_emulate_gpr_load(cr2)) ok=1; }
                else if(op==0x83){ if(amni_emulate_cmp83(cr2)) ok=1; }
            }
            { static int mso=0; if(mso++<60 && g_syscall_ctx && g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[MSE-OK ok="; for(int z=0;m[z];z++)pc(m[z]); pc((char)('0'+ok)); pc(']'); } }
            if(ok){ g_lazy_faults++; g_reent=0; return 1; }
            if(!ok){ /* the GPR mov-store emulator only decodes {0x88,0x89,0xC6,0xC7} -- wine/ntdll's optimized memcpy-style routines also use SSE register stores (0x0F 0x11/0x29 = movups/movaps [mem],xmm), which amni_emulate_sse_store already implements correctly but was only ever wired into the COW write-protect path (err&3==3) -- never into this not-present overcommit path (err bit0==0), so it never got a chance to run here. Walk the page table for a pte pointer and try it too. */
                uint64_t cr3s; __asm__ volatile("mov %%cr3,%0":"=r"(cr3s)); uint64_t* ts=(uint64_t*)(uintptr_t)(cr3s&0x000FFFFFFFFFF000ull); int ixs[4]={(int)((cr2>>39)&0x1ff),(int)((cr2>>30)&0x1ff),(int)((cr2>>21)&0x1ff),(int)((cr2>>12)&0x1ff)}; uint64_t* ptes=0;
                for(int lv=0;lv<4;lv++){ uint64_t e=ts[ixs[lv]]; if(!(e&1ull)){ptes=0;break;} if(lv==3||(e&0x80ull)){ptes=&ts[ixs[lv]];break;} ts=(uint64_t*)(uintptr_t)(e&0x000FFFFFFFFFF000ull); }
                if(ptes && amni_emulate_sse_store(cr2, ptes)) { g_lazy_faults++; g_reent=0; return 1; }
            }
        }
        { uint64_t cr3x; __asm__ volatile("mov %%cr3,%0":"=r"(cr3x)); uint64_t* t=(uint64_t*)(uintptr_t)(cr3x&0x000FFFFFFFFFF000ull); int ix[4]={(int)((cr2>>39)&0x1ff),(int)((cr2>>30)&0x1ff),(int)((cr2>>21)&0x1ff),(int)((cr2>>12)&0x1ff)}; uint64_t c0; __asm__ volatile("mov %%cr0,%0":"=r"(c0)); __asm__ volatile("mov %0,%%cr0"::"r"(c0&~0x10000ull):"memory"); int present=1; for(int lv=0;lv<4;lv++){ uint64_t e=t[ix[lv]]; if(!(e&1ull)){present=0;break;} if(lv==3||(e&0x80ull)){ t[ix[lv]]=e|0x67ull; break; } t[ix[lv]]=e|0x27ull; t=(uint64_t*)(uintptr_t)(e&0x000FFFFFFFFFF000ull); } __asm__ volatile("mov %0,%%cr0"::"r"(c0):"memory"); if(present){ __asm__ volatile("invlpg (%0)"::"r"(cr2):"memory"); g_lazy_faults++; g_reent=0; return 1; } } /* PRESENT but write-faulting on a ppvm wine page = the CPU can't set A/D because the page-table is RO in this CR3 -> force P|RW|US|A on the path + |D on the leaf (WP off) + invlpg so the retried store sticks. */
        if (amni_map_from_boot(cr2 & ~0xFFFull) == 0) { g_lazy_faults++; g_reent=0; return 1; }
        if (amni_map_high(cr2 & ~0xFFFull, 1) == 0) { g_lazy_faults++; g_reent=0; return 1; }
    }
    { static int fw2=0; if(fw2++<6 && g_syscall_ctx && g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; uint64_t cr3w; __asm__ volatile("mov %%cr3,%0":"=r"(cr3w)); uint64_t* t=(uint64_t*)(uintptr_t)(cr3w&0x000FFFFFFFFFF000ull); int ix[4]={(int)((cr2>>39)&0x1ff),(int)((cr2>>30)&0x1ff),(int)((cr2>>21)&0x1ff),(int)((cr2>>12)&0x1ff)}; const char* m="[FW2 cr2="; for(int z=0;m[z];z++)pc(m[z]); for(int z=44;z>=0;z-=4){int dd=(int)((cr2>>z)&0xf);pc((char)(dd<10?'0'+dd:'a'+dd-10));} const char* e2=" err="; for(int z=0;e2[z];z++)pc(e2[z]); pc((char)('0'+(int)(err&7))); const char* r2=" rip="; for(int z=0;r2[z];z++)pc(r2[z]); for(int z=44;z>=0;z-=4){int dd=(int)((g_flt_rip>>z)&0xf);pc((char)(dd<10?'0'+dd:'a'+dd-10));} for(int lv=0;lv<4;lv++){ uint64_t e=t[ix[lv]]; pc(' ');pc('L');pc((char)('4'-lv));pc('='); for(int z=60;z>=0;z-=4){int dd=(int)((e>>z)&0xf);pc((char)(dd<10?'0'+dd:'a'+dd-10));} if(!(e&1ull)){const char* np=" NP";for(int z=0;np[z];z++)pc(np[z]);break;} const char* nxs=(e&0x8000000000000000ull)?" NX":" nx0"; for(int z=0;nxs[z];z++)pc(nxs[z]); if((e&0x80ull)&&lv<3){const char* hp=" HUGE";for(int z=0;hp[z];z++)pc(hp[z]);break;} t=(uint64_t*)(uintptr_t)(e&0x000FFFFFFFFFF000ull);} const char* ib=" ibytes="; for(int z=0;ib[z];z++)pc(ib[z]); amni_safe_dump(g_flt_rip,12,pc); const char* rb=" pfrbp="; for(int z=0;rb[z];z++)pc(rb[z]); for(int z=60;z>=0;z-=4){int dd=(int)((g_pf_rbp>>z)&0xf);pc((char)(dd<10?'0'+dd:'a'+dd-10));} const char* ra=" pfrax="; for(int z=0;ra[z];z++)pc(ra[z]); for(int z=60;z>=0;z-=4){int dd=(int)((g_pf_rax>>z)&0xf);pc((char)(dd<10?'0'+dd:'a'+dd-10));} { extern uint64_t g_lx_ppvm_bump; extern uint64_t g_ws_pool_cur,g_ws_pool_end; const char* pb=" ppvmbump="; for(int z=0;pb[z];z++)pc(pb[z]); for(int z=44;z>=0;z-=4){int dd=(int)((g_lx_ppvm_bump>>z)&0xf);pc((char)(dd<10?'0'+dd:'a'+dd-10));} const char* wp=" wspool="; for(int z=0;wp[z];z++)pc(wp[z]); for(int z=44;z>=0;z-=4){int dd=(int)((g_ws_pool_cur>>z)&0xf);pc((char)(dd<10?'0'+dd:'a'+dd-10));} } pc(']'); } }
    {uint64_t fr=g_flt_rip?g_flt_rip:my_flt_rip_early;int poison=((cr2>=0xffffffff00000000ull)||(cr2>=0xffffffffffff0000ull)||(cr2>=0x0000800000000000ull&&cr2<0xffff800000000000ull)||cr2==~0ull||((cr2&0x0000ffffffffffffull)>=0x0000ffffffff0000ull)||((int64_t)cr2<0&&cr2<0xffff800000000000ull));if(poison){if(g_syscall_ctx&&g_syscall_ctx->ser_putc){static int fg;if(fg++<8){const char*m="[R333-FW2-GO]";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);}}extern uint64_t amni_linux_ud_resume_rip(void);extern void amni_linux_ud_yield(void);uint64_t go=amni_linux_ud_resume_rip();uint64_t yld=(uint64_t)(uintptr_t)amni_linux_ud_yield;if(!go||go==fr||go+2ull==fr||go+8ull==fr||(go>=0x3f000000ull&&go<0x40000000ull))go=yld;if(g_flt_rip_ptr)*(volatile uint64_t*)(uintptr_t)g_flt_rip_ptr=go;g_reent=0;return 1;}}
    g_reent=0; return 0;
}
extern void amni_lazy_pf_isr(void);
__asm__(
".globl amni_lazy_pf_isr\n"
"amni_lazy_pf_isr:\n"
"  push %rax\n  mov %cr2, %rax\n  mov %rax, g_pf_cr2_veryearly(%rip)\n  pop %rax\n"
"  mov %rbx, g_pf_rbx(%rip)\n  mov %rdx, g_pf_rdx(%rip)\n"
"  mov %rbp, g_pf_rbp(%rip)\n  mov %r8, g_pf_r8(%rip)\n  mov %r9, g_pf_r9(%rip)\n  mov %r10, g_pf_r10(%rip)\n  mov %r11, g_pf_r11(%rip)\n  mov %r12, g_pf_r12(%rip)\n  mov %r13, g_pf_r13(%rip)\n  mov %r14, g_pf_r14(%rip)\n  mov %r15, g_pf_r15(%rip)\n"
"  push %rbp\n  push %rax\n  push %rcx\n  push %rdx\n  push %rsi\n  push %rdi\n  push %r8\n  push %r9\n  push %r10\n  push %r11\n"
"  mov g_pf_cr2_veryearly(%rip), %rcx\n" /* round 124d: THE REAL FIX -- round 124c's own attempt set %rdi/%rsi, assuming System V calling convention, but this build targets x86_64-unknown-windows -> clang uses the MICROSOFT x64 ABI (first two integer args in %rcx,%rdx, NOT %rdi,%rsi). Confirmed by objdumping amni_lazy_pf's own compiled prologue: it moves %rcx->%rsi (cr2) and %rdx->%r13 (err). The ORIGINAL "mov %cr2,%rdi"/"mov ...,%rsi" (and round 124c's replacement) were setting registers amni_lazy_pf never actually reads as its own parameters -- cr2 has ACTUALLY been reading the interrupted code's own leftover %rcx this entire time (pushed/restored intact by this same stub, never otherwise set), not the hardware %cr2 register at all. This is why it looked deterministic (this OS is fully deterministic, so leftover %rcx was ALSO reproducible) yet never matched rax+0x10. Safe to set %rcx/%rdx here, after the push sequence already saved their TRUE original values to the stack for both diagnostic capture (g_pf_rcx, line below) and eventual restoration (the pop sequence below restores from the SAVED STACK values, not from post-call register state, so amni_lazy_pf is free to clobber %rcx/%rdx as any C function may). */
"  mov 80(%rsp), %rdx\n"
"  mov 88(%rsp), %rax\n  mov %rax, g_flt_rip(%rip)\n"
"  mov 112(%rsp), %rax\n  mov %rax, g_flt_rsp(%rip)\n"
"  lea 88(%rsp), %rax\n  mov %rax, g_flt_rip_ptr(%rip)\n"
"  mov 64(%rsp), %rax\n  mov %rax, g_pf_rax(%rip)\n"
"  mov 56(%rsp), %rax\n  mov %rax, g_pf_rcx(%rip)\n"
"  mov 40(%rsp), %rax\n  mov %rax, g_pf_rsi(%rip)\n"
"  mov 32(%rsp), %rax\n  mov %rax, g_pf_rdi(%rip)\n"
"  fxsave g_xmm_save(%rip)\n"
"  mov %rsp, %rbp\n"
"  and $-16, %rsp\n  sub $32, %rsp\n"
"  call amni_lazy_pf\n"
"  mov %rbp, %rsp\n"
"  test %eax, %eax\n"
"  jz 1f\n"
"  fxrstor g_xmm_save(%rip)\n"
"  pop %r11\n  pop %r10\n  pop %r9\n  pop %r8\n  pop %rdi\n  pop %rsi\n  pop %rdx\n  pop %rcx\n  pop %rax\n  pop %rbp\n"
"  add $8, %rsp\n  iretq\n"
"1:\n"
"  pop %r11\n  pop %r10\n  pop %r9\n  pop %r8\n  pop %rdi\n  pop %rsi\n  pop %rdx\n  pop %rcx\n  pop %rax\n  pop %rbp\n"
"  jmp *g_ovmf_pf_handler(%rip)\n"
);
uint64_t g_df_rip=0, g_df_err=0, g_ovmf_df_handler=0;
void amni_df_log(void){ extern int g_wine_test; if(g_wine_test){ raw_ser_puts("[DF-ENTRY rip="); raw_ser_hex64(g_df_rip); raw_ser_puts(" err="); raw_ser_hex64(g_df_err); raw_ser_puts("]"); } }
extern void amni_df_isr(void);
__asm__(
".globl amni_df_isr\n"
"amni_df_isr:\n"
"  push %rax\n"
"  mov 16(%rsp), %rax\n  mov %rax, g_df_rip(%rip)\n"
"  mov 8(%rsp), %rax\n  mov %rax, g_df_err(%rip)\n"
"  mov %rsp, %rbp\n"
"  and $-16, %rsp\n  sub $32, %rsp\n"
"  call amni_df_log\n"
"  mov %rbp, %rsp\n"
"  pop %rax\n"
"  jmp *g_ovmf_df_handler(%rip)\n"
);
static int g_df_installed = 0;
void amni_df_install(void) {
    if (g_df_installed) return;
    struct __attribute__((packed)) { uint16_t limit; uint64_t base; } idtr;
    __asm__ volatile("sidt %0" : "=m"(idtr));
    uint8_t* gate = (uint8_t*)(uintptr_t)idtr.base + 8 * 16;
    g_ovmf_df_handler = (uint64_t)(*(uint16_t*)(gate + 0)) | ((uint64_t)(*(uint16_t*)(gate + 6)) << 16) | ((uint64_t)(*(uint32_t*)(gate + 8)) << 32);
    uint64_t my = (uint64_t)(uintptr_t)&amni_df_isr;
    gate[0] = (uint8_t)my; gate[1] = (uint8_t)(my >> 8);
    gate[4] = 1; /* IST=1: reuse the SAME IST1 stack #PF already uses (round 34 confirmed mapped+working) */
    gate[6] = (uint8_t)(my >> 16); gate[7] = (uint8_t)(my >> 24);
    *(uint32_t*)(gate + 8) = (uint32_t)(my >> 32);
    g_df_installed = 1;
    { extern int g_wine_test; if (g_wine_test) { raw_ser_puts("[DF-INSTALLED my="); raw_ser_hex64(my); raw_ser_puts(" orig="); raw_ser_hex64(g_ovmf_df_handler); raw_ser_puts("]"); } }
}
static uint8_t g_ovmf_pf_gate[16]; static int g_lazy_installed = 0;
static int g_ud_installed=0; /* round 202: moved up from its own original spot right before amni_ud_install (much later in this file) so amni_lazy_pf_install, defined here, can see it -- amni_ud_install itself still sets it, unchanged. */
void amni_lazy_pf_install(void) {
    if (g_lazy_installed) return;
    struct __attribute__((packed)) { uint16_t limit; uint64_t base; } idtr;
    __asm__ volatile("sidt %0" : "=m"(idtr));
    uint8_t* gate = (uint8_t*)(uintptr_t)idtr.base + 14 * 16;
    for (int i = 0; i < 16; i++) g_ovmf_pf_gate[i] = gate[i];
    g_ovmf_pf_handler = (uint64_t)(*(uint16_t*)(gate + 0)) | ((uint64_t)(*(uint16_t*)(gate + 6)) << 16) | ((uint64_t)(*(uint32_t*)(gate + 8)) << 32);
    uint64_t my = (uint64_t)(uintptr_t)&amni_lazy_pf_isr;
    int ist_ok = 0;
    { /* TSS + IST1 for #PF gate 14: the ISR's register pushes land on the FAULTING app's stack; a wine/ntdll fault with a COW'd/bad RSP double-faults to OVMF before amni_lazy_pf runs. A dedicated IST stack makes the CPU use a known-good stack for the #PF frame. Build a new GDT (copy OVMF's + a TSS descriptor), lgdt+ltr, set gate-14 IST=1. */
        efi_physical_address_t istp=0, tssp=0, gdtp=0;
        if (g_syscall_ctx && g_syscall_ctx->bs &&
            amni_bs_ap(0, EfiLoaderData, 8, &istp)==EFI_SUCCESS && istp &&
            amni_bs_ap(0, EfiLoaderData, 1, &tssp)==EFI_SUCCESS && tssp &&
            amni_bs_ap(0, EfiLoaderData, 1, &gdtp)==EFI_SUCCESS && gdtp) {
            uint8_t* tss=(uint8_t*)(uintptr_t)tssp; for(int i=0;i<104;i++)tss[i]=0;
            *(uint64_t*)(tss+36)=istp+8*4096ull; *(uint16_t*)(tss+102)=104; /* IST1 = top of an 8-page stack; iomap=limit */
            { /* round 202: also give #UD (gate 6) its own dedicated IST2 stack, same reasoning as #PF's own IST1 above -- a genuine crash (process jumped to garbage) could have a bad/unmapped RSP, and #UD never had ANY IST protection before this (confirmed via round 201's own direct testing: #PF genuinely has fresh IST=1 for wine64's entire execution, re-established here on EVERY "linux <command>" invocation since this whole function reruns fresh each time; #UD, installed once permanently by amni_ud_install, never touched its own gate's IST field at all). Placed HERE (inside amni_lazy_pf_install, which reruns fresh right before every single Linux-binary execution) rather than inside amni_ud_install itself (which only runs once, early, BEFORE any Linux binary has executed yet this boot -- confirmed via round 201's own live testing that the task register isn't even valid yet at that point, the precise reason that round's own first attempt silently failed). Only touches the #UD gate's own IST field if amni_ud_install has ALREADY run (g_ud_installed) -- on the first ever call (before amni_ud_install runs) this just pre-populates the stack for later use once #UD gets installed. */
                efi_physical_address_t istp2=0;
                if(amni_bs_ap(0,EfiLoaderData,8,&istp2)==EFI_SUCCESS && istp2){
                    *(uint64_t*)(tss+44)=istp2+8*4096ull; /* IST2 = top of a second, separate 8-page stack */
                    if(g_ud_installed){
                        uint8_t* udgate=(uint8_t*)(uintptr_t)idtr.base+6*16;
                        udgate[4]=(uint8_t)((udgate[4]&~0x07)|0x02); /* #UD uses IST2 (separate from #PF's own IST1) */
                        if(g_syscall_ctx->ser_putc){ const char* m="[UD-IST2 istp2=0x"; for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]); for(int z=44;z>=0;z-=4){int x=(int)(((uint64_t)istp2>>z)&0xf);g_syscall_ctx->ser_putc((char)(x<10?'0'+x:'a'+x-10));} g_syscall_ctx->ser_putc(']'); }
                    }
                }
            }
            struct __attribute__((packed)) { uint16_t limit; uint64_t base; } gr; __asm__ volatile("sgdt %0":"=m"(gr));
            uint8_t* ng=(uint8_t*)(uintptr_t)gdtp; int olen=(int)gr.limit+1; for(int i=0;i<olen;i++)ng[i]=((uint8_t*)(uintptr_t)gr.base)[i];
            int sel=(olen+7)&~7; uint8_t* d=ng+sel; uint64_t b=(uint64_t)tssp;
            d[0]=0x67;d[1]=0;d[2]=(uint8_t)b;d[3]=(uint8_t)(b>>8);d[4]=(uint8_t)(b>>16);d[5]=0x89;d[6]=0;d[7]=(uint8_t)(b>>24);*(uint32_t*)(d+8)=(uint32_t)(b>>32);*(uint32_t*)(d+12)=0;
            struct __attribute__((packed)) { uint16_t limit; uint64_t base; } ngr; ngr.limit=(uint16_t)(sel+16-1); ngr.base=(uint64_t)gdtp;
            __asm__ volatile("lgdt %0"::"m"(ngr):"memory");
            __asm__ volatile("ltr %0"::"r"((uint16_t)sel):"memory");
            ist_ok=1;
            if (g_syscall_ctx->ser_putc){ const char* m="[IST sel=0x"; for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]); for(int z=12;z>=0;z-=4){int x=(sel>>z)&0xf;g_syscall_ctx->ser_putc((char)(x<10?'0'+x:'a'+x-10));} g_syscall_ctx->ser_putc(']'); }
            { extern int g_wine_test; if(g_wine_test){ raw_ser_puts("[IST1-STACK istp="); raw_ser_hex64((uint64_t)istp); raw_ser_puts(" top="); raw_ser_hex64((uint64_t)(istp+8*4096ull)); raw_ser_puts(" tssp="); raw_ser_hex64((uint64_t)tssp); raw_ser_puts(" gdtp="); raw_ser_hex64((uint64_t)gdtp); raw_ser_puts("]"); } }
        }
    }
    uint64_t cr0; __asm__ volatile("mov %%cr0,%0" : "=r"(cr0)); __asm__ volatile("mov %0,%%cr0" :: "r"(cr0 & ~0x10000ull) : "memory");
    *(uint16_t*)(gate + 0) = (uint16_t)(my & 0xFFFF);
    *(uint16_t*)(gate + 6) = (uint16_t)((my >> 16) & 0xFFFF);
    *(uint32_t*)(gate + 8) = (uint32_t)(my >> 32);
    if (ist_ok) gate[4] = (uint8_t)((gate[4] & ~0x07) | 0x01); /* #PF uses IST1 */
    __asm__ volatile("mov %0,%%cr0" :: "r"(cr0) : "memory");
    g_lazy_installed = 1;
    if (g_syscall_ctx && g_syscall_ctx->ser_putc) { const char* m="[pf-install ovmf=0x"; for(int z=0;m[z];z++) g_syscall_ctx->ser_putc(m[z]); for(int z=44;z>=0;z-=4){int d=(int)((g_ovmf_pf_handler>>z)&0xf); g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));} const char* mm=" my=0x"; for(int z=0;mm[z];z++) g_syscall_ctx->ser_putc(mm[z]); for(int z=44;z>=0;z-=4){int d=(int)((my>>z)&0xf); g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));} g_syscall_ctx->ser_putc(']'); g_syscall_ctx->ser_putc('\r'); g_syscall_ctx->ser_putc('\n'); }
}
static int g_ud_done=0;static int g_ud_ret0_arm=0;uint64_t g_ud_ret0_go=0;
uint64_t g_ud_v[8];
__attribute__((used)) char g_r333_peud[12]="[R333-PEUD]";
__attribute__((used)) char g_r333_midud[13]="[R333-MIDUD]";
__attribute__((used)) char g_r333_mid3g[13]="[R333-MID3G]";
__attribute__((used)) char g_r333_gp[10]="[R333-GP]";
__attribute__((used)) char g_r333_pf1[11]="[R333-PF1]";
__attribute__((used)) char g_r333_pe6g[13]="[R333-PE6G]";
__attribute__((used)) char g_r333_ud18[13]="[R333-UD18]";
__attribute__((used)) char g_r333_pf1s[16]="[R333-PF1-SKIP]";
__attribute__((used)) char g_r333_pf1rw[14]="[R333-PF1-RW]";
__attribute__((used)) char g_r333_pf1nc[13]="[R333-PF1-NC]";
__attribute__((used)) char g_r333_ss[10]="[R333-SS]";
__attribute__((used)) char g_r333_noskgo[15]="[R333-NOSK-GO]";
__attribute__((used)) char g_r333_db[10]="[R333-DB]";
__attribute__((used)) char g_r333_fw2go[16]="[R333-FW2-GO]";
__attribute__((used)) char g_r333_yld[11]="[R333-YLD]";
extern uint64_t amni_ud_near_null(uint64_t rip);
uint64_t amni_ud_dump(void){
  uint64_t rip=g_ud_v[0];
  {extern int amni_linux_hmap_armed(void);extern int amni_linux_hrun_go(void);extern uint64_t amni_linux_hud_rip(void);if(amni_linux_hmap_armed()&&(amni_linux_hrun_go()||(rip>=0x400000ull&&rip<0x410000ull))){void(*pc)(char)=(g_syscall_ctx&&g_syscall_ctx->ser_putc)?g_syscall_ctx->ser_putc:0;if(pc){const char* p="[R333-HUD]";while(*p)pc(*p++);}return amni_linux_hud_rip();}}
  if (rip && rip < 0x100000ull){ static const char nn[]="[R333-NOSK-UD][R333-UDDUMP-NN]"; (void)nn; return amni_ud_near_null(rip);}
  if((rip>=0x4000000ull&&rip<0x8000000ull)||(rip>=0x3f000000ull&&rip<0x50000000ull)){ void(*pc)(char)=(g_syscall_ctx&&g_syscall_ctx->ser_putc)?g_syscall_ctx->ser_putc:0; static int mc; if(pc&&mc++<4){const char* p=g_r333_midud;while(*p)pc(*p++);} return amni_ud_near_null(rip);}
  { extern int amni_linux_nls_keep(void); if(amni_linux_nls_keep()&&rip>=0x80000000ull&&rip<0x100000000ull){ void(*pc)(char)=(g_syscall_ctx&&g_syscall_ctx->ser_putc)?g_syscall_ctx->ser_putc:0; static int m3; if(pc&&m3++<4){const char* p=g_r333_mid3g;while(*p)pc(*p++);} return amni_ud_near_null(rip);} }
  if (rip>=0x60000000000ull&&rip<0x800000000000ull){ void(*pc)(char)=(g_syscall_ctx&&g_syscall_ctx->ser_putc)?g_syscall_ctx->ser_putc:0; static int pe; if(pc&&pe<4){const char* p=g_r333_peud;while(*p)pc(*p++);} pe++; {extern int amni_linux_nls_keep(void);extern void amni_linux_ud_yield(void);extern void amni_linux_wake_all(void);if(amni_linux_nls_keep()&&pe>=4){if(pc){static int yl;if(yl++<8){const char* y=g_r333_yld;while(*y)pc(*y++);}}amni_linux_wake_all();return (uint64_t)(uintptr_t)amni_linux_ud_yield;}} return amni_ud_near_null(rip);}
  { if(rip>=0x170000000ull&&rip<0x200000000ull){ void(*pc)(char)=(g_syscall_ctx&&g_syscall_ctx->ser_putc)?g_syscall_ctx->ser_putc:0; static int p6; if(pc&&p6++<8){const char* p=g_r333_pe6g;while(*p)pc(*p++);} return amni_ud_near_null(rip);} }
  if(rip>=0x18000000000ull&&rip<0x19000000000ull){ void(*pc)(char)=(g_syscall_ctx&&g_syscall_ctx->ser_putc)?g_syscall_ctx->ser_putc:0; static int p8; if(pc&&p8++<8){const char* p=g_r333_ud18;while(*p)pc(*p++);} return amni_ud_near_null(rip);}
  { extern int g_wine_test; if(g_wine_test&&rip&&((rip>0x10000ull&&rip<0x140000000ull)||(rip>=0x18000000000ull&&rip<0x19000000000ull))){ uint64_t w0=0; int skipk=0; { extern int amni_linux_nls_keep(void); if(amni_linux_nls_keep())skipk=1; } if(rip>=0x18000000000ull&&rip<0x19000000000ull&&amni_safe_peek(rip,&w0)&&((w0&0xffffull)==0x0b0full)) skipk=1; if(!skipk){ extern int amni_linux_kill_current_spawn(int); extern int amni_linux_reexec_on_crash(void); if(!amni_linux_kill_current_spawn(139)) amni_linux_reexec_on_crash(); } } } /* round 203: widen recovery to also cover a mid-range garbage RIP (round 173's own ~0xDD650552 and round 199's own ~0xdd75754a, both observed in this exact range -- "the process jumped through a garbage GOT/IAT slot" pattern, same as near-null, just landing higher). Gated below this kernel's own image base (0x140000000) so a genuine bug in THIS kernel's own code (which only ever runs at or above that address) is never mistaken for a crashed user process and silently "recovered" instead of properly halting/dumping -- and gated on g_wine_test so this wider recovery only applies during wine testing, not for unrelated Linux binaries that might hit #UD for a different, legitimate reason. The PRIOR attempt at this same widening (comment above) regressed WITHOUT round 202's own new IST2 protection for this ISR -- that protection is now in place, making this meaningfully safer to attempt than the round it was tried and reverted. */
  void(*sp)(char)=(g_syscall_ctx&&g_syscall_ctx->ser_putc)?g_syscall_ctx->ser_putc:0;
  if(!g_ud_done && sp){g_ud_done=1;{ extern void amni_lx_dump_syshist(void); amni_lx_dump_syshist(); }const char* hx="0123456789abcdef";const char* m;const char* nm[6]={" rip=0x"," cs=0x"," rfl=0x"," f3=0x"," f4=0x"," rcx=0x"};
    m="\r\n[#UD";while(*m)sp(*m++);
    for(int k=0;k<6;k++){sp('\r');sp('\n');m=nm[k];while(*m)sp(*m++);for(int z=60;z>=0;z-=4)sp(hx[(g_ud_v[k]>>z)&0xf]);}
    m="\r\n code=";while(*m)sp(*m++);for(int i=0;i<16;i++){uint8_t x=*(volatile uint8_t*)(uintptr_t)(rip+i);sp(hx[x>>4]);sp(hx[x&0xf]);sp(' ');}
    m="\r\n callee=";while(*m)sp(*m++);{uint8_t* fp=(uint8_t*)(uintptr_t)(rip-0x48);for(int i=0;i<0x70;i++){uint8_t b=fp[i];sp(hx[b>>4]);sp(hx[b&0xf]);sp(' ');}}
    sp('\r');sp('\n');
    { uint64_t udrsp=g_ud_v[3]; if(udrsp>0x10000ull && udrsp<0x800000000000ull){ int found=0; for(int k=0;k<600 && found<8;k++){ uint64_t v; if(!amni_safe_peek(udrsp+(uint64_t)k*8ull,&v))continue; if(v<0x1000ull||v>=0x800000000000ull)continue; found++; const char* m2="[SK k="; while(*m2)sp(*m2++); for(int z=8;z>=0;z-=4)sp(hx[(k>>z)&0xf]); const char* vv=" v="; while(*vv)sp(*vv++); for(int z=44;z>=0;z-=4)sp(hx[(v>>z)&0xf]); sp(']'); } } }
  }
  { extern int g_wine_test; if(g_wine_test&&((rip>=0x60000000000ull&&rip<0x800000000000ull)||(rip>=0x18000000000ull&&rip<0x19000000000ull)||(rip>=0x170000000ull&&rip<0x200000000ull))){ uint8_t* ip=(uint8_t*)(uintptr_t)rip; if(ip[0]==0x0f&&ip[1]==0x0b){ uint64_t cr0u; __asm__ volatile("mov %%cr0,%0":"=r"(cr0u)); __asm__ volatile("mov %0,%%cr0"::"r"(cr0u&~0x10000ull):"memory"); uint64_t go=rip; if(ip[8]==0xb8){ip[0]=0x90;ip[1]=0x90;ip[8]=0x31;ip[9]=0xc0;ip[10]=0x90;ip[11]=0x90;ip[12]=0x90;go=rip+8ull;}else{ip[0]=0x31;ip[1]=0xc0;ip[2]=0x90;} g_ud_done=0;g_ud_ret0_arm=1;g_ud_ret0_go=go; __asm__ volatile("mov %0,%%cr0"::"r"(cr0u):"memory"); if(sp){static int us=0;if(us++<40){const char* m="[R333-UD-RET0 rip=";while(*m)sp(*m++);const char* hx="0123456789abcdef";for(int z=44;z>=0;z-=4)sp(hx[(rip>>z)&0xf]);const char* m2=" epi=";while(*m2)sp(*m2++);for(int z=44;z>=0;z-=4)sp(hx[(go>>z)&0xf]);sp(']');}} return go; } } }
  uint64_t scp=0;for(int i=-16;i<=-2;i++){uint8_t* q=(uint8_t*)(uintptr_t)(rip+i);if(q[0]==0x0f&&q[1]==0x05){scp=rip+(uint64_t)(int64_t)i;break;}}
  if(scp && *(volatile uint8_t*)(uintptr_t)rip==0xff){
    uint64_t ea=scp+2;uint8_t* p=(uint8_t*)(uintptr_t)ea;
    if(p[0]==0x00||p[0]==0xff){
      uint64_t cr0;__asm__ volatile("mov %%cr0,%0":"=r"(cr0));__asm__ volatile("mov %0,%%cr0"::"r"(cr0&~0x10000ull):"memory");
      p[0]=0x48;p[1]=0x83;p[2]=0xc4;p[3]=0x28;p[4]=0x5b;p[5]=0x41;p[6]=0x5c;p[7]=0xc3;
      __asm__ volatile("mov %0,%%cr0"::"r"(cr0):"memory");
      if(sp){const char* m="[#UD-SHIM: patched mmap epilogue, returning rax]\r\n";for(int z=0;m[z];z++)sp(m[z]);}
      return ea;
    }
  }
  if (rip && rip < 0x100000ull) return amni_ud_near_null(rip);
  return 0;
}
extern void amni_ud_isr(void);
extern void amni_gp_isr(void);
extern void amni_db_isr(void);
uint64_t amni_db_fix(void){void(*pc)(char)=(g_syscall_ctx&&g_syscall_ctx->ser_putc)?g_syscall_ctx->ser_putc:0;if(pc){static int db;if(db++<8){const char* p=g_r333_db;while(*p)pc(*p++);}}extern void amni_linux_wake_all(void);amni_linux_wake_all();extern uint64_t amni_linux_ud_resume_rip(void);uint64_t go=amni_linux_ud_resume_rip();return go;}
__asm__(".globl amni_ud_isr\n.globl amni_ud_near_null\namni_ud_isr:\n  push %rbp\n  push %rax\n  push %rcx\n  push %rdx\n  push %rsi\n  push %rdi\n  push %r8\n  push %r9\n  push %r10\n  push %r11\n  mov 80(%rsp),%rax\n  mov %rax,g_ud_v+0(%rip)\n  mov 88(%rsp),%rax\n  mov %rax,g_ud_v+8(%rip)\n  mov 96(%rsp),%rax\n  mov %rax,g_ud_v+16(%rip)\n  mov 104(%rsp),%rax\n  mov %rax,g_ud_v+24(%rip)\n  mov 112(%rsp),%rax\n  mov %rax,g_ud_v+32(%rip)\n  mov 56(%rsp),%rax\n  mov %rax,g_ud_v+40(%rip)\n  mov %rsp,%rbp\n  and $-16,%rsp\n  sub $32,%rsp\n  mov g_ud_v+0(%rip),%rax\n  cmp $0x100000,%rax\n  jae 1f\n  mov %rax,%rcx\n  call amni_ud_near_null\n  jmp 4f\n1:\n  call amni_ud_dump\n4:\n  mov %rbp,%rsp\n  test %rax,%rax\n  jz 2f\n  mov %rax,80(%rsp)\n  pop %r11\n  pop %r10\n  pop %r9\n  pop %r8\n  pop %rdi\n  pop %rsi\n  pop %rdx\n  pop %rcx\n  pop %rax\n  pop %rbp\n  iretq\n2: cli\n3: hlt\n  jmp 3b\n");
void amni_ud_install(void){
  if(g_ud_installed)return;g_ud_installed=1;
  struct __attribute__((packed)){uint16_t limit;uint64_t base;} idtr;__asm__ volatile("sidt %0":"=m"(idtr));
  uint8_t* gate=(uint8_t*)(uintptr_t)idtr.base+6*16;
  uint64_t my=(uint64_t)(uintptr_t)&amni_ud_isr;
  uint64_t cr0;__asm__ volatile("mov %%cr0,%0":"=r"(cr0));__asm__ volatile("mov %0,%%cr0"::"r"(cr0&~0x10000ull):"memory");
  *(uint16_t*)(gate+0)=(uint16_t)(my&0xFFFF);*(uint16_t*)(gate+6)=(uint16_t)((my>>16)&0xFFFF);*(uint32_t*)(gate+8)=(uint32_t)(my>>32);
  __asm__ volatile("mov %0,%%cr0"::"r"(cr0):"memory");
  if(g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[#UD hook installed]\r\n";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);}
  {uint8_t* gg=(uint8_t*)(uintptr_t)idtr.base+13*16;uint64_t gy=(uint64_t)(uintptr_t)&amni_gp_isr;*(uint16_t*)(gg+0)=(uint16_t)(gy&0xFFFF);*(uint16_t*)(gg+6)=(uint16_t)((gy>>16)&0xFFFF);*(uint32_t*)(gg+8)=(uint32_t)(gy>>32);if(g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[R333-GP hook]\r\n";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);}}
  {uint8_t* sg=(uint8_t*)(uintptr_t)idtr.base+12*16;uint64_t sy=(uint64_t)(uintptr_t)&amni_gp_isr;*(uint16_t*)(sg+0)=(uint16_t)(sy&0xFFFF);*(uint16_t*)(sg+6)=(uint16_t)((sy>>16)&0xFFFF);*(uint32_t*)(sg+8)=(uint32_t)(sy>>32);if(g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[R333-SS hook]\r\n";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);}}
  {uint8_t* dg=(uint8_t*)(uintptr_t)idtr.base+1*16;uint64_t dy=(uint64_t)(uintptr_t)&amni_db_isr;*(uint16_t*)(dg+0)=(uint16_t)(dy&0xFFFF);*(uint16_t*)(dg+6)=(uint16_t)((dy>>16)&0xFFFF);*(uint32_t*)(dg+8)=(uint32_t)(dy>>32);if(g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[R333-DB hook]\r\n";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);}}
}
__asm__(".globl amni_db_isr\namni_db_isr:\n  push %rbp\n  push %rax\n  push %rcx\n  push %rdx\n  push %rsi\n  push %rdi\n  push %r8\n  push %r9\n  push %r10\n  push %r11\n  mov %rsp,%rbp\n  and $-16,%rsp\n  sub $32,%rsp\n  call amni_db_fix\n  mov %rbp,%rsp\n  test %rax,%rax\n  jz 1f\n  mov %rax,80(%rsp)\n  andq $-257,96(%rsp)\n  pop %r11\n  pop %r10\n  pop %r9\n  pop %r8\n  pop %rdi\n  pop %rsi\n  pop %rdx\n  pop %rcx\n  pop %rax\n  pop %rbp\n  iretq\n1:\n  cli\n2:\n  hlt\n  jmp 2b\n");
static int g_de_installed=0;
uint64_t amni_de_fix(uint64_t* f){
  uint64_t rip=f[10]; uint8_t* ip=(uint8_t*)(uintptr_t)rip; if(!ip||rip<0x1000ull||rip>=0x800000000000ull)return 0;
  int p=0,rexB=0,rexW=0; if((ip[p]&0xF0)==0x40){rexW=(ip[p]>>3)&1;rexB=ip[p]&1;p++;}
  if(ip[p]==0xF7){p++; uint8_t m=ip[p++]; int op=(m>>3)&7; if((op==6||op==7)&&((m>>6)==3)){ int rn=(m&7)+(rexB?8:0); uint64_t divv=0;
  divv=(rn==0)?f[8]:(rn==1)?f[7]:(rn==2)?f[6]:(rn==4)?f[4]:(rn==5)?f[5]:(rn==6)?0:(rn==7)?f[9]:(rn==8)?f[3]:(rn==9)?f[2]:(rn==10)?f[1]:(rn==11)?f[0]:0;
  if(!rexW)divv&=0xffffffffull; if(!divv){ f[8]=0; f[6]=0; f[10]=rip+(uint64_t)p;
  if(g_syscall_ctx&&g_syscall_ctx->ser_putc){static int dc=0;if(dc++<40){const char* s="[R305-DE-SKIP rip=";for(int z=0;s[z];z++)g_syscall_ctx->ser_putc(s[z]);for(int z=44;z>=0;z-=4){int d=(int)((rip>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}const char* s2=" rn=";for(int z=0;s2[z];z++)g_syscall_ctx->ser_putc(s2[z]);g_syscall_ctx->ser_putc((char)('0'+(rn%10)));g_syscall_ctx->ser_putc(']');}}
  return 1;}}}
  if((rip>=0x4000000ull&&rip<0x8000000ull)||(rip>=0x60000000000ull&&rip<0x800000000000ull)||(rip>=0x170000000ull&&rip<0x180000000ull)){extern uint64_t amni_linux_ud_resume_rip(void);uint64_t go=amni_linux_ud_resume_rip();if(go){f[10]=go;if(g_syscall_ctx&&g_syscall_ctx->ser_putc){static int gc;if(gc++<8){const char* s="[R333-GP-RESUME rip=";for(int z=0;s[z];z++)g_syscall_ctx->ser_putc(s[z]);for(int z=44;z>=0;z-=4){int d=(int)((rip>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}const char* s2=" go=";for(int z=0;s2[z];z++)g_syscall_ctx->ser_putc(s2[z]);for(int z=44;z>=0;z-=4){int d=(int)((go>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}g_syscall_ctx->ser_putc(']');}}return 1;}}
  return 0;
}
uint64_t amni_gp_fix(uint64_t* f){uint64_t rip=f[11];uint64_t rsp=f[14];extern uint64_t amni_linux_ud_resume_rip(void);void(*pc)(char)=(g_syscall_ctx&&g_syscall_ctx->ser_putc)?g_syscall_ctx->ser_putc:0;if(!rsp||rsp<0x10000ull||(rsp&0xffff800000000000ull)==0x0000800000000000ull){if(rsp>=0x700000000000ull&&rsp<0x800000000000ull)f[14]=(rsp+0x1000ull)&~0xfull;else f[14]=0x7ffffe2ff800ull;if(pc){static int ss;if(ss++<8){const char* p=g_r333_ss;while(*p)pc(*p++);}}}if(!rip||rip<0x1000ull){uint64_t go=amni_linux_ud_resume_rip();if(go){f[11]=go;if(pc){static int gz;if(gz++<8){const char* p=g_r333_gp;while(*p)pc(*p++);}}return 1;}return 0;}if((rip>=0x4000000ull&&rip<0x8000000ull)||(rip>=0x3f000000ull&&rip<0x50000000ull)||(rip>=0x80000000ull&&rip<0x200000000ull)||(rip>=0x60000000000ull&&rip<0x800000000000ull)||(rip>=0x18000000000ull&&rip<0x19000000000ull)){f[11]=rip+2ull;if(pc){static int gc;if(gc++<8){const char* p=g_r333_gp;while(*p)pc(*p++);}}return 1;}return 0;}
extern void amni_gp_isr(void);
__asm__(".globl amni_gp_isr\namni_gp_isr:\n  push %rbp\n  push %rax\n  push %rcx\n  push %rdx\n  push %rsi\n  push %rdi\n  push %r8\n  push %r9\n  push %r10\n  push %r11\n  mov %rsp,%rcx\n  mov %rsp,%rbp\n  and $-16,%rsp\n  sub $32,%rsp\n  call amni_gp_fix\n  mov %rbp,%rsp\n  test %rax,%rax\n  jz 1f\n  pop %r11\n  pop %r10\n  pop %r9\n  pop %r8\n  pop %rdi\n  pop %rsi\n  pop %rdx\n  pop %rcx\n  pop %rax\n  pop %rbp\n  add $8,%rsp\n  iretq\n1:\n  cli\n2:\n  hlt\n  jmp 2b\n");
extern void amni_de_isr(void);
__asm__(".globl amni_de_isr\namni_de_isr:\n  push %rbp\n  push %rax\n  push %rcx\n  push %rdx\n  push %rsi\n  push %rdi\n  push %r8\n  push %r9\n  push %r10\n  push %r11\n  mov %rsp,%rcx\n  mov %rsp,%rbp\n  and $-16,%rsp\n  sub $32,%rsp\n  call amni_de_fix\n  mov %rbp,%rsp\n  test %rax,%rax\n  jz 1f\n  pop %r11\n  pop %r10\n  pop %r9\n  pop %r8\n  pop %rdi\n  pop %rsi\n  pop %rdx\n  pop %rcx\n  pop %rax\n  pop %rbp\n  iretq\n1:\n  cli\n2:\n  hlt\n  jmp 2b\n");
void amni_de_install(void){
  if(g_de_installed)return;g_de_installed=1;
  struct __attribute__((packed)){uint16_t limit;uint64_t base;} idtr;__asm__ volatile("sidt %0":"=m"(idtr));
  uint8_t* gate=(uint8_t*)(uintptr_t)idtr.base+0*16;
  uint64_t my=(uint64_t)(uintptr_t)&amni_de_isr;
  uint64_t cr0;__asm__ volatile("mov %%cr0,%0":"=r"(cr0));__asm__ volatile("mov %0,%%cr0"::"r"(cr0&~0x10000ull):"memory");
  *(uint16_t*)(gate+0)=(uint16_t)(my&0xFFFF);*(uint16_t*)(gate+6)=(uint16_t)((my>>16)&0xFFFF);*(uint32_t*)(gate+8)=(uint32_t)(my>>32);
  gate[4]=(uint8_t)((gate[4]&~0x07)|0x01);
  __asm__ volatile("mov %0,%%cr0"::"r"(cr0):"memory");
  if(g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[R305-DE hook]\r\n";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);}
}
void amni_lazy_pf_uninstall(void) {
    if (!g_lazy_installed) return;
    struct __attribute__((packed)) { uint16_t limit; uint64_t base; } idtr;
    __asm__ volatile("sidt %0" : "=m"(idtr));
    uint8_t* gate = (uint8_t*)(uintptr_t)idtr.base + 14 * 16;
    uint64_t cr0; __asm__ volatile("mov %%cr0,%0" : "=r"(cr0)); __asm__ volatile("mov %0,%%cr0" :: "r"(cr0 & ~0x10000ull) : "memory");
    for (int i = 0; i < 16; i++) gate[i] = g_ovmf_pf_gate[i];
    __asm__ volatile("mov %0,%%cr0" :: "r"(cr0) : "memory");
    g_lazy_installed = 0;
    if (g_syscall_ctx && g_syscall_ctx->ser_putc) { const char* m="[pf-uninstall backed="; for(int z=0;m[z];z++) g_syscall_ctx->ser_putc(m[z]); char b[20]; int bi=0; unsigned long v=g_lazy_faults; if(!v)b[bi++]='0'; while(v){b[bi++]=(char)('0'+v%10);v/=10;} while(bi)g_syscall_ctx->ser_putc(b[--bi]); g_syscall_ctx->ser_putc(']'); g_syscall_ctx->ser_putc('\r'); g_syscall_ctx->ser_putc('\n'); }
}
/* --- sys_mmap: allocate pages via EFI --- */
uint64_t g_lx_ppvm_bump=0x40000000ull; /* per-process VM mmap bump (shared monotonic; each ppvm CR3 maps the same bump-addr to its OWN physical, so it's unique-per-process automatically — ppvm-ness is detected from the CR3, no sticky global) */
uint64_t g_lx_ppvm_hugebump=0x4000000000ull; /* SEPARATE bump for huge (>=4GB) PPVM reservations (wine's ~32GB view-block): placed at 256GB — high enough not to crowd the private 1-2GB region, but WITHIN PML4[0] (<512GB) so amni_map_phys/amni_map_high CAN back it on touch (1TB landed in absent PML4[2] -> unbackable) */
static int amni_map_phys_force(uint64_t va,uint64_t phys,uint64_t pages){if(!g_syscall_ctx||!g_syscall_ctx->bs||!pages)return -1;uint64_t cr3,cr0;__asm__ volatile("mov %%cr3,%0":"=r"(cr3));__asm__ volatile("mov %%cr0,%0":"=r"(cr0));__asm__ volatile("mov %0,%%cr0"::"r"(cr0&~0x10000ull):"memory");uint64_t* pml4=(uint64_t*)(uintptr_t)(cr3&0x000FFFFFFFFFF000ull);int rc=0;for(uint64_t p=0;p<pages;p++){uint64_t v=va+p*0x1000ull,ph=phys+p*0x1000ull;uint64_t i4=(v>>39)&0x1ff,i3=(v>>30)&0x1ff,i2=(v>>21)&0x1ff,i1=(v>>12)&0x1ff;if(!(pml4[i4]&1)){efi_physical_address_t t=amni_cow_pool_page();if(!t){rc=-1;break;}memset((void*)(uintptr_t)t,0,4096);pml4[i4]=(t&0x000FFFFFFFFFF000ull)|7ull;}uint64_t* pdpt=(uint64_t*)(uintptr_t)(pml4[i4]&0x000FFFFFFFFFF000ull);if((pdpt[i3]&1)&&(pdpt[i3]&0x80ull)){uint64_t hbase=pdpt[i3]&0x000FFFFFC0000000ull,hfl=pdpt[i3]&0xFFFull;efi_physical_address_t pdp=amni_cow_pool_page();if(!pdp){rc=-1;break;}uint64_t* npd=(uint64_t*)(uintptr_t)pdp;for(int ii=0;ii<512;ii++)npd[ii]=(hbase+(uint64_t)ii*0x200000ull)|((hfl&~0x80ull)|0x80ull|7ull);pdpt[i3]=(pdp&0x000FFFFFFFFFF000ull)|7ull;}if(!(pdpt[i3]&1)){efi_physical_address_t t=amni_cow_pool_page();if(!t){rc=-1;break;}memset((void*)(uintptr_t)t,0,4096);pdpt[i3]=(t&0x000FFFFFFFFFF000ull)|7ull;}uint64_t* pd=(uint64_t*)(uintptr_t)(pdpt[i3]&0x000FFFFFFFFFF000ull);if((pd[i2]&1)&&(pd[i2]&0x80ull)){uint64_t hbase=pd[i2]&0x000FFFFFFFE00000ull,hfl=pd[i2]&0xFFFull;efi_physical_address_t ptp=amni_cow_pool_page();if(!ptp){rc=-1;break;}uint64_t* npt=(uint64_t*)(uintptr_t)ptp;for(int ii=0;ii<512;ii++)npt[ii]=(hbase+(uint64_t)ii*0x1000ull)|((hfl&~0x80ull)|7ull);pd[i2]=(ptp&0x000FFFFFFFFFF000ull)|7ull;}if(!(pd[i2]&1)){efi_physical_address_t t=amni_cow_pool_page();if(!t){rc=-1;break;}memset((void*)(uintptr_t)t,0,4096);pd[i2]=(t&0x000FFFFFFFFFF000ull)|7ull;}uint64_t* pt=(uint64_t*)(uintptr_t)(pd[i2]&0x000FFFFFFFFFF000ull);pt[i1]=(ph&0x000FFFFFFFFFF000ull)|7ull;__asm__ volatile("invlpg (%0)"::"r"(v):"memory");}__asm__ volatile("mov %0,%%cr0"::"r"(cr0):"memory");return rc;}
static void* efi_sys_mmap_impl(void* addr, uint64_t len, int prot, int flags) {
    { extern int g_wine_test; extern uint64_t g_wine_exec_gen; uint64_t va0=(uint64_t)(uintptr_t)addr; if(g_wine_test && va0 && va0>=0x7ff00000ull && va0<0x80000000ull){ raw_ser_puts("[MMAP-KUSD gen="); raw_ser_hex64(g_wine_exec_gen); raw_ser_puts(" addr="); raw_ser_hex64(va0); raw_ser_puts(" len="); raw_ser_hex64(len); raw_ser_puts(" prot="); raw_ser_hex64((uint64_t)(uint32_t)prot); raw_ser_puts(" flags="); raw_ser_hex64((uint64_t)(uint32_t)flags); raw_ser_puts("]"); } }
    { extern int g_wine_test; uint64_t kva=(uint64_t)(uintptr_t)addr; if(g_wine_test&&kva==0x7ffe0000ull&&len){ uint64_t pg=(len+4095ull)/4096ull; extern uint64_t g_ws_pool_cur,g_ws_pool_end; uint64_t pp=(g_ws_pool_cur+0xFFFull)&~0xFFFull, ln=pg*0x1000ull; if(g_ws_pool_cur&&pp+ln<=g_ws_pool_end){ int mr=amni_map_phys(kva,pp,pg); if(mr!=0) mr=amni_map_phys_force(kva,pp,pg); if(mr==0){ g_ws_pool_cur=pp+ln; memset((void*)(uintptr_t)kva,0,(size_t)ln); raw_ser_puts("[R333-KUSD]"); return (void*)(uintptr_t)kva; } } raw_ser_puts("[R333-KUSD-FAIL]"); } }
    if (!g_syscall_ctx || !g_syscall_ctx->bs || len == 0) return 0;
    (prot==0 && len>=0x100000000ull) ? (len=0x10000000ull) : (uint64_t)0;
    uint64_t pages = (len + 4095) / 4096; { extern int g_wine_test; if(g_wine_test&&len>0&&len<=0x4000000ull&&addr&&((flags&0x10)||(flags&0x100000))){uint64_t want=(len+0xffffull)&~0xffffull; uint64_t va=((uint64_t)(uintptr_t)addr)&~0xffffull;if(va!=0x7ffe0000ull){extern uint64_t g_lx_guest_rsp; uint64_t grsp=g_lx_guest_rsp;uint64_t sl=(grsp>0x2000000ull)?(grsp-0x2000000ull):0, sh=grsp+0x400000ull;int stkov=(grsp&&va<sh&&va+want>sl);int inband=(va>=0x1000000ull&&va+want<=0x20000000ull);if(inband&&!stkov){ uint64_t pg=want/4096;extern uint64_t g_ws_pool_cur,g_ws_pool_end; uint64_t pp=(g_ws_pool_cur+0xFFFull)&~0xFFFull, ln=pg*0x1000ull;if(g_ws_pool_cur&&pp+ln<=g_ws_pool_end){ int mr=amni_map_phys(va,pp,pg); if(mr!=0) mr=amni_map_phys_force(va,pp,pg);if(mr==0){ g_ws_pool_cur=pp+ln; memset((void*)(uintptr_t)va,0,(size_t)ln);if(g_syscall_ctx&&g_syscall_ctx->ser_putc){static int lf=0;if(lf++<80){const char* m="[R300-LOFORCE va=";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]); for(int z=44;z>=0;z-=4){int d=(int)((va>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}g_syscall_ctx->ser_putc(']');}}return (void*)(uintptr_t)va; }}}if((flags&0x100000)&&va>=0x10000ull&&va+want<=0x70000000ull) return (prot==0)?(void*)(uintptr_t)va:(void*)(intptr_t)-17; }}}if (amni_cr3_is_ppvm()) { if (addr && ((uint64_t)(uintptr_t)addr) >= 0x800000000000ull) return (void*)(intptr_t)-12; /* reject non-canonical / above-user-space fixed mmaps (e.g. wine probing 0x8000000000000000) — a real kernel fails these; accepting them poisons wine's reserved_areas/free_ranges with a bogus 2^63 entry → find_reserved_free_area assert */ uint64_t va; if (addr) va = ((uint64_t)(uintptr_t)addr) & ~0xFFFull; else if (pages >= 0x100000ull) { extern uint64_t g_lx_ppvm_hugebump; va = g_lx_ppvm_hugebump; g_lx_ppvm_hugebump += (pages * 4096 + 0x1FFFFFull) & ~0x1FFFFFull; } else { va = g_lx_ppvm_bump; g_lx_ppvm_bump += (pages * 4096 + 0x1FFFFFull) & ~0x1FFFFFull; } if (prot == 0) return (void*)(uintptr_t)va; { extern uint64_t g_ws_pool_cur,g_ws_pool_end; uint64_t pp=(g_ws_pool_cur+0xFFFull)&~0xFFFull, ln=pages*0x1000ull; if(g_ws_pool_cur&&pp+ln<=g_ws_pool_end){ g_ws_pool_cur=pp+ln; if(amni_map_phys(va,pp,pages)==0){ memset((void*)(uintptr_t)va,0,ln); return (void*)(uintptr_t)va; } } if(addr&&amni_map_high(va,pages)==0){ memset((void*)(uintptr_t)va,0,pages*4096); return (void*)(uintptr_t)va; } } if(addr&&prot&&pages<=0x4000ull){ extern int g_wine_test; if(g_wine_test) return (void*)(intptr_t)-12; } return (void*)(uintptr_t)va; } /* PPVM mmap: small allocs back eagerly from the reserved g_ws_pool; over-pool/huge reservations (e.g. wine's ~32GB view-block) return va UNBACKED (lazy) — the overcommit #PF handler backs each touched page on demand from the pool, leaving the pool intact for the sparse touches. No -12 -> no MAP_FAILED. */
    { extern int g_lx_spawned_wine; extern uint64_t g_lx_high_bump; if (g_lx_spawned_wine) {
        if (addr) { uint64_t va = ((uint64_t)(uintptr_t)addr) & ~0xFFFull;
            if (va >= 0x100000000ull && va < 0x800000000000ull) { if (prot == 0) return (void*)(uintptr_t)va; if (amni_map_high(va, pages) == 0) { memset((void*)(uintptr_t)va, 0, pages * 4096); return (void*)(uintptr_t)va; } { extern uint64_t g_ws_pool_cur,g_ws_pool_end; uint64_t pp=(g_ws_pool_cur+0xFFFull)&~0xFFFull, ln=pages*0x1000ull; if(g_ws_pool_cur&&pp+ln<=g_ws_pool_end){ g_ws_pool_cur=pp+ln; if(amni_map_phys(va,pp,pages)==0){ memset((void*)(uintptr_t)va,0,ln); {static int pef=0;if(pef++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[PE-MAP-POOL va=";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);for(int z=44;z>=0;z-=4){int d=(int)((va>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}const char* m2=" n=";for(int z=0;m2[z];z++)g_syscall_ctx->ser_putc(m2[z]);for(int z=28;z>=0;z-=4){int d=(int)((pages>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}g_syscall_ctx->ser_putc(']');}} return (void*)(uintptr_t)va; } } } return (void*)(uintptr_t)-12; } }
        else { uint64_t va = g_lx_high_bump; g_lx_high_bump += (pages * 4096 + 0x1FFFFFull) & ~0x1FFFFFull; if (prot == 0) return (void*)(uintptr_t)va; if (amni_map_high(va, pages) == 0) return (void*)(uintptr_t)va; { extern uint64_t g_ws_pool_cur,g_ws_pool_end; uint64_t pp=(g_ws_pool_cur+0xFFFull)&~0xFFFull,ln=(uint64_t)pages*0x1000ull; if(g_ws_pool_cur&&pp+ln<=g_ws_pool_end){ g_ws_pool_cur=pp+ln; memset((void*)(uintptr_t)pp,0,(size_t)ln); return (void*)(uintptr_t)pp; } } return (void*)(uintptr_t)-12; } /* spawn data mmap: amni_map_high flaky-fails under VBox EFI -> fall back to the reserved wine pool (same as the main-process view-block fix) */
    } }
    /* MAP_FIXED(0x10) with an address: ld.so places library segments at chosen addrs.
       Honor the requested (page-aligned) address via AllocateAddress; if it's already
       allocated (i.e. inside a region we previously handed out), reuse it in place.
       Either way MAP_FIXED semantics discard prior content, so the region is zeroed
       (a file-backed caller -- efi_sys_mmap_fd -- then memcpy's file data over it). */
    if (addr) {
        uint64_t va = ((uint64_t)(uintptr_t)addr) & ~0xFFFull;
        /* Non-canonical (>=128TB, the x86-64 low-half boundary): FAIL like real Linux. wine's
           virtual_init probes the host AS limit by mmap'ing down from 0x7fffffffffffffff; if we
           say yes to non-canonical addrs it concludes the limit is the FULL 64-bit space
           (0xffffffffffff0000) and builds free_ranges/reserved_areas against it -> find_reserved_free_area
           assert. Failing >=128TB makes the probe settle at the real canonical limit 0x00007fffffffffff. */
        if (va >= 0x800000000000ull) return (void*)(uintptr_t)-12;
        /* Cap BACKED maps at 32GB (keeps wine's user_space_limit small -> small pages_vprot). A PROT_NONE
           reservation ABOVE the cap (wine reserves the AS top with MAP_FIXED_NOREPLACE to block it)
           SUCCEEDS UNBACKED -> zero physical cost, and wine's reserve_area() completes in one big call
           instead of bisecting down to 64KB leaves on -ENOMEM (the v3.526 mmap/munmap reservation loop).
           wine commits its real allocations in the low area, never up here. */
        if (va >= 0x800000000ull) { if (prot == 0) return (void*)(uintptr_t)va; { extern uint64_t g_ws_pool_cur,g_ws_pool_end; uint64_t pp=(g_ws_pool_cur+0xFFFull)&~0xFFFull, ln=pages*0x1000ull; if(g_ws_pool_cur&&pp+ln<=g_ws_pool_end){ g_ws_pool_cur=pp+ln; if(amni_map_phys(va,pp,pages)==0){ memset((void*)(uintptr_t)va,0,ln); {static int peh=0;if(peh++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[PE-HI-POOL va=";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);for(int z=44;z>=0;z-=4){int d=(int)((va>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}g_syscall_ctx->ser_putc(']');}} return (void*)(uintptr_t)va; } } } if (amni_map_high(va, pages) == 0) { memset((void*)(uintptr_t)va, 0, pages * 4096); return (void*)(uintptr_t)va; } return (void*)(uintptr_t)-12; }
        efi_physical_address_t phys = (efi_physical_address_t)va;
        uint64_t st = amni_bs_ap(2 /* AllocateAddress */, EfiLoaderData, pages, &phys);
        { extern int g_wine_test; if(g_wine_test && va>=0x7ff00000ull && va<0x80000000ull){ raw_ser_puts("[KUSD-ALLOC va="); raw_ser_hex64(va); raw_ser_puts(" st="); raw_ser_hex64(st); raw_ser_puts("]"); } }
        { extern int g_wine_test; if(g_wine_test && va>=0x41c00000ull && va<0x41e02000ull){ raw_ser_puts("[G5-AA va="); raw_ser_hex64(va); raw_ser_puts(" pages="); raw_ser_hex64(pages); raw_ser_puts(" st="); raw_ser_hex64(st); raw_ser_puts(" physafter="); raw_ser_hex64((uint64_t)phys); raw_ser_puts("]"); } }
        if (st == EFI_SUCCESS) { memset((void*)(uintptr_t)va, 0, pages * 4096); return (void*)(uintptr_t)va; } /* honored the addr (MAP_FIXED or a free hint, e.g. wine KUSER_SHARED_DATA @0x7FFE0000) */
        if (va >= 0x10000000000ull) {
            /* high vaddr beyond RAM (wine reserve): AllocateAddress can't back it -> page-table map.
               PROT_NONE reservation: do NOT commit real RAM (wine reserves huge ranges it never touches) --
               return the address unbacked; real pages get mapped when wine commits a sub-range RW (MAP_FIXED). */
            if (prot == 0) return (void*)(uintptr_t)va;
            int r = amni_map_high(va, pages);
            if (g_syscall_ctx->ser_putc){ const char* m = (r==0)?"[mmap-high OK]\r\n":"[mmap-high FAIL]\r\n"; for(int z=0;m[z];z++) g_syscall_ctx->ser_putc(m[z]); }
            if(r==0){ memset((void*)(uintptr_t)va,0,pages*4096); return (void*)(uintptr_t)va; }
            { extern uint64_t g_ws_pool_cur,g_ws_pool_end; uint64_t pp=(g_ws_pool_cur+0xFFFull)&~0xFFFull, ln=pages*0x1000ull; if(g_ws_pool_cur&&pp+ln<=g_ws_pool_end){ g_ws_pool_cur=pp+ln; if(amni_map_phys(va,pp,pages)==0||amni_map_phys_force(va,pp,pages)==0){ memset((void*)(uintptr_t)va,0,ln); return (void*)(uintptr_t)va; } } }
            return (void*)(intptr_t)-12;
        }
        if ((flags & 0x10) || va == 0x7ffe0000ull) { if(prot!=0&&va!=0x7ffe0000ull&&va>=0x100000000ull){ if(amni_map_high(va,pages)==0){ memset((void*)(uintptr_t)va,0,pages*4096); {static int r311=0;if(r311++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[R311-FIXED-HI va=";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);for(int z=44;z>=0;z-=4){int d=(int)((va>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}g_syscall_ctx->ser_putc(']');}} return (void*)(uintptr_t)va; } { extern uint64_t g_ws_pool_cur,g_ws_pool_end; uint64_t pp=(g_ws_pool_cur+0xFFFull)&~0xFFFull, ln=pages*0x1000ull; if(g_ws_pool_cur&&pp+ln<=g_ws_pool_end){ g_ws_pool_cur=pp+ln; if(amni_map_phys(va,pp,pages)==0||amni_map_phys_force(va,pp,pages)==0){ memset((void*)(uintptr_t)va,0,ln); {static int r311p=0;if(r311p++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[R311-FIXED-POOL va=";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);for(int z=44;z>=0;z-=4){int d=(int)((va>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}g_syscall_ctx->ser_putc(']');}} return (void*)(uintptr_t)va; } } } return (void*)(intptr_t)-12; } memset((void*)(uintptr_t)va, 0, pages * 4096); return (void*)(uintptr_t)va; }
        if (flags & 0x100000) { if (prot == 0) return (void*)(uintptr_t)-17; if (va>=0x100000000ull) { if(amni_map_high(va,pages)==0){ memset((void*)(uintptr_t)va,0,pages*4096); {static int r319=0;if(r319++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[R319-FNR-HI va=";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);for(int z=44;z>=0;z-=4){int d=(int)((va>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}g_syscall_ctx->ser_putc(']');}} return (void*)(uintptr_t)va; } { extern uint64_t g_ws_pool_cur,g_ws_pool_end; uint64_t pp=(g_ws_pool_cur+0xFFFull)&~0xFFFull, ln=pages*0x1000ull; if(g_ws_pool_cur&&pp+ln<=g_ws_pool_end){ g_ws_pool_cur=pp+ln; if(amni_map_phys(va,pp,pages)==0||amni_map_phys_force(va,pp,pages)==0){ memset((void*)(uintptr_t)va,0,ln); {static int r319p=0;if(r319p++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[R319-FNR-POOL va=";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);for(int z=44;z>=0;z-=4){int d=(int)((va>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}g_syscall_ctx->ser_putc(']');}} return (void*)(uintptr_t)va; } } } return (void*)(intptr_t)-12; } if (amni_map_high(va, pages) == 0) { memset((void*)(uintptr_t)va, 0, pages * 4096); return (void*)(uintptr_t)va; } { extern uint64_t g_ws_pool_cur,g_ws_pool_end; uint64_t pp=(g_ws_pool_cur+0xFFFull)&~0xFFFull, ln=pages*0x1000ull; if(g_ws_pool_cur&&pp+ln<=g_ws_pool_end){ g_ws_pool_cur=pp+ln; if(amni_map_phys(va,pp,pages)==0){ memset((void*)(uintptr_t)va,0,ln); {static int pef2=0;if(pef2++<40&&g_syscall_ctx&&g_syscall_ctx->ser_putc){const char* m="[PE-FNR-POOL va=";for(int z=0;m[z];z++)g_syscall_ctx->ser_putc(m[z]);for(int z=44;z>=0;z-=4){int d=(int)((va>>z)&0xf);g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}g_syscall_ctx->ser_putc(']');}} return (void*)(uintptr_t)va; } } } return (void*)(uintptr_t)-12; } /* MAP_FIXED_NOREPLACE at a low va whose IDENTITY physical is taken (AllocateAddress fails). These low va's collide with the kernel's identity-mapped (huge-page) low memory in the single CR3 — we can't back them without either exhausting physical (amni_map_high: 53000 calls/26GB) or corrupting the kernel's identity. So for prot==0 AS-RESERVATIONS, return -17 (EEXIST): wine's reserve_area correctly treats the low AS as ALREADY TAKEN (it IS — by the kernel) and proceeds, allocating its own data HIGH. prot!=0 (a real commit) still gets fresh physical. */
        /* address hint (not MAP_FIXED) and addr unavailable -> fall through to a normal allocation */
    }
    /* huge sparse anonymous RW mmap (e.g. wine's 32GB view-block) -> relocate to a high lazy vaddr,
       return unbacked; the #PF handler maps pages on demand (overcommit). addr==0 (no hint/FIXED). */
    if (!addr && len >= 0x40000000ull && prot != 0 && g_lazy_n < 32) {
        uint64_t base = g_lazy_bump; uint64_t sz = (len + 0x1FFFFFull) & ~0x1FFFFFull;
        g_lazy_bump += sz; g_lazy[g_lazy_n].base = base; g_lazy[g_lazy_n].end = base + len; g_lazy_n++;
        if (g_syscall_ctx->ser_putc){ const char* m="[lazy region @0x"; for(int z=0;m[z];z++) g_syscall_ctx->ser_putc(m[z]); for(int z=44;z>=0;z-=4){int d=(int)((base>>z)&0xf); g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));} g_syscall_ctx->ser_putc(']'); g_syscall_ctx->ser_putc('\r'); g_syscall_ctx->ser_putc('\n'); }
        return (void*)(uintptr_t)base;
    }
    uint64_t align = 0; if (len >= 0x400000) { align = 0x200000; }
    /* wine/ld.so small-code-model: load below 2GB so R_X86_64_32S relocations fit (g_lx_low2g). */
    if (g_lx_low2g) {
        uint64_t al = (align > 0x1000) ? align : 0x1000; uint64_t ex = al / 4096;
        efi_physical_address_t bp = 0x7FFE0000ull;
        if (amni_bs_ap(1 /* AllocateMaxAddress */, EfiLoaderData, pages + ex, &bp) == EFI_SUCCESS && bp && bp < 0x7FFE0000ull) {
            uint64_t base = ((uint64_t)bp + al - 1) & ~(al - 1);
            if (base + pages * 4096 <= 0x7FFE0000ull) { memset((void*)(uintptr_t)base, 0, pages * 4096); return (void*)(uintptr_t)base; }
            amni_bs_fp(bp, pages + ex);
        }
        /* fall through to the normal paths if <2GB is exhausted */
    }
    if (g_win_hi) {
        uint64_t al = (align > 0x1000) ? align : 0x1000;
        uint64_t ex = al / 4096; efi_physical_address_t bp = 0;
        if (amni_bs_ap(0, EfiLoaderData, pages + ex, &bp) == EFI_SUCCESS && bp) {
            uint64_t base = ((uint64_t)bp + al - 1) & ~(al - 1), end = base + pages * 4096;
            if ((base >= g_win_hi || end <= g_win_lo) && end <= (16ull << 30)) {
                if (base > (uint64_t)bp) amni_bs_fp(bp, (base - (uint64_t)bp) / 4096);
                uint64_t en = (uint64_t)bp + (pages + ex) * 4096; if (en > end) amni_bs_fp(end, (en - end) / 4096);
                memset((void*)(uintptr_t)base, 0, pages * 4096); return (void*)(uintptr_t)base;
            }
            amni_bs_fp(bp, pages + ex);
        }
        for (int t = 0; t < 16384; t++) {
            uint64_t cand = (g_mmap_bump + al - 1) & ~(al - 1);
            efi_physical_address_t phys = cand;
            if (amni_bs_ap(2, EfiLoaderData, pages, &phys) == EFI_SUCCESS) { g_mmap_bump = cand + (uint64_t)pages * 4096; memset((void*)(uintptr_t)cand, 0, (size_t)pages * 4096); return (void*)(uintptr_t)cand; }
            g_mmap_bump = cand + al;
        }
        return (void*)(uintptr_t)-12;
    }
    if (align > 0x1000) {
        uint64_t ex = align / 4096; efi_physical_address_t bp = 0;
        if (amni_bs_ap(0, EfiLoaderData, pages + ex, &bp) == EFI_SUCCESS && bp) {
            efi_physical_address_t al = (bp + align - 1) & ~(align - 1);
            if (al > bp) amni_bs_fp(bp, (al - bp) / 4096);
            efi_physical_address_t tl = al + pages * 4096, en = bp + (pages + ex) * 4096;
            if (en > tl) amni_bs_fp(tl, (en - tl) / 4096);
            memset((void*)(uintptr_t)al, 0, pages * 4096);
            return (void*)(uintptr_t)al;
        }
    }
    efi_physical_address_t phys = 0;
    efi_status_t s = amni_bs_ap(0 /* AllocateAnyPages */,
                                                        EfiLoaderData, pages, &phys);
    if (s != EFI_SUCCESS) { if (!addr && prot != 0 && !(prot & 4) && g_warena_base) { uint64_t need=(len+0xFFFull)&~0xFFFull; if(g_warena_top+need<=g_warena_end){ uint64_t r=g_warena_top; g_warena_top+=need; memset((void*)(uintptr_t)r,0,(size_t)pages*4096); return (void*)(uintptr_t)r; } } { extern uint64_t g_ws_pool_cur,g_ws_pool_end; if(!addr&&prot!=0){ uint64_t pp=(g_ws_pool_cur+0xFFFull)&~0xFFFull,ln=(uint64_t)pages*0x1000ull; if(g_ws_pool_cur&&pp+ln<=g_ws_pool_end){ g_ws_pool_cur=pp+ln; memset((void*)(uintptr_t)pp,0,(size_t)ln); return (void*)(uintptr_t)pp; } } } return (void*)(uintptr_t)-12; } /* phys run exhausted (or VBox EFI AllocateAnyPages flaky-fails despite free RAM): a non-exec data mmap (addr=0) draws from the pre-reserved LOW arena, else from the reserved wine pool, instead of -ENOMEM */
    memset((void*)phys, 0, pages * 4096);
    return (void*)phys;
}
static void* efi_sys_mmap(void* addr, uint64_t len, int prot, int flags) {
    void* p = efi_sys_mmap_impl(addr, len, prot, flags);
    { extern int g_wine_test; uint64_t va1=(uint64_t)(uintptr_t)addr; if(g_wine_test && va1>=0x7ff00000ull && va1<0x80000000ull){ raw_ser_puts("[MMAP-KUSD-RET addr="); raw_ser_hex64(va1); raw_ser_puts(" ret="); raw_ser_hex64((uint64_t)(uintptr_t)p); raw_ser_puts("]"); } }
    { extern uint64_t g_wine_img_base,g_wine_img_end; extern int g_lx_spawned_wine; static int wmm=0; uint64_t rv=(uint64_t)(uintptr_t)p; if(wmm<20 && rv>=g_wine_img_base && rv<g_wine_img_end && g_syscall_ctx && g_syscall_ctx->ser_putc){ wmm++; void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[WI-MMAP addr="; for(int z=0;m[z];z++)pc(m[z]); for(int z=44;z>=0;z-=4){int d=(int)(((uint64_t)(uintptr_t)addr>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m2=" len="; for(int z=0;m2[z];z++)pc(m2[z]); for(int z=32;z>=0;z-=4){int d=(int)((len>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m3=" prot="; for(int z=0;m3[z];z++)pc(m3[z]); pc((char)('0'+(prot&7))); const char* m4=" flags="; for(int z=0;m4[z];z++)pc(m4[z]); for(int z=20;z>=0;z-=4){int d=(int)(((uint64_t)(uint32_t)flags>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m5=" spawned="; for(int z=0;m5[z];z++)pc(m5[z]); pc((char)('0'+g_lx_spawned_wine)); const char* m6=" ret="; for(int z=0;m6[z];z++)pc(m6[z]); for(int z=44;z>=0;z-=4){int d=(int)((rv>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); pc('\n'); } } /* round 97: narrowly-scoped watcher for any mmap() call whose RETURN value lands within g_wine_img's own range -- round 96's own disassembly of the cursed rip (0x29cdb within ld-musl-x86_64.so.1) showed it's part of musl's internal heap-expansion code, computing rbp from a RUNTIME mmap()'s own return value (not a static ELF load address) -- this confirms/denies that theory directly and shows exactly which efi_sys_mmap_impl branch (g_lx_spawned_wine path, addr-hint path, etc.) produces the cursed address. */
    uint64_t pa = (uint64_t)(uintptr_t)p;
    (pa && pa < (uint64_t)-4095) ? (((prot==0) && (len>=0x100000000ull)) ? (g_mm_guard=pa) : ({ uint64_t end=pa+((len+4095ull)&~4095ull); (!g_mm_lo||pa<g_mm_lo)?(g_mm_lo=pa):0; (end>g_mm_hi)?(g_mm_hi=end):0; 0; })) : 0;
    if (g_lx_mmlog && g_syscall_ctx && g_syscall_ctx->ser_putc && pa && pa < (uint64_t)-4095) {
        const char* mm="[mm @0x"; for(int z=0;mm[z];z++) g_syscall_ctx->ser_putc(mm[z]);
        for(int z=28;z>=0;z-=4){int d=(int)((pa>>z)&0xf); g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}
        const char* ll=" +0x"; for(int z=0;ll[z];z++) g_syscall_ctx->ser_putc(ll[z]);
        for(int z=28;z>=0;z-=4){int d=(int)((len>>z)&0xf); g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}
        const char* ppx=" p"; for(int z=0;ppx[z];z++) g_syscall_ctx->ser_putc(ppx[z]); g_syscall_ctx->ser_putc((char)('0'+(prot&7)));
        g_syscall_ctx->ser_putc(']'); g_syscall_ctx->ser_putc('\r'); g_syscall_ctx->ser_putc('\n');
    }
    if (pa >= (uint64_t)-4095 && g_lx_mmlog && g_syscall_ctx && g_syscall_ctx->ser_putc) { /* a FAILED mmap (gated: probe spam) */
        const char* mf="[mmFAIL len0x"; for(int z=0;mf[z];z++) g_syscall_ctx->ser_putc(mf[z]);
        for(int z=60;z>=0;z-=4){int d=(int)((len>>z)&0xf); g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}
        const char* pp=" p"; for(int z=0;pp[z];z++) g_syscall_ctx->ser_putc(pp[z]); g_syscall_ctx->ser_putc((char)('0'+(prot&7)));
        const char* fl=" fl0x"; for(int z=0;fl[z];z++) g_syscall_ctx->ser_putc(fl[z]); for(int z=20;z>=0;z-=4){int d=(int)(((uint64_t)(uint32_t)flags>>z)&0xf); g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}
        const char* aa=" a0x"; for(int z=0;aa[z];z++) g_syscall_ctx->ser_putc(aa[z]); uint64_t av=(uint64_t)(uintptr_t)addr; for(int z=44;z>=0;z-=4){int d=(int)((av>>z)&0xf); g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}
        g_syscall_ctx->ser_putc(']'); g_syscall_ctx->ser_putc('\r'); g_syscall_ctx->ser_putc('\n');
    }
    return p;
}

/* --- sys_mmap_fd: file-backed mmap for the Linux personality (ld.so maps libs) --- */
static void* efi_sys_mmap_fd(void* addr, uint64_t len, int prot, int flags, int fd, uint64_t offset) {
    if (fd >= 3 && fd < EFI_NFD && g_files[fd].used && g_files[fd].kind == FK_MEMFD && g_files[fd].data && offset < g_files[fd].cap) {
        void* mp = (void*)(g_files[fd].data + offset);
        { extern uint64_t g_wine_img_base,g_wine_img_end; static int wmf=0; uint64_t mpv=(uint64_t)(uintptr_t)mp; if(wmf<20 && mpv>=g_wine_img_base && mpv<g_wine_img_end && g_syscall_ctx && g_syscall_ctx->ser_putc){ wmf++; void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[WI-MEMFD fd="; for(int z=0;m[z];z++)pc(m[z]); pc((char)('0'+(fd/10))); pc((char)('0'+(fd%10))); const char* m2=" offset="; for(int z=0;m2[z];z++)pc(m2[z]); for(int z=32;z>=0;z-=4){int d=(int)((offset>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m3=" data="; for(int z=0;m3[z];z++)pc(m3[z]); for(int z=44;z>=0;z-=4){int d=(int)(((uint64_t)(uintptr_t)g_files[fd].data>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m4=" cap="; for(int z=0;m4[z];z++)pc(m4[z]); for(int z=32;z>=0;z-=4){int d=(int)((g_files[fd].cap>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m5=" mp="; for(int z=0;m5[z];z++)pc(m5[z]); for(int z=44;z>=0;z-=4){int d=(int)((mpv>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); pc('\n'); } } /* round 99: correctly-placed watcher (round 97's own [WI-MMAP], in efi_sys_mmap, missed this entirely since the memfd branch returns g_files[fd].data+offset directly without ever calling efi_sys_mmap) -- directly tests round 98's own memfd-bypass theory: does this specific fast path produce a return value landing within g_wine_img's range, matching the cursed cr2? */
        if (g_lx_mmlog && g_syscall_ctx && g_syscall_ctx->ser_putc) { const char* mf="[memfd @0x"; for(int z=0;mf[z];z++) g_syscall_ctx->ser_putc(mf[z]); uint64_t mq=(uint64_t)(uintptr_t)mp; for(int z=28;z>=0;z-=4){int d=(int)((mq>>z)&0xf); g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));} const char* ll=" cap0x"; for(int z=0;ll[z];z++) g_syscall_ctx->ser_putc(ll[z]); for(int z=28;z>=0;z-=4){int d=(int)((g_files[fd].cap>>z)&0xf); g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));} g_syscall_ctx->ser_putc(']'); g_syscall_ctx->ser_putc('\r'); g_syscall_ctx->ser_putc('\n'); }
        if ((flags & 0x10) && addr) { /* MAP_FIXED memfd (e.g. wine KUSER_SHARED_DATA @0x7FFE0000): honor the addr, copy the memfd content there */
            void* mf = efi_sys_mmap(addr, len, prot, flags);
            if (mf && (uint64_t)(uintptr_t)mf < (uint64_t)-4095) { uint64_t avail = g_files[fd].cap - offset, n = (avail < len) ? avail : len; memcpy(mf, g_files[fd].data + offset, (size_t)n); return mf; }
        }
        return mp;
    }
    if (fd >= 3 && fd < EFI_NFD && g_files[fd].used && g_files[fd].kind == FK_FBDEV && g_files[fd].data && offset < g_files[fd].size) return (void*)(g_files[fd].data + offset);
    void* m = efi_sys_mmap(addr, len, prot, flags);
    if (!m || (uint64_t)(uintptr_t)m >= (uint64_t)-4095) return m ? m : (void*)(uintptr_t)-12; /* propagate -errno from mmap */
    trc("[mmapfd fd="); trcx((uint64_t)(uint32_t)fd); trc(" len="); trcx(len); trc(" off="); trcx(offset); trc(" fl="); trcx((uint64_t)(uint32_t)flags); trc(" ret="); trcx((uint64_t)(uintptr_t)m); trc("]\n");
    if (g_lx_mmlog && g_syscall_ctx->ser_putc && fd>=3 && fd<EFI_NFD && g_files[fd].used && g_files[fd].kind==FK_FILE) {
        const char* pp="[so fd"; for(int z=0;pp[z];z++) g_syscall_ctx->ser_putc(pp[z]);
        { int v=fd; if(v>=10)g_syscall_ctx->ser_putc((char)('0'+v/10)); g_syscall_ctx->ser_putc((char)('0'+v%10)); }
        for(int z=0;z<100 && g_files[fd].wpath[z];z++) g_syscall_ctx->ser_putc((char)g_files[fd].wpath[z]);
        const char* aa=" @0x"; for(int z=0;aa[z];z++) g_syscall_ctx->ser_putc(aa[z]);
        uint64_t mm=(uint64_t)(uintptr_t)m; for(int z=28;z>=0;z-=4){int d=(int)((mm>>z)&0xf); g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}
        const char* ll=" +0x"; for(int z=0;ll[z];z++) g_syscall_ctx->ser_putc(ll[z]);
        for(int z=28;z>=0;z-=4){int d=(int)((len>>z)&0xf); g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}
        const char* oo=" off0x"; for(int z=0;oo[z];z++) g_syscall_ctx->ser_putc(oo[z]);
        for(int z=28;z>=0;z-=4){int d=(int)((offset>>z)&0xf); g_syscall_ctx->ser_putc((char)(d<10?'0'+d:'a'+d-10));}
        g_syscall_ctx->ser_putc(']'); g_syscall_ctx->ser_putc('\r'); g_syscall_ctx->ser_putc('\n');
    }
    if ((flags & 0x20) || fd < 3 || fd >= EFI_NFD || !g_files[fd].used || g_files[fd].kind != FK_FILE || !g_files[fd].data) return m;
    uint64_t fsz = g_files[fd].size;
    if (offset < fsz) { uint64_t avail = fsz - offset, n = (avail < len) ? avail : len; memcpy(m, g_files[fd].data + offset, (size_t)n); }
    return m;
}

/* --- sys_munmap: free pages --- */
static int efi_sys_munmap(void* addr, uint64_t len) {
    if (!g_syscall_ctx || !g_syscall_ctx->bs || !addr) return -1;
    uint64_t pages = (len + 4095) / 4096;
    amni_bs_fp((efi_physical_address_t)addr, pages);
    return 0;
}

/* --- sys_brk: simple heap expansion --- */
/* efi_sys_brk used a SINGLE heap (g_syscall_ctx->heap_base/heap_end/heap_size) shared by EVERY process --
   fine for one process, but a fork()'d child (its own COW CR3, e.g. wineserver's internal daemonizing
   fork() inside open_master_socket, or any nested fork under an already-forked context) would see
   heap_base ALREADY non-zero (claimed by an earlier, unrelated process) and skip its own heap init;
   its brk() calls then fall through to "out of range" and silently return a stale heap_end pointer
   belonging to a DIFFERENT process's address space -- musl's malloc, believing it got a valid heap
   pointer, corrupts its own bookkeeping using that alien address. Fix: key heap state PER-CR3. */
#define EFI_NHEAP 16
static struct { uint64_t cr3; uint8_t* base; uint8_t* end; uint64_t size; } g_heap_tbl[EFI_NHEAP];
static void* efi_sys_brk(void* addr) {
    if (!g_syscall_ctx) return 0;
    uint64_t cr3; __asm__ volatile("mov %%cr3,%0":"=r"(cr3)); cr3 &= 0x000FFFFFFFFFF000ull;
    int hi = -1;
    for (int i = 0; i < EFI_NHEAP; i++) if (g_heap_tbl[i].cr3 == cr3 && g_heap_tbl[i].base) { hi = i; break; }
    if (hi < 0) { for (int i = 0; i < EFI_NHEAP; i++) if (!g_heap_tbl[i].base) { hi = i; break; } if (hi < 0) hi = 0; /* table full: reuse slot 0 rather than fail outright */ }

    /* First call for THIS cr3: allocate its own initial heap (256KB) */
    if (!g_heap_tbl[hi].base) {
        uint64_t init_size = 256 * 1024;
        uint8_t* nb = (uint8_t*)efi_sys_mmap(0, init_size, 0, 0);
        { extern uint64_t g_wine_img_base,g_wine_img_end; uint64_t nbv=(uint64_t)(uintptr_t)nb; if(nbv>=g_wine_img_base&&nbv<g_wine_img_end&&g_syscall_ctx&&g_syscall_ctx->ser_putc){ void(*pc)(char)=g_syscall_ctx->ser_putc; const char* m="[WI-BRK-INIT cr3="; for(int z=0;m[z];z++)pc(m[z]); for(int z=28;z>=0;z-=4){int d=(int)((cr3>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} const char* m2=" nb="; for(int z=0;m2[z];z++)pc(m2[z]); for(int z=44;z>=0;z-=4){int d=(int)((nbv>>z)&0xf);pc((char)(d<10?'0'+d:'a'+d-10));} pc(']'); pc('\n'); } } /* round 99: efi_sys_brk's own first-call heap init calls efi_sys_mmap directly -- round 97's own [WI-MMAP] watcher (same function) showed zero hits, possibly because this specific, very-early call happened before/outside its own 20-print cap's effective window, or the capture used didn't reach it. This is uncapped/unconditional (fires every time, not just first 20) to directly confirm whether THIS specific brk-init call is what produces the cursed g_wine_img address. */
        if (!nb || (uint64_t)(uintptr_t)nb > (uint64_t)-4096) return 0;
        g_heap_tbl[hi].cr3 = cr3; g_heap_tbl[hi].base = nb; g_heap_tbl[hi].end = nb; g_heap_tbl[hi].size = init_size;
    }

    if (!addr) return g_heap_tbl[hi].end;

    uint8_t* new_brk = (uint8_t*)addr;
    if (new_brk >= g_heap_tbl[hi].base &&
        new_brk <= g_heap_tbl[hi].base + g_heap_tbl[hi].size) {
        g_heap_tbl[hi].end = new_brk;
        return new_brk;
    }

    return g_heap_tbl[hi].end; /* out of range */
}

/* --- Initialize API table --- */
void amni_efi_syscalls_init(amni_efi_syscall_ctx_t* ctx, amni_kernel_api_t* api) {
    if (!ctx || !api) return;
    g_syscall_ctx = ctx;

    api->version = AMNI_API_VERSION;
    api->table_size = sizeof(amni_kernel_api_t);
    api->sys_write  = efi_sys_write;
    api->sys_read   = efi_sys_read;
    api->sys_exit   = efi_sys_exit;
    api->sys_mmap   = efi_sys_mmap;
    api->sys_mmap_fd = efi_sys_mmap_fd;
    api->sys_munmap = efi_sys_munmap;
    api->sys_brk    = efi_sys_brk;
    api->sys_open   = efi_sys_open;
    api->sys_close  = efi_sys_close;
    api->sys_lseek  = efi_sys_lseek;
    api->sys_fsize  = efi_sys_fsize;
    api->sys_finode = efi_sys_finode;
    api->sys_eventfd= efi_sys_eventfd;
    api->sys_pipe   = efi_sys_pipe;
    api->sys_dup2   = efi_sys_dup2;
    api->sys_dup    = efi_sys_dup;
    api->sys_socketpair = efi_sys_socketpair;
    api->sys_memfd_create = efi_sys_memfd_create;
    api->sys_ftruncate = efi_sys_ftruncate;
    api->sys_mkdir  = efi_sys_mkdir;
    api->sys_unlink = efi_sys_unlink;
    api->sys_access = efi_sys_access;
    api->sys_rename = efi_sys_rename;
    api->load_env   = efi_load_env;
    api->sys_fb_ioctl = efi_sys_fb_ioctl;
    api->wm_set_owner = amni_wm_set_owner;
    api->wm_close_owner = amni_wm_close_owner;
    api->sys_epoll  = efi_sys_epoll;
    api->sys_epoll_ctl = efi_sys_epoll_ctl;
    api->sys_epoll_wait = efi_sys_epoll_wait;
    api->sys_poll = efi_sys_poll;
    api->sys_socket = efi_sys_socket;
    api->sys_connect = efi_sys_connect;
    api->sys_bind = efi_sys_bind;
    api->sys_listen = efi_sys_listen;
    api->sys_accept = efi_sys_accept;
    api->sys_connect_unix = efi_sys_connect_unix;
    api->sys_send = efi_sys_send;
    api->sys_recv = efi_sys_recv;
    api->sys_fcntl = efi_sys_fcntl;
    api->sys_timerfd_create = efi_sys_timerfd_create;
    api->sys_timerfd_settime = efi_sys_timerfd_settime;
    api->sys_sendto = efi_sys_sendto;
    api->sys_recvfrom = efi_sys_recvfrom;
}
