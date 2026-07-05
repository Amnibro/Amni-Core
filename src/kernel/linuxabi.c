#include "amni_core/linuxabi.h"
#include "amni_core/ksubstrate.h"
static amni_kernel_api_t* g_lx_api;
static int g_lx_cowfork=0,g_lx_cow_active=0; static uint64_t g_lx_cow_parent_cr3=0,g_lx_cow_child_cr3=0,g_lx_cow_child_phys=0,g_lx_win_phys=0,g_lx_win_vbase=0;
void amni_linux_set_cowfork(int on, uint64_t child_phys){ g_lx_cowfork=on?1:0; g_lx_cow_child_phys=child_phys; g_lx_cow_active=0; }
static uint64_t g_lx_cow_stack_cp=0,g_lx_cow2_pcr3=0; static int g_lx_cow2_live=0,g_lx_cow2_n=0;
uint64_t g_lx_fk_rip,g_lx_fk_fl,g_lx_fk_cr3v,g_lx_fk_rsp,g_lx_fk_a0,g_lx_fk_a1,g_lx_fk_a2,g_lx_fk_a3,g_lx_fk_a4,g_lx_fk_a5,g_lx_fk_save,g_lx_fk_rax,g_lx_fk_rbx,g_lx_fk_rbp,g_lx_fk_r12,g_lx_fk_r13,g_lx_fk_r14,g_lx_fk_r15;
uint64_t g_lx_debug_resume_arg; /* round 162: scratch slot for the forkstyle-resume asm to stash *cstk (read via the CHILD's own cr3, right after the switch) into, since that jmpq never returns to C code -- printed later from the post-longjmp path in lx_run_one. */
void amni_linux_set_cowfork2(uint64_t prog_cp, uint64_t stack_cp){ g_lx_cowfork=2; g_lx_cow_child_phys=prog_cp; g_lx_cow_stack_cp=stack_cp; g_lx_cow_active=0; g_lx_cow2_live=0; g_lx_cow2_n=0; amni_sub_cow2_pt_reset(); }
void amni_linux_set_win_phys(uint64_t vbase, uint64_t phys){ g_lx_win_vbase=vbase; g_lx_win_phys=phys; }
static uint64_t g_lx_stack_vbase=0, g_lx_stack_phys=0;
void amni_linux_set_stack_win(uint64_t vbase, uint64_t phys){ g_lx_stack_vbase=vbase; g_lx_stack_phys=phys; }
uint64_t amni_linux_stack_vbase(void){ return g_lx_stack_vbase; }
uint64_t g_lx_nr,g_lx_a0,g_lx_a1,g_lx_a2,g_lx_a3,g_lx_a4,g_lx_a5;
uint64_t g_lx_ret_rip,g_lx_flags,g_lx_guest_rsp,g_lx_result;
uint64_t g_lx_ss;
int g_lx_exited,g_lx_code;
static uint64_t g_lx_fsbase; static int g_lx_setfs; static uint8_t g_lx_random[16];
static amni_jmpbuf_t g_lx_jmp;
static long g_lx_tidctr=1;
static long g_lx_pidctr=1; static int g_lx_vfork_pending=0; static uint64_t g_lx_vf_rip[4]={0},g_lx_vf_rsp[4]={0},g_lx_vf_flg[4]={0}; static long g_lx_vf_cpid[4]={0}; static long g_lx_zpid=0; static int g_lx_zstatus=0,g_lx_zreaped=1;
static struct { long pid; int status; } g_lx_zt[8]; static int g_lx_zt_n=0;
static int g_lx_enosys[24]; static int g_lx_enosys_n=0;
int amni_linux_enosys_count(void){return g_lx_enosys_n;}
int amni_linux_enosys_get(int i){return (i>=0&&i<g_lx_enosys_n)?g_lx_enosys[i]:-1;}
void amni_linux_enosys_reset(void){g_lx_enosys_n=0;}
typedef struct{int pid,ppid,state,exit_status;uint64_t cr3,entry_rip,entry_rsp;}amni_lx_proc_t;
static amni_lx_proc_t g_lx_proc[16];
void amni_linux_proc_reset(void){for(int i=0;i<16;i++)g_lx_proc[i].state=0;}
int amni_linux_proc_alloc(int ppid,uint64_t cr3,uint64_t rip,uint64_t rsp){for(int i=0;i<16;i++)if(!g_lx_proc[i].state){int pid=(int)(++g_lx_pidctr);g_lx_proc[i].pid=pid;g_lx_proc[i].ppid=ppid;g_lx_proc[i].state=1;g_lx_proc[i].exit_status=0;g_lx_proc[i].cr3=cr3;g_lx_proc[i].entry_rip=rip;g_lx_proc[i].entry_rsp=rsp;return pid;}return -1;}
int amni_linux_proc_find(int pid){for(int i=0;i<16;i++)if(g_lx_proc[i].state&&g_lx_proc[i].pid==pid)return i;return -1;}
int amni_linux_proc_set_zombie(int pid,int status){int i=amni_linux_proc_find(pid);return i<0?-1:(g_lx_proc[i].state=3,g_lx_proc[i].exit_status=status,0);}
int amni_linux_proc_reap(int ppid,int* status){for(int i=0;i<16;i++)if(g_lx_proc[i].state==3&&g_lx_proc[i].ppid==ppid){status?(*status=g_lx_proc[i].exit_status):0;g_lx_proc[i].state=4;return g_lx_proc[i].pid;}return -1;}
int amni_linux_proc_state(int pid){int i=amni_linux_proc_find(pid);return i<0?-1:g_lx_proc[i].state;}
int amni_linux_proc_count(void){int n=0;for(int i=0;i<16;i++)n+=(g_lx_proc[i].state&&g_lx_proc[i].state!=4)?1:0;return n;}
static amni_jmpbuf_t* g_lx_clone_cur=0; static uint64_t g_lx_clone_ctid=0; static int g_lx_clone_clear=0;
static uint64_t g_lx_c3func=0,g_lx_c3arg=0; static int g_lx_c3pending=0; /* clone3 (glibc 2.34+ pthread_create): the child reads func from RDX + arg from R8 (both survive the syscall); preserve them into the thread resume */
#define LX_NTH 16
static struct { int used,started,parked,forkstyle,fblocked,execd,waitreaped,spawn_exec; uint64_t child_stack,fn,tls,ctid,ret_rip,flags_reg,fs,s_rip,s_rsp,s_flg,s_a0,s_a1,s_a2,s_a3,s_a4,s_a5,s_nr,fk_cr3,fk_progphys,fk_a0,fk_a1,fk_a2,fk_a3,fk_a4,fk_a5,fuaddr,save_rsp,fk_rbx,fk_rbp,fk_r12,fk_r13,fk_r14,fk_r15,fk_fsbase; long tid; amni_jmpbuf_t ctx; } g_lx_pend[LX_NTH];
/* round 171: fk_fsbase -- the forkstyle-resume branch in lx_run_one (unlike the CLONE_THREAD branch, which restores FS-base from .tls) never touched the FS-base MSR at all before jumping into a resumed fork/execve child. It silently inherited whatever FS-base happened to be active from whoever ran immediately before it in lx_run_one's own round-robin scheduler -- a real, non-deterministic bug (root-caused across rounds 166-170: crash/no-crash AND crash LOCATION both varied between otherwise-identical runs, exactly what "inherits an essentially random prior thread's own TLS pointer" predicts). fk_fsbase captures the correct value at fork-creation time (the parent's own FS-base, matching real fork() semantics) and gets explicitly reset to 0 on execve (matching real exec() semantics -- the old TLS is no longer valid) -- then applied via wrmsr right before every forkstyle resume, the same established pattern already used for fk_rbx/fk_rbp/etc. */
static int g_lx_cur_idx=-1; static int g_lx_rr=0;
static void wrmsr(uint32_t m, uint64_t v);
static uint64_t rdmsr(uint32_t m);
void amni_linux_clone_record(void);
int amni_linux_futex_wait(void);
static void lx_park(void);
static int lx_run_one(void);
static int64_t lx_futex(uint64_t uaddr,uint64_t op,uint64_t val,uint64_t to);
void amni_linux_set_api(amni_kernel_api_t* api){ g_lx_api=api; }
static int(*g_lx_execve)(const char*,char**,char**)=0;
void amni_linux_set_execve(int(*fn)(const char*,char**,char**)){ g_lx_execve=fn; }
int amni_linux_exited(void){ return g_lx_exited; }
int amni_linux_exit_code(void){ return g_lx_code; }
uint64_t amni_linux_last_fsbase(void){ return g_lx_fsbase; }
static void(*g_lx_ser)(char)=0; static int g_lx_systrace=0; static int g_lx_sync_faked=0; static int g_reexecd=0; static int g_wine_lock_held=0; char* g_wine_user_exe=0;
static uint64_t g_lx_scount=0; static uint16_t g_lx_sring[256]; static int g_lx_srp=0;
static uint64_t g_lx_rdfd=0,g_lx_rdsz=0; static int64_t g_lx_rdret=0;
void amni_linux_set_trace(void(*p)(char),int on){ g_lx_ser=p; g_lx_systrace=on; }
static const char* g_lx_self_path="/usr/bin/claude";
void amni_linux_set_self_path(const char* p){ if(p)g_lx_self_path=p; }
static void lxhex(uint64_t v){ if(!g_lx_ser)return; char t[18]; int n=0; if(!v){ g_lx_ser('0'); return; } while(v){ t[n++]="0123456789abcdef"[v&15]; v>>=4; } while(n)g_lx_ser(t[--n]); }
void amni_lx_dbg_guard(void){ if(!g_lx_ser)return; const char* m="[UD-GUARD live="; while(*m)g_lx_ser(*m++); g_lx_ser((char)('0'+(g_lx_cow2_live?1:0))); const char* c2=" clonecur="; while(*c2)g_lx_ser(*c2++); g_lx_ser((char)('0'+(g_lx_clone_cur?1:0))); const char* i2=" idx="; while(*i2)g_lx_ser(*i2++); lxhex((uint64_t)(int64_t)g_lx_cur_idx); if(g_lx_cur_idx>=0 && g_lx_cur_idx<LX_NTH){ const char* f2=" fk="; while(*f2)g_lx_ser(*f2++); g_lx_ser((char)('0'+(g_lx_pend[g_lx_cur_idx].forkstyle?1:0))); } const char* r2=" reexecd="; while(*r2)g_lx_ser(*r2++); lxhex((uint64_t)g_reexecd); g_lx_ser(']'); }
void amni_lx_dump_pend(void){ if(!g_lx_ser)return; const char* m="[PEND cow2live="; while(*m)g_lx_ser(*m++); g_lx_ser((char)('0'+(g_lx_cow2_live?1:0))); for(int i=0;i<LX_NTH;i++){ if(!g_lx_pend[i].used)continue; const char* p="[ i="; while(*p)g_lx_ser(*p++); g_lx_ser((char)('0'+i)); const char* t=" tid="; while(*t)g_lx_ser(*t++); lxhex((uint64_t)g_lx_pend[i].tid); const char* fk=" fk="; while(*fk)g_lx_ser(*fk++); g_lx_ser((char)('0'+(g_lx_pend[i].forkstyle?1:0))); const char* pk=" pk="; while(*pk)g_lx_ser(*pk++); g_lx_ser((char)('0'+(g_lx_pend[i].parked?1:0))); const char* st=" st="; while(*st)g_lx_ser(*st++); g_lx_ser((char)('0'+(g_lx_pend[i].started?1:0))); const char* ex=" ex="; while(*ex)g_lx_ser(*ex++); g_lx_ser((char)('0'+(g_lx_pend[i].execd?1:0))); const char* wr=" wr="; while(*wr)g_lx_ser(*wr++); g_lx_ser((char)('0'+(g_lx_pend[i].waitreaped?1:0))); g_lx_ser(']'); } g_lx_ser(']'); }
static void lxtr(uint64_t v){ if(g_lx_systrace!=1||!g_lx_ser)return; g_lx_ser(g_lx_clone_cur?'<':'{'); lxhex(v); g_lx_ser(g_lx_clone_cur?'>':'}'); }
static void lxhb(void){ if(!g_lx_ser)return; const char* p="\n[HB "; while(*p)g_lx_ser(*p++); lxhex(g_lx_scount); g_lx_ser(' '); g_lx_ser('L'); g_lx_ser(':'); for(int i=0;i<256;i++){ lxhex(g_lx_sring[(g_lx_srp+i)&255]); g_lx_ser(','); } const char* q=" rd="; while(*q)g_lx_ser(*q++); lxhex(g_lx_rdfd); g_lx_ser('/'); lxhex(g_lx_rdsz); g_lx_ser('/'); lxhex((uint64_t)g_lx_rdret); g_lx_ser(']'); g_lx_ser('\n'); }
void amni_lx_dump_syshist(void){ lxhb(); }
static int64_t lx_readlink(const char* p, char* o, uint64_t cap){ if(!p||!o)return -22; const char* e="/proc/self/exe"; int i=0; while(e[i]&&p[i]==e[i])i++; if(!(e[i]==0&&p[i]==0))return -22; const char* r=g_lx_self_path; uint64_t n=0; while(r[n]&&n<cap){o[n]=r[n];n++;} return (int64_t)n; }
static struct { uint64_t base,len; } g_lx_mt[160]; static int g_lx_mtn=0;
static void lx_mt_add(uint64_t b, uint64_t l){ if(!b||b>=(uint64_t)-4096||!l)return; for(int i=0;i<g_lx_mtn;i++)if(g_lx_mt[i].base==b){g_lx_mt[i].len=l;return;} if(g_lx_mtn<160){g_lx_mt[g_lx_mtn].base=b;g_lx_mt[g_lx_mtn].len=l;g_lx_mtn++;} }
static int lx_mt_del(uint64_t b, uint64_t l){ for(int i=0;i<g_lx_mtn;i++)if(g_lx_mt[i].base==b&&g_lx_mt[i].len==l){ g_lx_mt[i]=g_lx_mt[--g_lx_mtn]; return 1; } return 0; }
static void lx_reclaim(void){ if(g_lx_api&&g_lx_api->sys_munmap)for(int i=0;i<g_lx_mtn;i++)g_lx_api->sys_munmap((void*)(uintptr_t)g_lx_mt[i].base,g_lx_mt[i].len); g_lx_mtn=0; }
static uint8_t lx_cmos(uint8_t r){ uint8_t v; __asm__ volatile("outb %0,$0x70"::"a"(r)); __asm__ volatile("inb $0x71,%0":"=a"(v)); return v; }
static uint64_t lx_rtc_epoch(void){ int g=0; while((lx_cmos(0x0A)&0x80)&&g++<100000){} uint8_t s=lx_cmos(0),mi=lx_cmos(2),h=lx_cmos(4),d=lx_cmos(7),mo=lx_cmos(8),y=lx_cmos(9),st=lx_cmos(0x0B); (st&4)?0:({s=(s&0x0F)+(s>>4)*10;mi=(mi&0x0F)+(mi>>4)*10;h=(h&0x0F)+(h>>4)*10;d=(d&0x0F)+(d>>4)*10;mo=(mo&0x0F)+(mo>>4)*10;y=(y&0x0F)+(y>>4)*10;0;}); int year=2000+y; if(mo<1||mo>12||d<1||d>31||year<2024||year>2099)return 0; static const uint64_t md[]={0,31,59,90,120,151,181,212,243,273,304,334}; uint64_t days=0; for(int yy=1970;yy<year;yy++)days+=(((yy%4==0&&yy%100!=0)||yy%400==0)?366:365); days+=md[mo-1]; ((mo>2)&&(((year%4==0&&year%100!=0)||year%400==0)))?days++:0; days+=d-1; return days*86400ull+(uint64_t)h*3600ull+(uint64_t)mi*60ull+(uint64_t)s; }
static uint64_t g_lx_epoch0=0,g_lx_tsc0=0,g_lx_tschz=0;
static void lx_outb(uint16_t p,uint8_t v){ __asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p)); }
static uint8_t lx_inb(uint16_t p){ uint8_t v; __asm__ volatile("inb %1,%0":"=a"(v):"Nd"(p)); return v; }
static uint64_t lx_calibrate_tschz(void){ uint8_t p=lx_inb(0x61); lx_outb(0x61,(uint8_t)((p&0xFCu)|0x01u)); lx_outb(0x43,0xB0); uint16_t cnt=0xFFFF; lx_outb(0x42,(uint8_t)(cnt&0xFF)); lx_outb(0x42,(uint8_t)(cnt>>8)); uint64_t t0=__builtin_ia32_rdtsc(); int g=0; while(!(lx_inb(0x61)&0x20u)&&g++<100000000){} uint64_t dc=__builtin_ia32_rdtsc()-t0; lx_outb(0x61,(uint8_t)(p&0xFCu)); uint64_t hz=(dc*1193182ull)/cnt; return (hz>100000000ull&&hz<10000000000ull)?hz:2500000000ull; }
static void lx_clock_init(void){ if(g_lx_tschz)return; g_lx_tschz=lx_calibrate_tschz(); g_lx_tsc0=__builtin_ia32_rdtsc(); uint64_t e=lx_rtc_epoch(); g_lx_epoch0=e?e:1749470000ull; }
static uint64_t lx_mono_ns(void){ lx_clock_init(); uint64_t d=__builtin_ia32_rdtsc()-g_lx_tsc0,hz=g_lx_tschz; return (d/hz)*1000000000ull+((d%hz)*1000000000ull)/hz; }
static uint64_t lx_realtime_ns(void){ lx_clock_init(); return g_lx_epoch0*1000000000ull+lx_mono_ns(); }
extern int g_wine_test; extern int amni_linux_in_cowfork_child(void); extern int g_lx_spawned_wine;
#define MFS_N 48
#define MFS_FDB 4096
static struct { int used,is_dir; char name[192]; uint8_t data[512]; uint32_t size; uint8_t* big; uint32_t bigsz; } g_mfs[MFS_N];
static struct { int used,ino; uint32_t pos; } g_mfd[MFS_N];
static char g_mfs_cwd[192]={'/',0};
static int mfs_seq(const char* a,const char* b){ int i=0; for(;a[i]&&b[i];i++) if(a[i]!=b[i]) return 0; return a[i]==b[i]; }
static int mfs_isdev(const char* p){ return p&&p[0]=='/'&&p[1]=='d'&&p[2]=='e'&&p[3]=='v'&&p[4]=='/'; }
static void mfs_norm(char* p){ char out[192]; int o=0; out[o++]='/'; int seg[64],nseg=0; int i=0; while(p[i]){ while(p[i]=='/')i++; if(!p[i])break; int s=i; while(p[i]&&p[i]!='/')i++; int l=i-s; if(l==1&&p[s]=='.')continue; if(l==2&&p[s]=='.'&&p[s+1]=='.'){ if(nseg>0)o=seg[--nseg]; continue; } if(o>0&&out[o-1]!='/'&&o<190)out[o++]='/'; if(nseg<64)seg[nseg++]=o; for(int k=0;k<l&&o<190;k++)out[o++]=p[s+k]; } out[o]=0; int k=0; for(;out[k];k++)p[k]=out[k]; p[k]=0; }
static void mfs_resolve(const char* p,char* out){ int o=0; if(!p||!p[0]){ out[0]='/'; out[1]=0; return; } if(p[0]=='/'){ for(int i=0;p[i]&&o<190;i++)out[o++]=p[i]; } else { for(int i=0;g_mfs_cwd[i]&&o<180;i++)out[o++]=g_mfs_cwd[i]; if(o==0||out[o-1]!='/')out[o++]='/'; for(int i=0;p[i]&&o<190;i++)out[o++]=p[i]; } out[o]=0; mfs_norm(out); }
static int mfs_find(const char* abs){ for(int i=0;i<MFS_N;i++) if(g_mfs[i].used&&mfs_seq(g_mfs[i].name,abs)) return i; return -1; }
static int mfs_make(const char* abs,int is_dir){ int i=mfs_find(abs); if(i>=0)return i; for(i=0;i<MFS_N;i++) if(!g_mfs[i].used){ g_mfs[i].used=1; g_mfs[i].is_dir=is_dir; int j=0; for(;abs[j]&&j<190;j++)g_mfs[i].name[j]=abs[j]; g_mfs[i].name[j]=0; g_mfs[i].size=0; g_mfs[i].big=0; g_mfs[i].bigsz=0; return i; } return -1; }
void amni_mfs_preload(const char* abs,uint8_t* data,uint32_t size){ int i=mfs_make(abs,0); if(i>=0){ g_mfs[i].big=data; g_mfs[i].bigsz=size; } }
uint8_t* amni_mfs_get(const char* abs,uint32_t* sz){ int i=mfs_find(abs); if(i<0)return 0; if(sz)*sz=g_mfs[i].big?g_mfs[i].bigsz:g_mfs[i].size; return g_mfs[i].big?g_mfs[i].big:g_mfs[i].data; }
static int64_t mfs_open(const char* p,int flags){ char abs[192]; mfs_resolve(p,abs); int i=mfs_find(abs); if(i<0){ if(flags&0x40)i=mfs_make(abs,0); else { if(g_lx_ser){const char* m="\n[mfo-miss ";while(*m)g_lx_ser(*m++);for(int z=0;abs[z]&&z<70;z++)g_lx_ser(abs[z]);g_lx_ser(']');} return -2; } } if(i<0)return -24; for(int f=0;f<MFS_N;f++) if(!g_mfd[f].used){ g_mfd[f].used=1; g_mfd[f].ino=i; g_mfd[f].pos=0; return MFS_FDB+f; } return -24; }
static void mfs_fillstat(int ino,uint8_t* b){ for(int i=0;i<144;i++)b[i]=0; uint32_t mode=g_mfs[ino].is_dir?(040000u|0700u):(0100000u|0600u); *(uint64_t*)(void*)(b+8)=(uint64_t)(ino+1000); *(uint64_t*)(void*)(b+16)=1; *(uint32_t*)(void*)(b+24)=mode; *(uint64_t*)(void*)(b+48)=g_mfs[ino].big?g_mfs[ino].bigsz:g_mfs[ino].size; *(uint64_t*)(void*)(b+56)=4096; }
static int64_t mfs_stat(const char* p,uint8_t* sb){ char abs[192]; mfs_resolve(p,abs); int i=mfs_find(abs); if(i<0)return -2; mfs_fillstat(i,sb); return 0; }
static int mfs_fdok(uint64_t fd){ return fd>=MFS_FDB && (fd-MFS_FDB)<MFS_N && g_mfd[fd-MFS_FDB].used; }
static uint64_t mfs_palloc(uint64_t len){ extern uint64_t g_ws_pool_cur,g_ws_pool_end; uint64_t b=(g_ws_pool_cur+0xFFFull)&~0xFFFull,l=(len+0xFFFull)&~0xFFFull; if(!l||!g_ws_pool_cur||b+l>g_ws_pool_end)return 0; g_ws_pool_cur=b+l; return b; }
static int64_t mfs_ftruncate(int fd,uint32_t len){ int ino=g_mfd[fd-MFS_FDB].ino; if(g_mfs[ino].big&&len<=g_mfs[ino].bigsz){ g_mfs[ino].bigsz=len; return 0; } uint64_t nb=mfs_palloc(len?len:4096); if(!nb)return -28; uint8_t* d=(uint8_t*)(uintptr_t)nb; for(uint32_t i=0;i<((len+7)&~7u);i+=8)*(uint64_t*)(void*)(d+i)=0; if(g_mfs[ino].big)for(uint32_t i=0;i<g_mfs[ino].bigsz&&i<len;i++)d[i]=g_mfs[ino].big[i]; g_mfs[ino].big=d; g_mfs[ino].bigsz=len; return 0; }
static int mfs_isvirt(const char* p){ if(mfs_isdev(p))return 1; if(!p||p[0]!='/')return 0; return (p[1]=='p'&&p[2]=='r'&&p[3]=='o'&&p[4]=='c'&&p[5]=='/')||(p[1]=='s'&&p[2]=='y'&&p[3]=='s'&&p[4]=='/'); }
static int64_t mfs_syscall(uint64_t nr,uint64_t a0,uint64_t a1,uint64_t a2,uint64_t a3,int child,int* h){ *h=1;
    switch(nr){
        case 2: { const char* p=(const char*)(uintptr_t)a0; char abs[192]; mfs_resolve(p,abs); if(mfs_find(abs)>=0)return mfs_open(p,(int)a1); if(child){ if(mfs_isdev(p)){*h=0;return 0;} return mfs_open(p,(int)a1); } if(!mfs_isvirt(p)&&(a1&3u)==0&&!(a1&0x40u)){ extern int amni_lx_cache_real(const char*); if(amni_lx_cache_real(abs))return mfs_open(p,(int)a1); } *h=0; return 0; }
        case 257: { const char* p=(const char*)(uintptr_t)a1; char abs[192]; mfs_resolve(p,abs); if(mfs_find(abs)>=0)return mfs_open(p,(int)a2); if(child){ if(mfs_isdev(p)){*h=0;return 0;} return mfs_open(p,(int)a2); } if(!mfs_isvirt(p)&&(a2&3u)==0&&!(a2&0x40u)){ extern int amni_lx_cache_real(const char*); if(amni_lx_cache_real(abs))return mfs_open(p,(int)a2); } *h=0; return 0; }
        case 4: case 6: { const char* p=(const char*)(uintptr_t)a0; char abs[192]; mfs_resolve(p,abs); if(mfs_find(abs)>=0)return mfs_stat(p,(uint8_t*)(uintptr_t)a1); if(child){ if(mfs_isdev(p)){*h=0;return 0;} return mfs_stat(p,(uint8_t*)(uintptr_t)a1); } *h=0; return 0; }
        case 262: { const char* p=(const char*)(uintptr_t)a1; char abs[192]; mfs_resolve(p,abs); if(mfs_find(abs)>=0)return mfs_stat(p,(uint8_t*)(uintptr_t)a2); if(child){ if(mfs_isdev(p)){*h=0;return 0;} return mfs_stat(p,(uint8_t*)(uintptr_t)a2); } *h=0; return 0; }
        case 21: { const char* p=(const char*)(uintptr_t)a0; char abs[192]; mfs_resolve(p,abs); if(mfs_find(abs)>=0)return 0; if(child){ if(mfs_isdev(p)){*h=0;return 0;} return -2; } *h=0; return 0; }
        case 83: { const char* p=(const char*)(uintptr_t)a0; if(!child){*h=0;return 0;} if(mfs_isdev(p)){*h=0;return 0;} char abs[192]; mfs_resolve(p,abs); mfs_make(abs,1); return 0; }
        case 80: { const char* p=(const char*)(uintptr_t)a0; if(!child){*h=0;return 0;} char abs[192]; mfs_resolve(p,abs); int o=0; for(;abs[o]&&o<190;o++)g_mfs_cwd[o]=abs[o]; g_mfs_cwd[o]=0; mfs_make(abs,1); return 0; }
        case 5: if(mfs_fdok(a0)){ mfs_fillstat(g_mfd[a0-MFS_FDB].ino,(uint8_t*)(uintptr_t)a1); return 0; } break;
        case 0: if(mfs_fdok(a0)){ int f=(int)(a0-MFS_FDB),ino=g_mfd[f].ino; uint8_t* src=g_mfs[ino].big?g_mfs[ino].big:g_mfs[ino].data; uint32_t sz=g_mfs[ino].big?g_mfs[ino].bigsz:g_mfs[ino].size; uint32_t pos=g_mfd[f].pos; if(pos>=sz)return 0; uint32_t k=sz-pos; if(k>a2)k=(uint32_t)a2; uint8_t* d=(uint8_t*)(uintptr_t)a1; for(uint32_t i=0;i<k;i++)d[i]=src[pos+i]; g_mfd[f].pos+=k; return k; } break;
        case 8: if(mfs_fdok(a0)){ int f=(int)(a0-MFS_FDB),ino=g_mfd[f].ino; uint32_t sz=g_mfs[ino].big?g_mfs[ino].bigsz:g_mfs[ino].size; uint32_t pos=(a2==1)?(g_mfd[f].pos+(uint32_t)a1):((a2==2)?(sz+(uint32_t)a1):(uint32_t)a1); g_mfd[f].pos=pos; return (int64_t)pos; } break;
        case 17: if(mfs_fdok(a0)){ int f=(int)(a0-MFS_FDB),ino=g_mfd[f].ino; uint8_t* src=g_mfs[ino].big?g_mfs[ino].big:g_mfs[ino].data; uint32_t sz=g_mfs[ino].big?g_mfs[ino].bigsz:g_mfs[ino].size; uint32_t off=(uint32_t)a3; if(off>=sz)return 0; uint32_t k=sz-off; if(k>a2)k=(uint32_t)a2; uint8_t* d=(uint8_t*)(uintptr_t)a1; for(uint32_t i=0;i<k;i++)d[i]=src[off+i]; return k; } break;
        case 77: if(mfs_fdok(a0))return mfs_ftruncate((int)a0,(uint32_t)a1); break;
        case 18: if(mfs_fdok(a0)){ int ino=g_mfd[a0-MFS_FDB].ino; uint32_t off=(uint32_t)a3,n=(uint32_t)a2; if(!g_mfs[ino].big||off+n>g_mfs[ino].bigsz){ if(mfs_ftruncate((int)a0,off+n)!=0)return -28; } const uint8_t* s=(const uint8_t*)(uintptr_t)a1; for(uint32_t i=0;i<n;i++)g_mfs[ino].big[off+i]=s[i]; return (int64_t)n; } break;
        case 1: if(mfs_fdok(a0)){ int f=(int)(a0-MFS_FDB),ino=g_mfd[f].ino; uint32_t pos=g_mfd[f].pos; uint64_t n=a2; if(pos+n>512)n=(pos<512)?(512-pos):0; const uint8_t* s=(const uint8_t*)(uintptr_t)a1; for(uint32_t i=0;i<n;i++)g_mfs[ino].data[pos+i]=s[i]; g_mfd[f].pos+=(uint32_t)n; if(g_mfd[f].pos>g_mfs[ino].size)g_mfs[ino].size=g_mfd[f].pos; return (int64_t)a2; } break;
        case 3: if(mfs_fdok(a0)){ g_mfd[a0-MFS_FDB].used=0; return 0; } break;
        case 72: case 73: if(mfs_fdok(a0))return 0; break;
    }
    *h=0; return 0;
}
int64_t amni_linux_dispatch(uint64_t nr, uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5){
{extern int g_wine_test;extern uint64_t g_wine_exec_gen;static int g5c=0;if(g_wine_test&&g_wine_exec_gen==4&&(nr==56||nr==57||nr==58)&&g_lx_ser){uint64_t cr3v;__asm__ volatile("mov %%cr3,%0":"=r"(cr3v));const char* m="[G5-CLONE gen=";while(*m)g_lx_ser(*m++);lxhex(g_wine_exec_gen);const char* mn=" nr=";while(*mn)g_lx_ser(*mn++);lxhex(nr);const char* mc=" cr3=";while(*mc)g_lx_ser(*mc++);lxhex(cr3v);g_lx_ser(']');}if(g_wine_test&&g_wine_exec_gen==4&&g5c++<400&&g_lx_ser){const char* m="[G5 gen=";while(*m)g_lx_ser(*m++);lxhex(g_wine_exec_gen);const char* mn=" nr=";while(*mn)g_lx_ser(*mn++);lxhex(nr);const char* m1=" a0=";while(*m1)g_lx_ser(*m1++);lxhex(a0);g_lx_ser(']');}}
    (void)a3;(void)a4;(void)a5;
    if(g_wine_test){ int child=amni_linux_in_cowfork_child(); if(child||g_lx_spawned_wine){ int h=0; int64_t mr=mfs_syscall(nr,a0,a1,a2,a3,child||g_lx_spawned_wine,&h); if(h)return mr; } } /* route the spawned main wine64's file ops fully through memfs too (not just the cowfork-child): in the ppvm CR3 a real-FS op hits g_lx_api->sys_* -> OVMF, whose 3-4GB code isn't mapped there -> #PF. memfs keeps it in-kernel. */
    g_lx_sring[(g_lx_srp++)&255]=(uint16_t)nr; if(g_lx_systrace==1&&g_lx_ser)g_lx_ser('s'); lxtr(nr); if(g_lx_systrace==2){ if(((++g_lx_scount)%50000ull)==0) lxhb(); }
    { extern int g_wine_test; static uint64_t swhb=0; ++swhb; if(g_wine_test && (swhb<=20 || (swhb%500ull)==0)) lxhb(); } /* round 136b: lowered from every-20000th to every-500th (plus the first 20 unconditionally) -- round 136's own first cut never fired even once in a 180s test, meaning total syscall count for the whole run is under 20,000 (the free-space scan itself is pure memory touches, not syscalls, so this is plausible -- ISR-HB alone saw ~343K faults with zero corresponding syscall volume). round 136: a SYSCALL-COUNT-driven heartbeat (not #PF-triggered like every other diagnostic in this investigation, and NOT a new interrupt/timer source -- amni_linux_dispatch is only ever entered by an already-executing guest syscall instruction, so this adds zero IDT/PIC risk, unlike arming a PIT would) -- v3.635's own ISR-HB confirmed #PF activity plateaus at a fixed, deterministic point (~343K faults) regardless of test duration, but couldn't say whether the CPU is genuinely halted afterward or busy doing something fault-free (a syscall loop, e.g. futex/poll/clock_gettime/nanosleep, none of which need to touch new memory). This piggybacks on lxhb (already built, already dumps the last 256 syscall numbers plus read-fd/size/ret state) rather than adding a new mechanism -- if this NEVER fires again after the #PF plateau, that's strong evidence of a genuine CPU-level halt/spin with no syscalls at all; if it keeps firing, lxhb's own dump reveals exactly which syscalls are running. */
    { extern int g_wine_test; static int pdw=0; static uint64_t last_e2=~0ull; if(g_wine_test && pdw<60 && g_lx_ser){ uint64_t cr3w; __asm__ volatile("mov %%cr3,%0":"=r"(cr3w)); cr3w&=0x000FFFFFFFFFF000ull; if(cr3w==0xdd03f000ull){ uint64_t* t=(uint64_t*)(uintptr_t)cr3w; uint64_t va=0x40000000ull; int ix[4]={(int)((va>>39)&0x1ff),(int)((va>>30)&0x1ff),(int)((va>>21)&0x1ff),(int)((va>>12)&0x1ff)}; uint64_t e2=0; int np_lv=-1; for(int lv=0;lv<3;lv++){ uint64_t e=t[ix[lv]]; if(!(e&1ull)){np_lv=lv;break;} if(lv==2){e2=e;break;} t=(uint64_t*)(uintptr_t)(e&0x000FFFFFFFFFF000ull);} if(e2!=last_e2){ last_e2=e2; pdw++; const char* m="\n[PDW nr="; while(*m)g_lx_ser(*m++); lxhex(nr); const char* m2=" np_lv="; while(*m2)g_lx_ser(*m2++); g_lx_ser((char)('0'+(np_lv+1))); const char* m3=" pd0="; while(*m3)g_lx_ser(*m3++); lxhex(e2); g_lx_ser(']'); } } } }
    switch(nr){
        case 1: { int64_t wr=(g_lx_api&&g_lx_api->sys_write)?(int64_t)g_lx_api->sys_write((int)a0,(const void*)(uintptr_t)a1,a2):(int64_t)a2; { extern int g_wine_test; static int rw=0; if(g_wine_test&&a0>=16&&rw++<80&&g_lx_ser){ const char* m="[RWW fd="; while(*m)g_lx_ser(*m++); lxhex(a0); const char* l2=" len="; while(*l2)g_lx_ser(*l2++); lxhex(a2); const char* r2=" r="; while(*r2)g_lx_ser(*r2++); lxhex((uint64_t)wr); g_lx_ser(']'); } } if(g_lx_systrace==1&&g_lx_ser){ g_lx_ser(g_lx_clone_cur?'W':'w'); lxhex(a0); g_lx_ser('='); lxhex((uint64_t)(uint32_t)wr); g_lx_ser(';'); } return wr; }
        case 0: { int64_t rr=(g_lx_api&&g_lx_api->sys_read)?(int64_t)g_lx_api->sys_read((int)a0,(void*)(uintptr_t)a1,a2):0; if(rr==-11&&a2){ extern int amni_efi_fd_blocking(int); if(amni_efi_fd_blocking((int)a0)){ int it=0; { extern int g_wine_test; if(g_wine_test&&g_lx_ser){ const char* m="[RLOOP-START fd="; while(*m)g_lx_ser(*m++); lxhex(a0); g_lx_ser(']'); } } while(rr==-11&&it++<6000){ if(g_lx_clone_cur)lx_park(); else amni_linux_pump_threads(); rr=g_lx_api->sys_read((int)a0,(void*)(uintptr_t)a1,a2); { extern int g_wine_test; if(g_wine_test&&g_lx_ser&&(it%500)==0){ const char* m="[RLOOP it="; while(*m)g_lx_ser(*m++); lxhex((uint64_t)it); const char* m2=" rr="; while(*m2)g_lx_ser(*m2++); lxhex((uint64_t)(int64_t)rr); g_lx_ser(']'); } } } { extern int g_wine_test; if(g_wine_test&&g_lx_ser){ const char* m="[RLOOP-END it="; while(*m)g_lx_ser(*m++); lxhex((uint64_t)it); const char* m2=" rr="; while(*m2)g_lx_ser(*m2++); lxhex((uint64_t)(int64_t)rr); g_lx_ser(']'); } } } } if(0&&!g_lx_clone_cur&&rr==0&&a2>=1&&g_lx_cow2_live&&!g_lx_sync_faked){ g_lx_sync_faked=1; if(a1)*(char*)(uintptr_t)a1=0; rr=1; if(g_lx_ser){const char* m="[syncfake fd="; while(*m)g_lx_ser(*m++); lxhex(a0); g_lx_ser(']');} } { extern int g_wine_test; static int rrd=0; if(g_wine_test&&a0>=16&&rr!=-11&&rrd++<80&&g_lx_ser){ const char* m="[RWR fd="; while(*m)g_lx_ser(*m++); lxhex(a0); const char* l2=" len="; while(*l2)g_lx_ser(*l2++); lxhex(a2); const char* r2=" r="; while(*r2)g_lx_ser(*r2++); lxhex((uint64_t)rr); g_lx_ser(']'); } } if(g_lx_systrace==2){ g_lx_rdfd=a0; g_lx_rdsz=a2; g_lx_rdret=rr; } if(g_lx_systrace==1&&g_lx_ser){ g_lx_ser(g_lx_clone_cur?'R':'r'); lxhex(a0); g_lx_ser('='); lxhex((uint64_t)(uint32_t)rr); g_lx_ser(';'); } return rr; }
        case 60: case 231: { { extern int g_wine_test; static int exc=0; if(g_wine_test && exc++<30 && g_lx_ser){ const char* m="\n[EXITCK nr="; while(*m)g_lx_ser(*m++); lxhex(nr); const char* m2=" idx="; while(*m2)g_lx_ser(*m2++); lxhex((uint64_t)(int64_t)g_lx_cur_idx); const char* m3=" cow2live="; while(*m3)g_lx_ser(*m3++); g_lx_ser((char)('0'+(g_lx_cow2_live?1:0))); const char* m4=" reexecd="; while(*m4)g_lx_ser(*m4++); lxhex((uint64_t)(int64_t)g_reexecd); const char* m5=" hasexecve="; while(*m5)g_lx_ser(*m5++); g_lx_ser((char)('0'+(g_lx_execve?1:0))); g_lx_ser(']'); } } if(g_lx_cur_idx<0 && g_lx_cow2_live && g_reexecd<2 && g_lx_execve){ g_reexecd++; char* rexe=(g_reexecd==1)?(char*)"wineboot":g_wine_user_exe; if(rexe){ static char* rav[3]={(char*)"/usr/bin/wine64",0,0}; rav[1]=rexe; static char* rev[]={(char*)"WINEPREFIX=/wineprefix",(char*)"HOME=/",(char*)"WINELOADER=/usr/bin/wine64",(char*)"WINESERVER=/usr/bin/wineserver",(char*)"WINEARCH=win64",0}; if(g_lx_ser){extern uint64_t g_wine_exec_gen; const char* m="\n[REEXEC wine64 "; while(*m)g_lx_ser(*m++); for(char* p=rexe;*p;p++)g_lx_ser(*p); const char* mg0=" gen-before="; while(*mg0)g_lx_ser(*mg0++); lxhex(g_wine_exec_gen); m=" -- wineserver clone alive]\n"; while(*m)g_lx_ser(*m++);} g_lx_execve("/usr/bin/wine64",rav,rev); if(g_lx_ser){const char* m="[reexec returned -> exit]\n"; while(*m)g_lx_ser(*m++);} } } if(g_lx_ser){extern uint64_t g_wine_exec_gen; const char* m="\n[EXIT gen="; while(*m)g_lx_ser(*m++); lxhex(g_wine_exec_gen); m=" idx="; while(*m)g_lx_ser(*m++); lxhex((uint64_t)(int64_t)g_lx_cur_idx); m=" rip="; while(*m)g_lx_ser(*m++); lxhex(g_lx_ret_rip); m=" code="; while(*m)g_lx_ser(*m++); lxhex(a0); g_lx_ser(']'); { uint8_t* cp=(uint8_t*)(uintptr_t)(g_lx_ret_rip-16ull); const char* mc="[c "; while(*mc)g_lx_ser(*mc++); for(int z=0;z<48;z++){ uint8_t b=cp[z]; g_lx_ser("0123456789abcdef"[b>>4]); g_lx_ser("0123456789abcdef"[b&15]); } g_lx_ser(']'); uint64_t* sp=(uint64_t*)(uintptr_t)g_lx_guest_rsp; const char* ms="[s"; while(*ms)g_lx_ser(*ms++); for(int z=0;z<12;z++){ g_lx_ser(' '); lxhex(sp[z]); } g_lx_ser(']'); uint64_t c2=sp[2]; if(c2>0x100000ull&&c2<0x80000000ull){ uint8_t* c2p=(uint8_t*)(uintptr_t)(c2-32ull); const char* mx="[c2 "; while(*mx)g_lx_ser(*mx++); lxhex(c2); g_lx_ser(':'); for(int z=0;z<64;z++){ uint8_t b=c2p[z]; g_lx_ser("0123456789abcdef"[b>>4]); g_lx_ser("0123456789abcdef"[b&15]); } g_lx_ser(']'); { const char* mg="[got "; while(*mg)g_lx_ser(*mg++); uint64_t gad[2]={0x7e579f58ull,0x7e579fc8ull}; for(int gi=0;gi<2;gi++){ uint64_t fp=*(uint64_t*)(uintptr_t)gad[gi]; lxhex(gad[gi]); g_lx_ser('='); lxhex(fp); g_lx_ser(':'); if(fp>0x100000ull&&fp<0x80000000ull){ uint8_t* fpp=(uint8_t*)(uintptr_t)fp; for(int z=0;z<24;z++){ uint8_t b=fpp[z]; g_lx_ser("0123456789abcdef"[b>>4]); g_lx_ser("0123456789abcdef"[b&15]); } } g_lx_ser(gi==0?';':']'); } } } } g_lx_ser('\n');} if(g_lx_cow2_live&&g_lx_cur_idx>=0&&g_lx_pend[g_lx_cur_idx].forkstyle&&g_lx_clone_cur){ int ci=g_lx_cur_idx; (g_lx_zt_n<8)?(g_lx_zt[g_lx_zt_n].pid=g_lx_pend[ci].tid,g_lx_zt[g_lx_zt_n].status=(int)a0,g_lx_zt_n++,0):0; amni_linux_proc_set_zombie((int)g_lx_pend[ci].tid,(int)a0); (g_lx_api&&g_lx_api->wm_close_owner)?g_lx_api->wm_close_owner((int)g_lx_pend[ci].tid):0; amni_longjmp_cr3(g_lx_clone_cur,1,g_lx_cow2_pcr3); } if(g_lx_vfork_pending){ int d=--g_lx_vfork_pending; g_lx_zpid=g_lx_vf_cpid[d]; g_lx_zstatus=(int)a0; g_lx_zreaped=0; amni_linux_proc_set_zombie((int)g_lx_vf_cpid[d],(int)a0); g_lx_cow_active?({__asm__ volatile("mov %0,%%cr3"::"r"(g_lx_cow_parent_cr3):"memory");g_lx_cow_active=0;0;}):0; g_lx_ret_rip=g_lx_vf_rip[d]; g_lx_guest_rsp=g_lx_vf_rsp[d]; g_lx_flags=g_lx_vf_flg[d]; return (int64_t)g_lx_vf_cpid[d]; } g_lx_exited=1; g_lx_code=(int)a0; return 0; }
        case 57: case 58: { if(g_lx_vfork_pending>=2)return -11; if(g_lx_clone_cur&&g_lx_cur_idx>=0&&g_lx_pend[g_lx_cur_idx].forkstyle){ extern uint64_t amni_fork_cow_cr3(uint64_t); extern int g_cow_mark_parent; uint64_t cstk=g_lx_guest_rsp; g_cow_mark_parent=1; uint64_t fcr3=amni_fork_cow_cr3(cstk); int fi=-1; if(fcr3){for(fi=0;fi<LX_NTH;fi++)if(!g_lx_pend[fi].used)break;} if(fcr3&&fi>=0&&fi<LX_NTH){ long fpid=amni_linux_proc_alloc(1,fcr3,g_lx_ret_rip,cstk); fpid=(fpid>0)?fpid:(++g_lx_pidctr); g_lx_pend[fi].used=1; g_lx_pend[fi].started=0; g_lx_pend[fi].parked=0; g_lx_pend[fi].forkstyle=1; g_lx_pend[fi].fblocked=0; g_lx_pend[fi].spawn_exec=0; g_lx_pend[fi].child_stack=cstk; g_lx_pend[fi].save_rsp=g_lx_guest_rsp; g_lx_pend[fi].ret_rip=g_lx_ret_rip; g_lx_pend[fi].flags_reg=g_lx_flags; g_lx_pend[fi].fk_cr3=fcr3; g_lx_pend[fi].fk_progphys=0; g_lx_pend[fi].fk_a0=g_lx_a0; g_lx_pend[fi].fk_a1=g_lx_a1; g_lx_pend[fi].fk_a2=g_lx_a2; g_lx_pend[fi].fk_a3=g_lx_a3; g_lx_pend[fi].fk_a4=g_lx_a4; g_lx_pend[fi].fk_a5=g_lx_a5; g_lx_pend[fi].tid=fpid; g_lx_pend[fi].ctid=0; g_lx_pend[fi].tls=0; g_lx_pend[fi].fk_fsbase=rdmsr(0xC0000100u); { uint8_t* sv=(uint8_t*)(uintptr_t)g_lx_guest_rsp; g_lx_pend[fi].fk_rbx=*(uint64_t*)(sv-136); g_lx_pend[fi].fk_rbp=*(uint64_t*)(sv-144); g_lx_pend[fi].fk_r12=*(uint64_t*)(sv-152); g_lx_pend[fi].fk_r13=*(uint64_t*)(sv-160); g_lx_pend[fi].fk_r14=*(uint64_t*)(sv-168); g_lx_pend[fi].fk_r15=*(uint64_t*)(sv-176); } /* COPY callee-saved regs into the PERSISTENT pend struct NOW (at fork-creation, while the syscall-entry stub's stack-relative save at guest_rsp-136..-176 is still fresh) instead of relying on that transient stack slot surviving untouched until this fork is scheduled to resume -- ANY intervening syscall reusing nearby guest-stack memory before then would silently clobber it, corrupting rbx/rbp/r12-r15 for the resumed child (root cause of a #UD crash computing a garbage ~4.5GB address deep in a nested fork, e.g. wineserver's own daemonizing fork() inside open_master_socket). */ if(g_lx_ser){const char* m="\n[NESTED-FORK pid="; while(*m)g_lx_ser(*m++); lxhex((uint64_t)fpid); g_lx_ser(']');g_lx_ser('\n');} return fpid; } return -11; } if(g_lx_cowfork==2&&g_lx_cow2_n<8&&g_lx_cow_child_phys&&g_lx_cow_stack_cp){ int cidx=g_lx_cow2_n; uint64_t pcp=g_lx_cow_child_phys+(uint64_t)cidx*0x400000ull,scp=g_lx_cow_stack_cp+(uint64_t)cidx*0x400000ull; uint64_t fcr3=amni_sub_fork2_cr3n(cidx,g_lx_win_vbase,g_lx_win_phys,pcp,g_lx_stack_vbase,g_lx_stack_phys,scp); if(!fcr3)return -11; g_lx_cow2_n++; int fi; for(fi=0;fi<LX_NTH;fi++)if(!g_lx_pend[fi].used)break; if(fi==LX_NTH)return -11; long fpid=amni_linux_proc_alloc(1,fcr3,g_lx_ret_rip,g_lx_guest_rsp); fpid=(fpid>0)?fpid:(++g_lx_pidctr); g_lx_pend[fi].used=1; g_lx_pend[fi].started=0; g_lx_pend[fi].parked=0; g_lx_pend[fi].forkstyle=1; g_lx_pend[fi].fblocked=0; g_lx_pend[fi].spawn_exec=0; g_lx_pend[fi].child_stack=g_lx_guest_rsp; g_lx_pend[fi].save_rsp=g_lx_guest_rsp; g_lx_pend[fi].ret_rip=g_lx_ret_rip; g_lx_pend[fi].flags_reg=g_lx_flags; g_lx_pend[fi].fk_cr3=fcr3; g_lx_pend[fi].fk_progphys=pcp; g_lx_pend[fi].fk_a0=g_lx_a0; g_lx_pend[fi].fk_a1=g_lx_a1; g_lx_pend[fi].fk_a2=g_lx_a2; g_lx_pend[fi].fk_a3=g_lx_a3; g_lx_pend[fi].fk_a4=g_lx_a4; g_lx_pend[fi].fk_a5=g_lx_a5; g_lx_pend[fi].tid=fpid; g_lx_pend[fi].ctid=0; g_lx_pend[fi].tls=0; g_lx_pend[fi].fk_fsbase=rdmsr(0xC0000100u); { uint8_t* sv=(uint8_t*)(uintptr_t)g_lx_guest_rsp; g_lx_pend[fi].fk_rbx=*(uint64_t*)(sv-136); g_lx_pend[fi].fk_rbp=*(uint64_t*)(sv-144); g_lx_pend[fi].fk_r12=*(uint64_t*)(sv-152); g_lx_pend[fi].fk_r13=*(uint64_t*)(sv-160); g_lx_pend[fi].fk_r14=*(uint64_t*)(sv-168); g_lx_pend[fi].fk_r15=*(uint64_t*)(sv-176); } g_lx_cow2_live=1; g_lx_ser?({const char* m="\n[F2reg cr3="; while(*m)g_lx_ser(*m++); lxhex(fcr3); m=" pid="; while(*m)g_lx_ser(*m++); lxhex((uint64_t)fpid); m="]\n"; while(*m)g_lx_ser(*m++);0;}):0; return fpid; } uint64_t ccr3=(g_lx_cowfork==1&&!g_lx_cow_active&&g_lx_cow_child_phys&&g_lx_win_phys)?amni_sub_dup_window(g_lx_win_vbase,g_lx_win_phys,g_lx_cow_child_phys):0; long cp=amni_linux_proc_alloc(1,ccr3,g_lx_ret_rip,g_lx_guest_rsp); cp=(cp>0)?cp:(++g_lx_pidctr); {int d=g_lx_vfork_pending; g_lx_vf_rip[d]=g_lx_ret_rip; g_lx_vf_rsp[d]=g_lx_guest_rsp; g_lx_vf_flg[d]=g_lx_flags; g_lx_vf_cpid[d]=cp; g_lx_vfork_pending=d+1;} ccr3?({__asm__ volatile("mov %%cr3,%0":"=r"(g_lx_cow_parent_cr3));g_lx_cow_child_cr3=ccr3;g_lx_cow_active=1;__asm__ volatile("mov %0,%%cr3"::"r"(ccr3):"memory");0;}):0; return 0; }
        case 61: case 247: { if(g_lx_cow2_live){ long want=(long)((nr==247)?a1:a0); int fz=-1,guard=0; while(fz<0&&guard++<10){ for(int zi=0;zi<g_lx_zt_n;zi++)if(want<=0||g_lx_zt[zi].pid==want){ fz=zi; break; } if(fz>=0)break; if(!lx_run_one())break; } if(fz>=0){ extern int g_wine_test; void* st=(void*)(uintptr_t)((nr==247)?a2:a1); if(st)*(int*)st=g_wine_test?0:((g_lx_zt[fz].status&0xff)<<8); long rp=g_lx_zt[fz].pid; if(g_lx_ser){const char* m="[w4zomb0 pid="; while(*m)g_lx_ser(*m++); lxhex((uint64_t)rp); g_lx_ser(']');} for(int zi=fz;zi<g_lx_zt_n-1;zi++)g_lx_zt[zi]=g_lx_zt[zi+1]; g_lx_zt_n--; amni_linux_proc_reap(1,0); return rp; } { for(int ai=0;ai<LX_NTH;ai++)if(g_lx_pend[ai].used&&g_lx_pend[ai].forkstyle&&g_lx_pend[ai].execd&&!g_lx_pend[ai].waitreaped&&(want<=0||g_lx_pend[ai].tid==want)){ g_lx_pend[ai].waitreaped=1; void* dst=(void*)(uintptr_t)((nr==247)?a2:a1); if(dst)*(int*)dst=0; if(g_lx_ser){const char* m="[w4execd0 pid="; while(*m)g_lx_ser(*m++); lxhex((uint64_t)g_lx_pend[ai].tid); g_lx_ser(']'); } return g_lx_pend[ai].tid; } int alv=0; for(int ai=0;ai<LX_NTH;ai++)if(g_lx_pend[ai].used&&g_lx_pend[ai].forkstyle&&!g_lx_pend[ai].waitreaped&&(want<=0||g_lx_pend[ai].tid==want)){alv=1;break;} if(alv){ if(g_lx_ser){const char* m="[w4alv0 want="; while(*m)g_lx_ser(*m++); lxhex((uint64_t)(uint64_t)want); g_lx_ser(']');} return 0; } } return -10; } if(g_lx_zpid&&!g_lx_zreaped){ void* st=(void*)(uintptr_t)((nr==247)?a2:a1); if(st)*(int*)st=(g_lx_zstatus&0xff)<<8; g_lx_zreaped=1; amni_linux_proc_reap(1,0); return g_lx_zpid; } return -10; }
        case 12: return (g_lx_api&&g_lx_api->sys_brk)?(int64_t)(uintptr_t)g_lx_api->sys_brk((void*)(uintptr_t)a0):0;
        case 21: { const char* p=(const char*)(uintptr_t)a0; if(!p||!p[0])return -2; if(g_lx_api&&g_lx_api->sys_access)return g_lx_api->sys_access(p); if(!g_lx_api||!g_lx_api->sys_open)return -2; int64_t fd=g_lx_api->sys_open(p,0,0); if(fd<0)return -2; if(g_lx_api->sys_close)g_lx_api->sys_close((int)fd); return 0; }
        case 83: case 258: { const char* p=(const char*)(uintptr_t)((nr==258)?a1:a0); return (g_lx_api&&g_lx_api->sys_mkdir&&p)?g_lx_api->sys_mkdir(p):0; }
        case 87: case 263: { const char* p=(const char*)(uintptr_t)((nr==263)?a1:a0); return (g_lx_api&&g_lx_api->sys_unlink&&p)?g_lx_api->sys_unlink(p):0; }
        case 82: { const char* o=(const char*)(uintptr_t)a0,* n=(const char*)(uintptr_t)a1; return (g_lx_api&&g_lx_api->sys_rename&&o&&n)?g_lx_api->sys_rename(o,n):-2; }
        case 264: case 316: { const char* o=(const char*)(uintptr_t)a1,* n=(const char*)(uintptr_t)a3; return (g_lx_api&&g_lx_api->sys_rename&&o&&n)?g_lx_api->sys_rename(o,n):-2; }
        case 90: case 91: case 268: return 0;
        case 235: case 261: case 280: return 0;
        case 9: { { extern int g_wine_test; static int mfc=0; if(g_wine_test&&a0>=0x80000000ull&&a0<0xC0000000ull&&mfc++<20&&g_lx_ser){ const char* m="\n[MMAP-PDPT2 a0="; while(*m)g_lx_ser(*m++); lxhex(a0); const char* m1=" len="; while(*m1)g_lx_ser(*m1++); lxhex(a1); const char* m2=" flags="; while(*m2)g_lx_ser(*m2++); lxhex(a3); const char* m3=(a3&0x10ull)?" FIXED":" not-fixed"; while(*m3)g_lx_ser(*m3++); g_lx_ser(']'); } } {extern int g_wine_test;extern uint64_t g_wine_exec_gen;if(g_wine_test&&g_wine_exec_gen==4&&g_lx_ser){const char* m="[G5-MMAP a0=";while(*m)g_lx_ser(*m++);lxhex(a0);const char* m1=" a1=";while(*m1)g_lx_ser(*m1++);lxhex(a1);const char* m2=" a2=";while(*m2)g_lx_ser(*m2++);lxhex(a2);const char* m3=" a3=";while(*m3)g_lx_ser(*m3++);lxhex(a3);const char* m4=" a4=";while(*m4)g_lx_ser(*m4++);lxhex(a4);g_lx_ser(']');}} { extern int g_wine_test,amni_linux_in_cowfork_child(void); extern uint64_t g_ws_pool_cur,g_ws_pool_end; if(g_wine_test){ if(a4>=4096&&(a4-4096)<MFS_N&&g_mfd[a4-4096].used){ int ino=g_mfd[a4-4096].ino; if(g_mfs[ino].big){ if(amni_linux_in_cowfork_child()&&(a3&0x1ull))return (int64_t)(uintptr_t)(g_mfs[ino].big+a5); /* keep the raw-file-ptr shortcut ONLY for MAP_SHARED (a3&0x1) — shared file mmaps must alias the real file. MAP_PRIVATE module loads (fl=2/0x12) fall through to alloc-at-a0 + copy so they land in the Windows/PPVM region (a0=0 -> ppvm bump 0x40000000+ like the MAIN), NOT at the memfs file location (~0x152xxxxx) where they overlapped the unix ntdll.so -> __wine_main not found. */ uint32_t avail=(a5<g_mfs[ino].bigsz)?(g_mfs[ino].bigsz-(uint32_t)a5):0; int64_t mr=(g_lx_api&&g_lx_api->sys_mmap)?(int64_t)(uintptr_t)g_lx_api->sys_mmap((void*)(uintptr_t)a0,a1,(int)(a2|2),(int)(a3|0x20)):(int64_t)-12; if(mr>0&&(uint64_t)mr<(uint64_t)-4096){ uint8_t* dst=(uint8_t*)(uintptr_t)mr; const uint8_t* s=g_mfs[ino].big+a5; uint64_t cp=(a1<avail)?a1:avail; for(uint64_t i=0;i<cp;i++)dst[i]=s[i]; for(uint64_t i=cp;i<a1;i++)dst[i]=0; if(!(a3&0x10ull))lx_mt_add((uint64_t)mr,((a1+4095)&~4095ull)); { extern char* g_wine_user_exe; static int mlt=0; if(g_wine_user_exe&&mlt<8&&g_lx_ser){ const char* nmx=g_mfs[ino].name; const char* base=g_wine_user_exe; for(const char* p=g_wine_user_exe;*p;p++)if(*p=='/')base=p+1; int match=1; for(int z=0;;z++){ if(!base[z]){ if(nmx[z])match=0; break; } if(nmx[z]!=base[z]){match=0;break;} } if(match){ mlt++; const char* m="\n[WINE64-TARGET-MMAP "; while(*m)g_lx_ser(*m++); for(int z=0;nmx[z]&&z<60;z++)g_lx_ser(nmx[z]); const char* m2=" off="; while(*m2)g_lx_ser(*m2++); lxhex(a5); const char* m3=" idx="; while(*m3)g_lx_ser(*m3++); lxhex((uint64_t)(int64_t)g_lx_cur_idx); g_lx_ser(']'); } } } /* round 179: the missing wine64-specific execution marker identified in round 178's own "what to work on next" -- fires when wine64's own PE-loading path (this same memfs-mmap mechanism the pre-existing ntdll-specific [MODLD] diagnostic already uses) mmaps a file whose own name matches g_wine_user_exe's own basename (the CURRENT wine64 target, e.g. "winmsg_gui.exe"), distinct from the native PE-loader's own, separate [win-out]/WIN-LOAD markers. If this NEVER fires, wine64 never even reaches the point of loading the target's own PE image; if it fires but no further target-specific activity follows, wine64 loads it but the target program's own code doesn't visibly run within the test window. */
{ static int ml=0; const char* nm=g_mfs[ino].name; int isnt=0; for(int z=0;nm[z];z++)if(nm[z]=='n'&&nm[z+1]=='t'&&nm[z+2]=='d'&&nm[z+3]=='l'&&nm[z+4]=='l'){isnt=1;break;} if(isnt&&ml++<8&&g_lx_ser){ const char* m="\n[MODLD "; while(*m)g_lx_ser(*m++); for(int z=0;nm[z]&&z<60;z++)g_lx_ser(nm[z]); const char* m2=" off="; while(*m2)g_lx_ser(*m2++); lxhex(a5); const char* m3=" ->"; while(*m3)g_lx_ser(*m3++); lxhex((uint64_t)mr); const char* m4=" idx="; while(*m4)g_lx_ser(*m4++); lxhex((uint64_t)(int64_t)g_lx_cur_idx); g_lx_ser(']'); { uint64_t cr3n; __asm__ volatile("mov %%cr3,%0":"=r"(cr3n)); uint64_t* tn=(uint64_t*)(uintptr_t)(cr3n&0x000FFFFFFFFFF000ull); uint64_t vn=(uint64_t)mr; int ixn[4]={(int)((vn>>39)&0x1ff),(int)((vn>>30)&0x1ff),(int)((vn>>21)&0x1ff),(int)((vn>>12)&0x1ff)}; const char* mp="[MODLD-PDE"; while(*mp)g_lx_ser(*mp++); for(int lvn=0;lvn<4;lvn++){ uint64_t en=tn[ixn[lvn]]; g_lx_ser(' ');g_lx_ser('L');g_lx_ser((char)('4'-lvn));g_lx_ser('='); for(int zn=60;zn>=0;zn-=4){int dn=(int)((en>>zn)&0xf);g_lx_ser((char)(dn<10?'0'+dn:'a'+dn-10));} if(!(en&1)){const char* np=" NP";while(*np)g_lx_ser(*np++);break;} if((en&0x80)&&lvn<3){const char* hp=" HUGE";while(*hp)g_lx_ser(*hp++);break;} tn=(uint64_t*)(uintptr_t)(en&0x000FFFFFFFFFF000ull);} g_lx_ser(']'); } } } return mr; } return (int64_t)(uintptr_t)(g_mfs[ino].big+a5); } } {extern int g_wine_test;extern uint64_t g_wine_exec_gen;if(g_wine_test&&g_wine_exec_gen==4&&g_lx_ser){int icc=amni_linux_in_cowfork_child();uint64_t base9=(g_ws_pool_cur+0xFFFull)&~0xFFFull,ln9=(a1+0xFFFull)&~0xFFFull;const char* m="[G5-WSCHK icc=";while(*m)g_lx_ser(*m++);g_lx_ser((char)('0'+(icc&1)));const char* m1=" a3and20=";while(*m1)g_lx_ser(*m1++);g_lx_ser((char)('0'+((a3&0x20ull)?1:0)));const char* m2=" wscur=";while(*m2)g_lx_ser(*m2++);lxhex(g_ws_pool_cur);const char* m3=" wsend=";while(*m3)g_lx_ser(*m3++);lxhex(g_ws_pool_end);const char* m4=" fits=";while(*m4)g_lx_ser(*m4++);g_lx_ser((char)('0'+((ln9&&base9+ln9<=g_ws_pool_end)?1:0)));g_lx_ser(']');}} /* round 119: does this specific mmap call (the one whose own [G5-MMAP-RET] never printed in a fresh boot capture, appearing twice identically back-to-back) take the cowfork-child g_ws_pool fast path below? That path returns BEFORE the normal [G5-MMAP-RET] print further down, which would fully explain the missing return log. */
if(amni_linux_in_cowfork_child()&&(a3&0x20ull)&&!(a3&0x10ull)&&!(a3&0x100000ull)&&g_ws_pool_cur){ uint64_t base=(g_ws_pool_cur+0xFFFull)&~0xFFFull,ln=(a1+0xFFFull)&~0xFFFull; if(ln&&base+ln<=g_ws_pool_end){ g_ws_pool_cur=base+ln; uint8_t* d=(uint8_t*)(uintptr_t)base; for(uint64_t i=0;i<ln;i+=8)*(uint64_t*)(void*)(d+i)=0; { extern int g_wine_test; extern uint64_t g_wine_exec_gen; if(g_wine_test&&g_wine_exec_gen==4&&g_lx_ser){ const char* m="[G5-WS-RET r="; while(*m)g_lx_ser(*m++); lxhex(base); g_lx_ser(']'); } } return (int64_t)base; } }/* MAP_FIXED_NOREPLACE (0x100000) is ALSO a fixed-address request like MAP_FIXED (0x10) -- round 63: wine's KUSER_SHARED_DATA mmap(0x7ffe0000,...,MAP_FIXED_NOREPLACE|MAP_ANONYMOUS,...) was silently ignoring a0 and getting a g_ws_pool address instead, so wine's own post-mmap addr check failed -> c0000018 */ } }int64_t r=(g_lx_api&&g_lx_api->sys_mmap_fd)?(int64_t)(uintptr_t)g_lx_api->sys_mmap_fd((void*)(uintptr_t)a0,a1,(int)a2,(int)a3,(int)a4,a5):((g_lx_api&&g_lx_api->sys_mmap)?(int64_t)(uintptr_t)g_lx_api->sys_mmap((void*)(uintptr_t)a0,a1,(int)a2,(int)a3):(int64_t)-12); { extern int g_wine_test; static int mrc=0; if(g_wine_test&&(uint64_t)r>=0x80000000ull&&(uint64_t)r<0xC0000000ull&&mrc++<20&&g_lx_ser){ const char* m="\n[MMAP-RET-PDPT2 a0="; while(*m)g_lx_ser(*m++); lxhex(a0); const char* m1=" len="; while(*m1)g_lx_ser(*m1++); lxhex(a1); const char* m2=" flags="; while(*m2)g_lx_ser(*m2++); lxhex(a3); const char* m3=" ->r="; while(*m3)g_lx_ser(*m3++); lxhex((uint64_t)r); g_lx_ser(']'); } } { extern int g_wine_test,amni_linux_in_cowfork_child(void); if(g_wine_test&&amni_linux_in_cowfork_child()&&g_lx_ser){ const char* m="\n[ws-mmap fd="; while(*m)g_lx_ser(*m++); lxhex(a4); const char* m2=" fl="; while(*m2)g_lx_ser(*m2++); lxhex(a3); const char* m3=" len="; while(*m3)g_lx_ser(*m3++); lxhex(a1); const char* m4=" ->"; while(*m4)g_lx_ser(*m4++); lxhex((uint64_t)r); g_lx_ser(']'); } } {extern int g_wine_test;extern uint64_t g_wine_exec_gen;if(g_wine_test&&g_wine_exec_gen==4&&g_lx_ser){const char* m="[G5-MMAP-RET r=";while(*m)g_lx_ser(*m++);lxhex((uint64_t)r);g_lx_ser(']');}} if(!(a3&0x10ull)&&r>0&&(uint64_t)r<(uint64_t)-4096)lx_mt_add((uint64_t)r,((a1+4095)&~4095ull)); return r; }
        case 11: { if(g_lx_api&&g_lx_api->sys_munmap&&lx_mt_del(a0,((a1+4095)&~4095ull)))g_lx_api->sys_munmap((void*)(uintptr_t)a0,((a1+4095)&~4095ull)); return 0; }
        case 24: { g_lx_cow2_live?((g_lx_cur_idx<0)?(void)lx_run_one():lx_park()):(void)0; return 0; }
        case 436: { if(g_lx_api&&g_lx_api->sys_close){ uint64_t hi=(a1>4096)?4096:a1; for(uint64_t f=(a0<3)?3:a0;f<=hi;f++)g_lx_api->sys_close((int)f); } return 0; }
        case 158: if(a0==0x1002ull){ g_lx_fsbase=a1; g_lx_setfs=1; { extern int g_wine_test; static int fsc=0; if(g_wine_test&&fsc++<20&&g_lx_ser){ const char* m="\n[ARCH-SET-FS a1="; while(*m)g_lx_ser(*m++); lxhex(a1); if(a1>=0x80000000ull&&a1<0xC0000000ull){ const char* w=" IN-PDPT2-RESERVE"; while(*w)g_lx_ser(*w++); } g_lx_ser(']'); } } } return 0;
        case 218: return 1;
        case 273: return 0;
        case 228: { if(!g_lx_clone_cur){ static unsigned g_ctgt=0; if(((++g_ctgt)&0x1fu)==0)lx_run_one(); } /* wine64-MAIN busy-waits in a clock_gettime loop (server-readiness/timeout spin); yield to wineserver every 32nd read so it can make progress (no-op if no pend) */ if(a1){ uint64_t t=(a0==0)?lx_realtime_ns():lx_mono_ns(); uint64_t* ts=(uint64_t*)(uintptr_t)a1; ts[0]=t/1000000000ull; ts[1]=t%1000000000ull; } return 0; }
        case 96: if(a0){ uint64_t t=lx_realtime_ns(); uint64_t* tv=(uint64_t*)(uintptr_t)a0; tv[0]=t/1000000000ull; tv[1]=(t%1000000000ull)/1000ull; } return 0;
        case 201: { uint64_t s=lx_realtime_ns()/1000000000ull; if(a0)*(uint64_t*)(uintptr_t)a0=s; return (int64_t)s; }
        case 186: return (g_lx_clone_cur&&g_lx_cur_idx>=0)?(int64_t)g_lx_pend[g_lx_cur_idx].tid:1;
        case 324: return 0;
        case 229: { if(a1){ uint64_t* t=(uint64_t*)(uintptr_t)a1; t[0]=0; t[1]=1000000; } return 0; }
        case 25: { uint64_t oa=a0,os=a1,ns=a2; if(ns<=os&&oa)return (int64_t)oa; if(!g_lx_api||!g_lx_api->sys_mmap)return -12; void* np=g_lx_api->sys_mmap(0,ns,7,0x22); int64_t rv=(int64_t)(intptr_t)np; if(rv<0&&rv>-4096)return rv; uint8_t* d=(uint8_t*)np; const uint8_t* sp2=(const uint8_t*)(uintptr_t)oa; for(uint64_t i=0;i<os;i++)d[i]=sp2[i]; return rv; }
        case 332: { uint8_t* s=(uint8_t*)(uintptr_t)a4; const char* p=(const char*)(uintptr_t)a1; if(!s)return -14; int empty=(a2&0x1000ull)||!p||!p[0]; int64_t fz,ino=1; if(empty){ fz=(g_lx_api&&g_lx_api->sys_fsize)?g_lx_api->sys_fsize((int)a0):-1; ino=(g_lx_api&&g_lx_api->sys_finode)?g_lx_api->sys_finode((int)a0):1; } else { if(!g_lx_api||!g_lx_api->sys_open)return -2; int64_t fd=g_lx_api->sys_open(p,0,0); if(fd<0)return -2; fz=g_lx_api->sys_fsize?g_lx_api->sys_fsize((int)fd):-1; ino=g_lx_api->sys_finode?g_lx_api->sys_finode((int)fd):1; if(g_lx_api->sys_close)g_lx_api->sys_close((int)fd); } for(int i=0;i<256;i++)s[i]=0; *(uint32_t*)(void*)(s+0)=0x7ffu; *(uint32_t*)(void*)(s+4)=4096; *(uint32_t*)(void*)(s+16)=1; *(uint16_t*)(void*)(s+28)=(uint16_t)(fz==-2?0x41C0u:0x81EDu); *(uint64_t*)(void*)(s+32)=(uint64_t)(ino>0?ino:1); if(fz>=0)*(uint64_t*)(void*)(s+40)=(uint64_t)fz; return 0; }
        case 318: { uint8_t* b=(uint8_t*)(uintptr_t)a0; uint64_t s=__builtin_ia32_rdtsc()|1ull; for(uint64_t i=0;i<a1;i++){ s^=s<<13; s^=s>>7; s^=s<<17; b[i]=(uint8_t)s; } return (int64_t)a1; }
        case 102: case 104: case 107: case 108: return 0;
        case 39: case 111: case 112: case 121: case 124: return 1;
        case 110: case 109: return 0;
        case 16: { (g_lx_api&&g_lx_api->wm_set_owner)?g_lx_api->wm_set_owner((g_lx_cur_idx>=0)?(int)g_lx_pend[g_lx_cur_idx].tid:1):(void)0; if(g_lx_api&&g_lx_api->sys_fb_ioctl&&g_lx_api->sys_fb_ioctl((int)a0,a1,(void*)(uintptr_t)a2))return 0; uint64_t rq=a1; return (rq==0x5401||rq==0x5402||rq==0x5403||rq==0x5404||rq==0x5413||rq==0x540B||rq==0x540F||rq==0x5410)?-25:0; }
        case 79: if(a0){ char* b=(char*)(uintptr_t)a0; b[0]='/'; b[1]=0; } return 2;
        case 80: { extern void amni_efi_setcwd(const char*); const char* cp=(const char*)(uintptr_t)a0; if(cp&&cp[0])amni_efi_setcwd(cp); return 0; } /* chdir: track cwd so wineserver's stat(".") resolves to the chdir'd dir */
        case 81: return 0; /* fchdir: accept */
        case 88: case 266: return 0; /* symlink/symlinkat: accept (wine server-dir lock) */
        case 89: return lx_readlink((const char*)(uintptr_t)a0,(char*)(uintptr_t)a1,a2);
        case 267: return lx_readlink((const char*)(uintptr_t)a1,(char*)(uintptr_t)a2,a3);
        case 257: return (g_lx_api&&g_lx_api->sys_open)?g_lx_api->sys_open((const char*)(uintptr_t)a1,(int)a2,(int)a3):-2;
        case 2: return (g_lx_api&&g_lx_api->sys_open)?g_lx_api->sys_open((const char*)(uintptr_t)a0,(int)a1,(int)a2):-2;
        case 3: return (g_lx_api&&g_lx_api->sys_close)?g_lx_api->sys_close((int)a0):0;
        case 8: return (g_lx_api&&g_lx_api->sys_lseek)?g_lx_api->sys_lseek((int)a0,(int64_t)a1,(int)a2):0;
        case 17: { if(!(g_lx_api&&g_lx_api->sys_lseek&&g_lx_api->sys_read))return -38; int64_t cur=g_lx_api->sys_lseek((int)a0,0,1); if(cur<0)return cur; g_lx_api->sys_lseek((int)a0,(int64_t)a3,0); int64_t r=(int64_t)g_lx_api->sys_read((int)a0,(void*)(uintptr_t)a1,a2); g_lx_api->sys_lseek((int)a0,cur,0); return r; }
        case 18: { if(!(g_lx_api&&g_lx_api->sys_lseek&&g_lx_api->sys_write))return -38; int64_t cur=g_lx_api->sys_lseek((int)a0,0,1); if(cur<0)return cur; g_lx_api->sys_lseek((int)a0,(int64_t)a3,0); int64_t r=(int64_t)g_lx_api->sys_write((int)a0,(const void*)(uintptr_t)a1,a2); g_lx_api->sys_lseek((int)a0,cur,0); return r; }
        case 295: { if(!(g_lx_api&&g_lx_api->sys_lseek&&g_lx_api->sys_read&&a1))return -38; int64_t cur=g_lx_api->sys_lseek((int)a0,0,1); if(cur<0)return cur; g_lx_api->sys_lseek((int)a0,(int64_t)a3,0); const uint64_t* iov=(const uint64_t*)(uintptr_t)a1; int64_t tot=0; for(uint64_t i=0;i<a2;i++){ uint64_t base=iov[2*i],len=iov[2*i+1]; if(!len)continue; int64_t r=(int64_t)g_lx_api->sys_read((int)a0,(void*)(uintptr_t)base,len); if(r<0){ tot=tot?tot:r; break; } tot+=r; if((uint64_t)r<len)break; } g_lx_api->sys_lseek((int)a0,cur,0); return tot; }
        case 20: { if(g_lx_api&&g_lx_api->sys_write&&a1){ uint64_t* iov=(uint64_t*)(uintptr_t)a1; int64_t tot=0; for(uint64_t i=0;i<a2;i++){ uint64_t base=iov[2*i],len=iov[2*i+1]; if(len) tot+=(int64_t)g_lx_api->sys_write((int)a0,(const void*)(uintptr_t)base,len); } return tot; } return 0; }
        case 19: { if(g_lx_api&&g_lx_api->sys_read&&a1){ uint64_t* iov=(uint64_t*)(uintptr_t)a1; int64_t tot=0; for(uint64_t i=0;i<a2;i++){ uint64_t base=iov[2*i],len=iov[2*i+1]; if(!len)continue; int64_t r=(int64_t)g_lx_api->sys_read((int)a0,(void*)(uintptr_t)base,len); if(r<=0)break; tot+=r; if((uint64_t)r<len)break; } return tot; } return 0; }
        case 5: { if(a1){ uint8_t* s=(uint8_t*)(uintptr_t)a1; for(int i=0;i<144;i++)s[i]=0; int stdio=((int)a0>=0&&(int)a0<=2); int64_t fz=(g_lx_api&&g_lx_api->sys_fsize)?g_lx_api->sys_fsize((int)a0):-1; uint32_t md=stdio?0x81EDu:(fz==-2?0x41C0u:(fz>=0?0x81EDu:0x2000u)); *(uint32_t*)(void*)(s+24)=md; if(fz>=0)*(int64_t*)(void*)(s+48)=fz; *(uint64_t*)(void*)(s+0)=1; int64_t ino=(g_lx_api&&g_lx_api->sys_finode)?g_lx_api->sys_finode((int)a0):0; *(uint64_t*)(void*)(s+8)=(uint64_t)(ino>0?ino:(int64_t)(uint32_t)a0+0x1000); } return 0; }
        case 217: return (g_lx_api&&g_lx_api->sys_read)?(int64_t)g_lx_api->sys_read((int)a0,(void*)(uintptr_t)a1,a2):0;
        case 262: { uint8_t* s=(uint8_t*)(uintptr_t)a2; const char* p=(const char*)(uintptr_t)a1; if(!s)return -2; int empty=(a3&0x1000ull)||!p||!p[0]; { extern int amni_efi_unix_exists(const char*); if(!empty&&amni_efi_unix_exists(p)){ for(int i=0;i<144;i++)s[i]=0; *(uint32_t*)(void*)(s+24)=0xC1FFu; *(uint64_t*)(void*)(s+0)=1; *(uint64_t*)(void*)(s+8)=0x5006ull; return 0; } } int64_t fz; if(empty){ fz=(g_lx_api&&g_lx_api->sys_fsize)?g_lx_api->sys_fsize((int)a0):-1; } else { if(!g_lx_api||!g_lx_api->sys_open)return -2; int64_t fd=g_lx_api->sys_open(p,0,0); if(fd<0)return -2; fz=g_lx_api->sys_fsize?g_lx_api->sys_fsize((int)fd):-1; if(g_lx_api->sys_close)g_lx_api->sys_close((int)fd); } for(int i=0;i<144;i++)s[i]=0; uint32_t md=fz==-2?0x41C0u:(fz>=0?0x81EDu:0x2000u); *(uint32_t*)(void*)(s+24)=md; if(fz>=0)*(int64_t*)(void*)(s+48)=fz; return 0; }
        case 4: case 6: { uint8_t* s=(uint8_t*)(uintptr_t)a1; const char* p=(const char*)(uintptr_t)a0; if(!s||!p)return -2; { extern int amni_efi_unix_exists(const char*); if(amni_efi_unix_exists(p)){ for(int i=0;i<144;i++)s[i]=0; *(uint32_t*)(void*)(s+24)=0xC1FFu; *(uint64_t*)(void*)(s+0)=1; *(uint64_t*)(void*)(s+8)=0x5006ull; return 0; } } if(!g_lx_api||!g_lx_api->sys_open)return -2; int64_t fd=g_lx_api->sys_open(p,0,0); if(fd<0)return -2; int64_t fz=g_lx_api->sys_fsize?g_lx_api->sys_fsize((int)fd):-1; int64_t ino=(g_lx_api->sys_finode)?g_lx_api->sys_finode((int)fd):0; if(g_lx_api->sys_close)g_lx_api->sys_close((int)fd); for(int i=0;i<144;i++)s[i]=0; uint32_t md=fz==-2?0x41C0u:0x81EDu; *(uint32_t*)(void*)(s+24)=md; if(fz>=0)*(int64_t*)(void*)(s+48)=fz; *(uint64_t*)(void*)(s+0)=1; *(uint64_t*)(void*)(s+8)=(uint64_t)(ino>0?ino:(int64_t)1); return 0; }
        case 59: { const char* p=(const char*)(uintptr_t)a0; char** av=(char**)(uintptr_t)a1; char** ev=(char**)(uintptr_t)a2; int fs=(g_lx_cur_idx>=0&&g_lx_pend[g_lx_cur_idx].forkstyle); if(g_lx_clone_cur&&!fs)return -13; if(!p&&fs){ static char* wsa[]={(char*)"/usr/bin/wineserver",(char*)"--foreground",(char*)"-d1",0}; static char* wse[]={(char*)"WINEPREFIX=/wineprefix",(char*)"HOME=/",(char*)"WINESERVER=/usr/bin/wineserver",(char*)"WINELOADER=/usr/bin/wine64",(char*)"WINEARCH=win64",0}; p="/usr/bin/wineserver"; av=wsa; ev=wse; if(g_lx_ser){const char* m="\n[execSUB -> /usr/bin/wineserver]\n";while(*m)g_lx_ser(*m++);} } { extern int g_wine_test; if(g_wine_test&&p&&av&&av[1]){ const char* pl="/usr/bin/wine64-preloader"; int eq=1; for(int i=0;;i++){ if(pl[i]!=p[i]){eq=0;break;} if(!pl[i])break; } if(1/*PRELOADER-SKIP RE-ENABLED (2026-07-01): was disabled because skipping meant the AS reservation never happened, causing wine64 to re-exec the preloader in a 170-205x loop -- but that failure predates this session's major fault-emulation fixes (per-CR3 heap isolation, SSE-store/GPR-load/CMP emulators), which make the skip viable now (VBox-verified stable across many rounds). Briefly toggled to 0 for a one-round A/B comparison (confirmed: [MODLD] not firing is independent of this gate, a pre-existing characteristic of the current tree either way) then restored to 1, its durable, kept state.*/&&eq){ p=av[1]; av=&av[1]; if(g_lx_ser){const char* m="\n[PRELOADER-SKIP -> "; while(*m)g_lx_ser(*m++); for(int i=0;p[i]&&i<40;i++)g_lx_ser(p[i]); g_lx_ser(']');g_lx_ser('\n');} } } } if(g_lx_ser&&p){ const char* m="\n[execve "; while(*m)g_lx_ser(*m++); for(int i=0;p[i]&&i<48;i++)g_lx_ser(p[i]); g_lx_ser(']'); g_lx_ser('\n'); } { extern int g_wine_test; int se=(g_lx_cur_idx>=0&&g_lx_cur_idx<LX_NTH&&g_lx_pend[g_lx_cur_idx].spawn_exec); if(g_wine_test&&g_lx_vfork_pending>0&&p&&!se){ uint64_t curcr3; __asm__ volatile("mov %%cr3,%0":"=r"(curcr3)); int fi; for(fi=0;fi<LX_NTH;fi++)if(!g_lx_pend[fi].used)break; if(fi<LX_NTH){ long gp=amni_linux_proc_alloc(1,0,g_lx_ret_rip,g_lx_guest_rsp); gp=(gp>0)?gp:(++g_lx_pidctr); g_lx_pend[fi].used=1; g_lx_pend[fi].started=0; g_lx_pend[fi].parked=0; g_lx_pend[fi].forkstyle=1; g_lx_pend[fi].spawn_exec=1; g_lx_pend[fi].fblocked=0; g_lx_pend[fi].child_stack=g_lx_guest_rsp; g_lx_pend[fi].save_rsp=g_lx_guest_rsp; g_lx_pend[fi].ret_rip=g_lx_ret_rip-2; g_lx_pend[fi].flags_reg=g_lx_flags; g_lx_pend[fi].fk_cr3=curcr3; g_lx_pend[fi].fk_progphys=0; g_lx_pend[fi].fk_a0=(uint64_t)(uintptr_t)p; g_lx_pend[fi].fk_a1=(uint64_t)(uintptr_t)av; g_lx_pend[fi].fk_a2=(uint64_t)(uintptr_t)ev; g_lx_pend[fi].fk_a3=0; g_lx_pend[fi].fk_a4=0; g_lx_pend[fi].fk_a5=0; g_lx_pend[fi].tid=gp; g_lx_pend[fi].ctid=0; g_lx_pend[fi].tls=0; g_lx_pend[fi].fk_fsbase=rdmsr(0xC0000100u); g_lx_cow2_live=1; if(g_lx_ser){const char* m="\n[VFORK-EXEC pid="; while(*m)g_lx_ser(*m++); lxhex((uint64_t)gp); m=" d="; while(*m)g_lx_ser(*m++); lxhex((uint64_t)g_lx_vfork_pending); m=" p="; while(*m)g_lx_ser(*m++); for(int i=0;p[i]&&i<40;i++)g_lx_ser(p[i]); m=" av1="; while(*m)g_lx_ser(*m++); if(av&&av[1])for(int i=0;av[1][i]&&i<48;i++)g_lx_ser(av[1][i]); m=" av2="; while(*m)g_lx_ser(*m++); if(av&&av[1]&&av[2])for(int i=0;av[2][i]&&i<48;i++)g_lx_ser(av[2][i]); g_lx_ser(']');g_lx_ser('\n');} int d=--g_lx_vfork_pending; g_lx_ret_rip=g_lx_vf_rip[d]; g_lx_guest_rsp=g_lx_vf_rsp[d]; g_lx_flags=g_lx_vf_flg[d]; return (int64_t)g_lx_vf_cpid[d]; } } } if(g_lx_execve&&p){ int r=g_lx_execve(p,av,ev); if(g_lx_ser){const char* m="[execrc=";while(*m)g_lx_ser(*m++);lxhex((uint64_t)(int64_t)r);g_lx_ser(']');} return (int64_t)r; } return -13; }
        case 269: { if(!a1)return 0; const char* p=(const char*)(uintptr_t)a1; if(g_lx_api&&g_lx_api->sys_access)return g_lx_api->sys_access(p); if(g_lx_api&&g_lx_api->sys_open){ int64_t fd=g_lx_api->sys_open(p,0,0); if(fd<0)return -2; if(g_lx_api->sys_close)g_lx_api->sys_close((int)fd); return 0; } return 0; }
        case 72: { extern int g_wine_test; if(a1==5){ if(a2){ uint8_t* fl=(uint8_t*)(uintptr_t)a2; if(g_wine_test&&g_wine_lock_held){ *(short*)(void*)(fl+0)=1; *(int*)(void*)(fl+24)=2; } else { *(short*)(void*)(fl+0)=2; *(int*)(void*)(fl+24)=0; } } return 0; } if((a1==6||a1==7)&&g_wine_test&&a2){ uint8_t* fl=(uint8_t*)(uintptr_t)a2; short lt=*(short*)(void*)(fl+0); if(lt==1){ if(g_wine_lock_held){ if(g_lx_ser){const char* m="[WINELOCK busy]";while(*m)g_lx_ser(*m++);} return -11; } g_wine_lock_held=1; if(g_lx_ser){const char* m="[WINELOCK held]";while(*m)g_lx_ser(*m++);} return 0; } return 0; } return (g_lx_api&&g_lx_api->sys_fcntl)?g_lx_api->sys_fcntl((int)a0,(int)a1,(int)a2):0; } /* F_GETLK reports HELD once a wineserver took the F_SETLK(F_WRLCK) lock -> wine connects instead of start_server */
        case 35: { if(a0){ uint64_t* ts=(uint64_t*)(uintptr_t)a0; uint64_t ns=ts[0]*1000000000ull+ts[1]; if(ns>10000000000ull)ns=10000000000ull; uint64_t end=lx_mono_ns()+ns; while(lx_mono_ns()<end){ if(g_lx_clone_cur)lx_park(); else lx_run_one(); } } if(a1){ uint64_t* r=(uint64_t*)(uintptr_t)a1; r[0]=0; r[1]=0; } return 0; }
        case 230: { if(a2){ uint64_t* ts=(uint64_t*)(uintptr_t)a2; uint64_t v=ts[0]*1000000000ull+ts[1]; int abs=(int)(a1&1); uint64_t now=((int)a0==0)?lx_realtime_ns():lx_mono_ns(); uint64_t end=abs?v:(now+v); uint64_t cap=now+10000000000ull; if(end>cap)end=cap; while((((int)a0==0)?lx_realtime_ns():lx_mono_ns())<end){ if(g_lx_clone_cur)lx_park(); else lx_run_one(); } } if(a3){ uint64_t* r=(uint64_t*)(uintptr_t)a3; r[0]=0; r[1]=0; } return 0; }
        case 13: { if(g_lx_systrace==1&&g_lx_ser){ g_lx_ser('S'); lxtr(a0); lxtr(a1?*(uint64_t*)(uintptr_t)a1:0); } if(a2){ uint8_t* o=(uint8_t*)(uintptr_t)a2; uint64_t msk=(a3&&a3<=128)?a3:8; uint64_t n=24+msk; for(uint64_t i=0;i<n;i++)o[i]=0; } return 0; }
        case 14: case 131: return 0;
        case 200: case 234: { uint64_t sig=(nr==234)?a2:a1; uint64_t tgt=(nr==234)?a1:a0; uint64_t self=(g_lx_cur_idx>=0&&g_lx_cur_idx<LX_NTH)?(uint64_t)g_lx_pend[g_lx_cur_idx].tid:1; if(g_lx_systrace==1&&g_lx_ser){ g_lx_ser('K'); lxtr(a0); lxtr(sig); } if((sig==2||sig==6||sig==9||sig==11||sig==15)&&tgt==self){ g_lx_exited=1; g_lx_code=128+(int)sig; } return 0; } /* only a SELF-targeted fatal signal exits: a tkill/tgkill to ANOTHER thread (e.g. wineserver signalling a worker) must NOT kill the caller -- that was freeing the live wineserver's pend mid-serve and stalling the 2nd connection */
        case 125: { if(a1){ uint32_t* d=(uint32_t*)(uintptr_t)a1; for(int i=0;i<6;i++)d[i]=0; } return 0; }
        case 10: return 0;
        case 27: { uint64_t len=a1; uint8_t* vec=(uint8_t*)(uintptr_t)a2; if(vec&&len){ uint64_t np=(len+4095)/4096; for(uint64_t i=0;i<np;i++)vec[i]=1; } return 0; }
        case 28: { if((a2==4||a2==8)&&a0&&a1)__builtin_memset((void*)(uintptr_t)a0,0,a1); return 0; }
        case 204: { if(a1<8)return -22; uint8_t* m=(uint8_t*)(uintptr_t)a2; if(m){ for(int i=0;i<8;i++)m[i]=0; m[0]=1; } return 8; }
        case 203: return 0;
        case 309: { if(a0)*(uint32_t*)(uintptr_t)a0=0; if(a1)*(uint32_t*)(uintptr_t)a1=0; return 0; }
        case 290: return (g_lx_api&&g_lx_api->sys_eventfd)?g_lx_api->sys_eventfd(a0):-38;
        case 293: case 22: return (g_lx_api&&g_lx_api->sys_pipe)?g_lx_api->sys_pipe((int*)(uintptr_t)a0):-38;
        case 32: return (g_lx_api&&g_lx_api->sys_dup)?g_lx_api->sys_dup((int)a0):-38;
        case 33: case 292: return (g_lx_api&&g_lx_api->sys_dup2)?g_lx_api->sys_dup2((int)a0,(int)a1):-38;
        case 291: case 213: return (g_lx_api&&g_lx_api->sys_epoll)?g_lx_api->sys_epoll():-38;
        case 233: { uint32_t ev=0; uint64_t dt=0; if(a3){ const uint8_t* e=(const uint8_t*)(uintptr_t)a3; ev=*(const uint32_t*)(const void*)e; for(int b=0;b<8;b++)dt|=((uint64_t)e[4+b])<<(b*8); } return (g_lx_api&&g_lx_api->sys_epoll_ctl)?g_lx_api->sys_epoll_ctl((int)a0,(int)a1,(int)a2,ev,dt):0; }
        case 232: case 281: { if(!g_lx_api||!g_lx_api->sys_epoll_wait)return 0; if(!g_lx_clone_cur){ int hasc=0; for(int ci=0;ci<LX_NTH;ci++)if(g_lx_pend[ci].used){hasc=1;break;} if(!hasc)return g_lx_api->sys_epoll_wait((int)a0,(void*)(uintptr_t)a1,(int)a2,(int)a3); int to=(int)a3,it=0; for(;;){ int64_t n=g_lx_api->sys_epoll_wait((int)a0,(void*)(uintptr_t)a1,(int)a2,0); if(n!=0)return n; amni_linux_pump_threads(); if(to==0)return 0; if(to>0&&++it>(to>>1)+1)return 0; } } { int to=(int)a3,iter=0; for(;;){ int64_t n=g_lx_api->sys_epoll_wait((int)a0,(void*)(uintptr_t)a1,(int)a2,0); if(n!=0)return n; lx_park(); if(to==0)return 0; if(to>0&&++iter>(to>>1)+1)return 0; } } }
        case 7: { if(!g_lx_api||!g_lx_api->sys_poll)return -38; int to=(int)a2; if(!g_lx_clone_cur)return g_lx_api->sys_poll((void*)(uintptr_t)a0,a1,to); { int iter=0; for(;;){ int64_t n=g_lx_api->sys_poll((void*)(uintptr_t)a0,a1,0); if(n!=0)return n; lx_park(); if(to==0)return 0; if(to>0&&++iter>(to>>1)+1)return 0; } } }
        case 271: { if(!g_lx_api||!g_lx_api->sys_poll)return -38; int to=-1; if(a2){ uint64_t* ts=(uint64_t*)(uintptr_t)a2; to=(int)(ts[0]*1000ull+ts[1]/1000000ull); } if(!g_lx_clone_cur)return g_lx_api->sys_poll((void*)(uintptr_t)a0,a1,to); { int iter=0; for(;;){ int64_t n=g_lx_api->sys_poll((void*)(uintptr_t)a0,a1,0); if(n!=0)return n; lx_park(); if(to==0)return 0; if(to>0&&++iter>(to>>1)+1)return 0; } } }
        case 23: case 270: { if(!g_lx_api||!g_lx_api->sys_poll)return -38; int nfds=(int)a0; if(nfds<0)nfds=0; if(nfds>256)nfds=256; uint8_t* rfd=(uint8_t*)(uintptr_t)a1,*wfd=(uint8_t*)(uintptr_t)a2,*efd=(uint8_t*)(uintptr_t)a3; int to=-1; if(a4){ uint64_t* t=(uint64_t*)(uintptr_t)a4; to=(int)(t[0]*1000ull+((nr==23)?(t[1]/1000ull):(t[1]/1000000ull))); } struct __attribute__((packed)) pf_t{ int fd; short ev; short re; } pf[64]; int npf=0; for(int fd=0;fd<nfds&&npf<64;fd++){ short ev=0; if(rfd&&(rfd[fd>>3]&(1<<(fd&7))))ev|=1; if(wfd&&(wfd[fd>>3]&(1<<(fd&7))))ev|=4; if(ev){ pf[npf].fd=fd; pf[npf].ev=ev; pf[npf].re=0; npf++; } } int64_t n; if(!g_lx_clone_cur||to==0)n=g_lx_api->sys_poll(pf,npf,to); else { int iter=0; for(;;){ n=g_lx_api->sys_poll(pf,npf,0); if(n!=0)break; if(to>0&&++iter>(to>>1)+1){ n=0; break; } lx_park(); } } int nb=(nfds+7)>>3; for(int i=0;i<nb;i++){ if(rfd)rfd[i]=0; if(wfd)wfd[i]=0; if(efd)efd[i]=0; } int rc=0; if(n>0)for(int i=0;i<npf;i++){ if((pf[i].re&(1|8|16))&&rfd&&(pf[i].ev&1)){ rfd[pf[i].fd>>3]|=(1<<(pf[i].fd&7)); rc++; } if((pf[i].re&(4|8))&&wfd&&(pf[i].ev&4)){ wfd[pf[i].fd>>3]|=(1<<(pf[i].fd&7)); rc++; } } return rc; }
        case 41: return (g_lx_api&&g_lx_api->sys_socket)?g_lx_api->sys_socket((int)a0,(int)a1,(int)a2):-97;
        case 53: return (g_lx_api&&g_lx_api->sys_socketpair)?g_lx_api->sys_socketpair((int)a0,(int)a1,(int)a2,(int*)(uintptr_t)a3):-38;
        case 319: return (g_lx_api&&g_lx_api->sys_memfd_create)?g_lx_api->sys_memfd_create((const char*)(uintptr_t)a0,(unsigned int)a1):-38;
        case 77: return (g_lx_api&&g_lx_api->sys_ftruncate)?g_lx_api->sys_ftruncate((int)a0,a1):-38;
        case 54: return 0;
        case 48: { extern void amni_efi_shutdown(int,int); amni_efi_shutdown((int)a0,(int)a1); return 0; }
        case 49: return (g_lx_api&&g_lx_api->sys_bind)?g_lx_api->sys_bind((int)a0,(const void*)(uintptr_t)a1,(int)a2):0;
        case 50: return (g_lx_api&&g_lx_api->sys_listen)?g_lx_api->sys_listen((int)a0,(int)a1):0;
        case 43: case 288: return (g_lx_api&&g_lx_api->sys_accept)?g_lx_api->sys_accept((int)a0):-38;
        case 55: { if(a3){ uint32_t n2=a4?*(uint32_t*)(uintptr_t)a4:4; if(n2>4)n2=4; for(uint32_t i=0;i<n2;i++)((uint8_t*)(uintptr_t)a3)[i]=0; if(a4)*(uint32_t*)(uintptr_t)a4=4; } return 0; }
        case 51: case 52: { if(a1){ uint8_t* sa=(uint8_t*)(uintptr_t)a1; for(int i=0;i<16;i++)sa[i]=0; sa[0]=2; if(a2)*(uint32_t*)(uintptr_t)a2=16; } return 0; }
        case 42: { if(!a1)return -101; const uint8_t* sa=(const uint8_t*)(uintptr_t)a1; uint16_t fam=(uint16_t)(sa[0]|(sa[1]<<8)); if(fam==1)return (g_lx_api&&g_lx_api->sys_connect_unix)?g_lx_api->sys_connect_unix((int)a0,(const char*)(uintptr_t)(a1+2)):-111; if(g_lx_api&&g_lx_api->sys_connect){ uint16_t f2,port; uint32_t ip; amni_linux_parse_sockaddr(sa,&f2,&port,&ip); if(f2!=2)return -97; return g_lx_api->sys_connect((int)a0,ip,port); } return -101; }
        case 44: return (g_lx_api&&g_lx_api->sys_sendto)?g_lx_api->sys_sendto((int)a0,(const void*)(uintptr_t)a1,a2,(const void*)(uintptr_t)a4):-38;
        case 45: return (g_lx_api&&g_lx_api->sys_recvfrom)?g_lx_api->sys_recvfrom((int)a0,(void*)(uintptr_t)a1,a2,(void*)(uintptr_t)a4):-38;
        case 47: { if(!a1||!g_lx_api||!g_lx_api->sys_recvfrom)return -38; uint8_t* m=(uint8_t*)(uintptr_t)a1; uint64_t iovp=*(uint64_t*)(void*)(m+16),iovn=*(uint64_t*)(void*)(m+24); if(!iovp||!iovn)return -14; uint8_t* iov=(uint8_t*)(uintptr_t)iovp; uint64_t name=*(uint64_t*)(void*)(m+0); int64_t tot=0; for(uint64_t i=0;i<iovn;i++){ uint64_t base=*(uint64_t*)(void*)(iov+16*i+0),blen=*(uint64_t*)(void*)(iov+16*i+8); if(!blen)continue; int64_t r=g_lx_api->sys_recvfrom((int)a0,(void*)(uintptr_t)base,blen,(i==0)?(void*)(uintptr_t)name:0); if(r==-11&&i==0&&tot==0){ extern int amni_efi_fd_blocking(int); if(amni_efi_fd_blocking((int)a0)){ int it=0; while(r==-11&&it++<6000){ if(g_lx_clone_cur)lx_park(); else amni_linux_pump_threads(); r=g_lx_api->sys_recvfrom((int)a0,(void*)(uintptr_t)base,blen,(void*)(uintptr_t)name); } } } if(r<0){ if(tot>0)break; (m)?(*(int32_t*)(void*)(m+48)=0,0):0; return r; } tot+=r; if((uint64_t)r<blen)break; } (name)?(*(uint32_t*)(void*)(m+8)=16,0):0; { uint64_t cmsg=*(uint64_t*)(void*)(m+32),cmsgcap=*(uint64_t*)(void*)(m+40); if(cmsg&&cmsgcap>=20&&tot>0){ extern int amni_efi_scm_recv(int,int*,int); int fds[4]; int nfd=amni_efi_scm_recv((int)a0,fds,4); if(nfd>0){ uint8_t* c=(uint8_t*)(uintptr_t)cmsg; uint64_t clen=16+(uint64_t)4*nfd; *(uint64_t*)(void*)(c+0)=clen; *(int*)(void*)(c+8)=1; *(int*)(void*)(c+12)=1; for(int k=0;k<nfd;k++)*(int*)(void*)(c+16+4*k)=fds[k]; *(uint64_t*)(void*)(m+40)=((clen+7)&~7ull); } else *(uint64_t*)(void*)(m+40)=0; } else if(cmsg) *(uint64_t*)(void*)(m+40)=0; } *(int32_t*)(void*)(m+48)=0; return tot; }
        case 46: { if(!a1||!g_lx_api||!g_lx_api->sys_sendto)return -38; uint8_t* m=(uint8_t*)(uintptr_t)a1; uint64_t iovp=*(uint64_t*)(void*)(m+16),iovn=*(uint64_t*)(void*)(m+24); if(!iovp||!iovn)return -14; uint8_t* iov=(uint8_t*)(uintptr_t)iovp; uint64_t name=*(uint64_t*)(void*)(m+0); int64_t tot=0; for(uint64_t i=0;i<iovn;i++){ uint64_t base=*(uint64_t*)(void*)(iov+16*i+0),blen=*(uint64_t*)(void*)(iov+16*i+8); if(!blen)continue; int64_t r=g_lx_api->sys_sendto((int)a0,(const void*)(uintptr_t)base,blen,(i==0)?(const void*)(uintptr_t)name:0); if(r<0){ if(tot>0)break; return r; } tot+=r; if((uint64_t)r<blen)break; } { uint64_t cmsg=*(uint64_t*)(void*)(m+32),cmsglen=*(uint64_t*)(void*)(m+40); if(cmsg&&cmsglen>=20){ extern void amni_efi_scm_send(int,const int*,int); uint8_t* c=(uint8_t*)(uintptr_t)cmsg; uint64_t clen=*(uint64_t*)(void*)(c+0); int lvl=*(int*)(void*)(c+8),typ=*(int*)(void*)(c+12); if(lvl==1&&typ==1&&clen>=20){ int nfd=(int)((clen-16)/4); if(nfd>4)nfd=4; int fds[4]; for(int k=0;k<nfd;k++)fds[k]=*(int*)(void*)(c+16+4*k); amni_efi_scm_send((int)a0,fds,nfd); } } } return tot; }
        case 283: return (g_lx_api&&g_lx_api->sys_timerfd_create)?g_lx_api->sys_timerfd_create((int)a0,(int)a1):-38;
        case 286: return (g_lx_api&&g_lx_api->sys_timerfd_settime)?g_lx_api->sys_timerfd_settime((int)a0,(int)a1,(const void*)(uintptr_t)a2,(void*)(uintptr_t)a3):-38;
        case 289: return ((int64_t)a0>=0)?(int64_t)a0:((g_lx_api&&g_lx_api->sys_eventfd)?g_lx_api->sys_eventfd(0):-38);
        case 157: return 0;
        case 63: { if(a0){ char* u=(char*)(uintptr_t)a0; for(int i=0;i<390;i++)u[i]=0; static const char f[6][16]={"Linux","amni-core","5.15.0-amni","#1 Amni-Core","x86_64","(none)"}; for(int k=0;k<6;k++){ char* d=u+k*65; for(int j=0;j<15&&f[k][j];j++)d[j]=f[k][j]; } } return 0; }
        case 202: return lx_futex(a0,a1,a2,a3);
        case 99: { if(a0){ uint8_t* s=(uint8_t*)(uintptr_t)a0; for(int i=0;i<112;i++)s[i]=0; } return 0; }
        case 97: case 302: { uint64_t res=(nr==302)?a1:a0, out=(nr==302)?a3:a1; if(out){ uint64_t* rl=(uint64_t*)(uintptr_t)out; if(res==9){ rl[0]=0x100000000ull; rl[1]=0x100000000ull; } else { rl[0]=8ull*1024*1024; rl[1]=~0ull; } } return 0; }
        case 95: return 0x12; /* umask: return a plausible previous mask (022); we don't enforce it */
        case 137: case 138: { if(a1){ uint8_t* b=(uint8_t*)(uintptr_t)a1; for(int i=0;i<120;i++)b[i]=0; uint64_t* f=(uint64_t*)(void*)b; f[0]=0x01021994ull; f[1]=4096; f[2]=1ull<<20; f[3]=1ull<<19; f[4]=1ull<<19; f[5]=1ull<<16; f[6]=1ull<<15; f[8]=255; f[9]=4096; } return 0; } /* statfs(137)/fstatfs(138): fake a tmpfs-like fs so wineboot's prefix probe succeeds (was ENOSYS) */
        default: if(g_lx_enosys_n<24){int dup=0;for(int i=0;i<g_lx_enosys_n;i++)if(g_lx_enosys[i]==(int)nr){dup=1;break;}if(!dup)g_lx_enosys[g_lx_enosys_n++]=(int)nr;} return -38;
    }
}
void amni_linux_parse_sockaddr(const uint8_t* sa, uint16_t* family, uint16_t* port, uint32_t* ip){
    *family=(uint16_t)(sa[0]|(sa[1]<<8));
    *port=(uint16_t)((sa[2]<<8)|sa[3]);
    *ip=((uint32_t)sa[4]<<24)|((uint32_t)sa[5]<<16)|((uint32_t)sa[6]<<8)|(uint32_t)sa[7];
}
void amni_linux_auxv_from_elf(const uint8_t* elf, uint64_t load_base, uint64_t entry, amni_linux_auxv_t* out){
    out->phdr=load_base+*(const uint64_t*)(const void*)(elf+0x20);
    out->phent=*(const uint16_t*)(const void*)(elf+0x36);
    out->phnum=*(const uint16_t*)(const void*)(elf+0x38);
    out->entry=entry;
    out->at_base=0;
}
int amni_linux_build_stack(uint64_t* sp, int argc, const uint64_t* argv, int envc, const uint64_t* envp, const amni_linux_auxv_t* aux, const uint8_t* rnd){
    int i=0; sp[i++]=(uint64_t)argc;
    for(int k=0;k<argc;k++)sp[i++]=argv[k];
    sp[i++]=0;
    for(int k=0;k<envc;k++)sp[i++]=envp[k];
    sp[i++]=0;
    sp[i++]=3; sp[i++]=aux->phdr;
    sp[i++]=4; sp[i++]=aux->phent;
    sp[i++]=5; sp[i++]=aux->phnum;
    sp[i++]=6; sp[i++]=4096;
    sp[i++]=9; sp[i++]=aux->entry;
    sp[i++]=25; sp[i++]=(uint64_t)(uintptr_t)rnd;
    sp[i++]=31; sp[i++]=argc>0?argv[0]:0;
    if(aux->at_base){ sp[i++]=7; sp[i++]=aux->at_base; }
    sp[i++]=0; sp[i++]=0;
    return i;
}
void amni_linux_spawn_bg(void);
void amni_linux_syscall0(void){
    { extern volatile int g_preempt_safe; g_preempt_safe=0; } /* in-kernel: NOT preempt-safe (covers dispatch + lx_run_one/lx_park/fork CR3-switches). Re-armed to 1 at the normal return below, so only USER code is preemptible. */
    { extern int g_wine_test; extern int g_wine_spawnbg; static int g_sp_once=0; if(g_wine_spawnbg&&!g_sp_once&&g_wine_test&&!g_lx_clone_cur){ g_sp_once=1; amni_linux_spawn_bg(); } }
    if(g_lx_nr==56){ amni_linux_clone_record(); return; }
    if(g_lx_nr==435){ /* clone3(struct clone_args*,size): glibc 2.34+ pthread_create. Translate the struct into register-style clone(56) args, then reuse clone_record. clone_args: [0]flags [2]child_tid [3]parent_tid [5]stack(low) [6]stack_size [7]tls; child_stack = stack+stack_size. */
        g_lx_c3func=g_lx_a2; g_lx_c3arg=g_lx_a4; g_lx_c3pending=1; /* glibc __clone3 child: func in RDX(a2), arg in R8(a4) -- capture BEFORE remap */
        uint64_t* ca=(uint64_t*)(uintptr_t)g_lx_a0;
        if(ca){ uint64_t fl=ca[0],ct=ca[2],pt=ca[3],st=ca[5],ss=ca[6],tl=ca[7]; g_lx_a0=fl; g_lx_a1=st?(st+ss):0; g_lx_a2=pt; g_lx_a3=ct; g_lx_a4=tl; g_lx_a5=0;
            { extern int g_gui_test,g_wine_test; if((g_gui_test||g_wine_test)&&g_lx_ser){ const char* m="\n[CLONE3 fl="; while(*m)g_lx_ser(*m++); lxhex(g_lx_a0); m=" cs="; while(*m)g_lx_ser(*m++); lxhex(g_lx_a1); m=" tls="; while(*m)g_lx_ser(*m++); lxhex(g_lx_a4); g_lx_ser(']'); } } }
        amni_linux_clone_record(); return; }
    int64_t r=amni_linux_dispatch(g_lx_nr,g_lx_a0,g_lx_a1,g_lx_a2,g_lx_a3,g_lx_a4,g_lx_a5);
    g_lx_result=(uint64_t)r;
    if(g_lx_setfs){ wrmsr(0xC0000100u,g_lx_fsbase); g_lx_setfs=0; }
    if(g_lx_exited){
        if(g_lx_clone_cur){ if(g_lx_clone_clear&&g_lx_clone_ctid)*(int*)(uintptr_t)g_lx_clone_ctid=0; g_lx_exited=0; amni_longjmp(g_lx_clone_cur,1); }
        amni_longjmp(&g_lx_jmp,g_lx_code+1);
    }
    { extern volatile int g_preempt_safe; g_preempt_safe=1; } /* returning to USER code -> preemptible */
}
void amni_linux_clone_record(void){
    uint64_t flags=g_lx_a0,cs=g_lx_a1,ptid=g_lx_a2,ctid=g_lx_a3,tls=g_lx_a4,fn=g_lx_a5;
    { extern int g_wine_test,g_gui_test; if((g_wine_test||g_gui_test)&&g_lx_ser){ const char* m="\n[CLONE-DECIDE fl="; while(*m)g_lx_ser(*m++); lxhex(flags); const char* m2=" notthread="; while(*m2)g_lx_ser(*m2++); g_lx_ser((char)('0'+(!(flags&0x10000ull)&1))); const char* m3=" clone_cur="; while(*m3)g_lx_ser(*m3++); lxhex((uint64_t)(uintptr_t)g_lx_clone_cur); const char* m4=" curidx="; while(*m4)g_lx_ser(*m4++); lxhex((uint64_t)(int64_t)g_lx_cur_idx); const char* m5=" pend=["; while(*m5)g_lx_ser(*m5++); for(int pz=0;pz<LX_NTH;pz++){ int u=g_lx_pend[pz].used,fk=g_lx_pend[pz].forkstyle,pk=g_lx_pend[pz].parked; if(u){ g_lx_ser('i'); lxhex((uint64_t)pz); g_lx_ser(':'); g_lx_ser('t'); lxhex((uint64_t)g_lx_pend[pz].tid); g_lx_ser(fk?'F':'-'); g_lx_ser(pk?'P':'-'); g_lx_ser(' '); } } g_lx_ser(']'); g_lx_ser(']'); g_lx_ser('\n'); } }
    if(!(flags&0x10000ull) && !g_lx_clone_cur){ /* NOT CLONE_THREAD = fork()/vfork() (e.g. wine spawning wineserver via posix_spawn=CLONE_VM|CLONE_VFORK): real COW child process, forkstyle so it can execve */
        uint64_t cstk = cs ? cs : g_lx_guest_rsp; /* clone with a stack arg (rsi, e.g. posix_spawn/vfork) -> child runs on THAT stack; pure fork (rsi=0) -> parent's rsp (COW copy) */
        extern uint64_t amni_fork_cow_cr3(uint64_t); uint64_t fcr3=amni_fork_cow_cr3(cstk); int fi=-1;
        if(fcr3){ for(fi=0;fi<LX_NTH;fi++)if(!g_lx_pend[fi].used)break; }
        if(fcr3 && fi>=0 && fi<LX_NTH){
            long fpid=amni_linux_proc_alloc(1,fcr3,g_lx_ret_rip,cstk); fpid=(fpid>0)?fpid:(++g_lx_pidctr);
            g_lx_pend[fi].used=1; g_lx_pend[fi].started=0; g_lx_pend[fi].parked=0; g_lx_pend[fi].forkstyle=1; g_lx_pend[fi].fblocked=0; g_lx_pend[fi].spawn_exec=0; g_lx_pend[fi].child_stack=cstk; g_lx_pend[fi].save_rsp=g_lx_guest_rsp; g_lx_pend[fi].ret_rip=g_lx_ret_rip; g_lx_pend[fi].flags_reg=g_lx_flags; g_lx_pend[fi].fk_cr3=fcr3; g_lx_pend[fi].fk_progphys=0; g_lx_pend[fi].fk_a0=g_lx_a0; g_lx_pend[fi].fk_a1=g_lx_a1; g_lx_pend[fi].fk_a2=g_lx_a2; g_lx_pend[fi].fk_a3=g_lx_a3; g_lx_pend[fi].fk_a4=g_lx_a4; g_lx_pend[fi].fk_a5=g_lx_a5; g_lx_pend[fi].tid=fpid; g_lx_pend[fi].ctid=0; g_lx_pend[fi].tls=0; g_lx_pend[fi].fk_fsbase=rdmsr(0xC0000100u); { uint8_t* sv=(uint8_t*)(uintptr_t)g_lx_guest_rsp; g_lx_pend[fi].fk_rbx=*(uint64_t*)(sv-136); g_lx_pend[fi].fk_rbp=*(uint64_t*)(sv-144); g_lx_pend[fi].fk_r12=*(uint64_t*)(sv-152); g_lx_pend[fi].fk_r13=*(uint64_t*)(sv-160); g_lx_pend[fi].fk_r14=*(uint64_t*)(sv-168); g_lx_pend[fi].fk_r15=*(uint64_t*)(sv-176); } g_lx_cow2_live=1;
            { extern int g_wine_test; static int g_clean_spawned=0; if(g_wine_test && (flags&0x100ull) && !g_clean_spawned){ /* CLEAN-SPAWN: wine64's posix_spawn(wineserver) (CLONE_VM). Skip musl's __clone child trampoline (the `call r9`(=fn) path that sleds non-deterministically) -- make the child's first resume re-execute the clone syscall site as execve(NULL) so case-59 substitutes /usr/bin/wineserver directly. Triggered at the REAL spawn (not pre-spawned like the old SPAWN-BG) so it IS wine64's server + shares the request socketpair, no lock-steal, no null call. */
                g_clean_spawned=1; g_lx_pend[fi].spawn_exec=1; g_lx_pend[fi].ret_rip=g_lx_ret_rip-2; g_lx_pend[fi].fk_a0=0;
                if(g_lx_ser){ const char* m="\n[CLEAN-SPAWN wineserver pid="; while(*m)g_lx_ser(*m++); lxhex((uint64_t)fpid); g_lx_ser(']'); }
            } }
            if(g_lx_ser){ const char* m="\n[fork pid="; while(*m)g_lx_ser(*m++); lxhex((uint64_t)fpid); m=" cr3="; while(*m)g_lx_ser(*m++); lxhex(fcr3); m=" cstk="; while(*m)g_lx_ser(*m++); lxhex(cstk); m=" grsp="; while(*m)g_lx_ser(*m++); lxhex(g_lx_guest_rsp); m=" flg="; while(*m)g_lx_ser(*m++); lxhex(flags); m=" fa5(fn)="; while(*m)g_lx_ser(*m++); lxhex(g_lx_a5); m=" rip="; while(*m)g_lx_ser(*m++); lxhex(g_lx_ret_rip); g_lx_ser(']'); g_lx_ser('\n'); }
            if(g_lx_ser){ uint64_t ap=*(volatile uint64_t*)(uintptr_t)cstk; const char* m="[argp="; while(*m)g_lx_ser(*m++); lxhex(ap); if(ap>0x10000ull&&ap<0x80000000ull){ m=" ctx:"; while(*m)g_lx_ser(*m++); volatile uint64_t* c=(volatile uint64_t*)(uintptr_t)ap; for(int k=0;k<8;k++){ g_lx_ser(' '); lxhex(c[k]); } } g_lx_ser(']'); g_lx_ser('\n'); }
            { extern int g_lazy_pfdiag; g_lazy_pfdiag=0; } /* DIAG: reset so the CHILD's page faults (after fork) are logged, not hidden by the parent's load faults */
            g_lx_systrace=1; /* DIAG: trace post-fork syscalls to see where the parent blocks / if the child runs */
            g_lx_result=(uint64_t)fpid; return;
        }
        g_lx_result=(uint64_t)(int64_t)-11; return;
    }
    long tid=++g_lx_tidctr;
    if(g_lx_systrace==1&&g_lx_ser){ g_lx_ser('C'); lxtr((uint64_t)tid); }
    { extern int g_wine_test,g_gui_test; if((g_wine_test||g_gui_test)&&g_lx_ser){ const char* m="\n[CLONE-TH tid="; while(*m)g_lx_ser(*m++); lxhex((uint64_t)tid); m=" fl="; while(*m)g_lx_ser(*m++); lxhex(flags); m=" cs="; while(*m)g_lx_ser(*m++); lxhex(cs); m=" fn="; while(*m)g_lx_ser(*m++); lxhex(fn); m=" rip="; while(*m)g_lx_ser(*m++); lxhex(g_lx_ret_rip); m=" tls="; while(*m)g_lx_ser(*m++); lxhex(tls); g_lx_ser(']'); g_lx_ser('\n');
        /* round 65: read [cs] and [cs+8] RIGHT NOW, at clone-syscall time -- musl's __clone.s writes 'arg' (the TCB pointer) to [rsi-8]==[cs] just before the syscall, so this must show it if present. Compare against what's actually there when the thread later resumes (RDI=0 at fn+2's mov rdx,rdi -> [rdx+0x98] fault) to see if it's already wrong here, or gets corrupted in between. */
        { uint64_t csv0=*(volatile uint64_t*)(uintptr_t)cs, csv1=*(volatile uint64_t*)(uintptr_t)(cs+8);
          const char* mm="[CLONE-TH-ARG cs0="; while(*mm)g_lx_ser(*mm++); lxhex(csv0); const char* mm2=" cs8="; while(*mm2)g_lx_ser(*mm2++); lxhex(csv1); g_lx_ser(']'); g_lx_ser('\n'); }
    } }
    if((flags&0x01000000ull)&&ctid)*(int*)(uintptr_t)ctid=(int)tid;
    if((flags&0x00100000ull)&&ptid)*(int*)(uintptr_t)ptid=(int)tid;
    int i; for(i=0;i<LX_NTH;i++)if(!g_lx_pend[i].used)break;
    if(i==LX_NTH){ g_lx_result=(uint64_t)(int64_t)-11; return; }
    g_lx_pend[i].used=1; g_lx_pend[i].started=0; g_lx_pend[i].parked=0; g_lx_pend[i].forkstyle=0; g_lx_pend[i].fblocked=0; g_lx_pend[i].child_stack=cs; g_lx_pend[i].fn=fn; g_lx_pend[i].tls=tls;
    g_lx_pend[i].fk_a0=g_lx_c3pending?g_lx_c3func:0; g_lx_pend[i].fk_a1=g_lx_c3pending?g_lx_c3arg:0; g_lx_c3pending=0; /* clone3 thread: fk_a0=func->RDX, fk_a1=arg->R8 at resume (0 for clone(56), where glibc uses the stack) */
    g_lx_pend[i].ctid=(flags&0x00200000ull)?ctid:0; g_lx_pend[i].ret_rip=g_lx_ret_rip; g_lx_pend[i].flags_reg=g_lx_flags; g_lx_pend[i].tid=tid;
    g_lx_result=(uint64_t)tid;
}
__attribute__((force_align_arg_pointer)) static int lx_run_one(void){ /* force 16-align: the forkstyle park resume (amni_longjmp_cr3 -> myjmp) must land 16-aligned for the MS-ABI xmm6 movaps in this frame's epilogue */
    int i=-1;
    for(int k=0;k<LX_NTH;k++){ int j=(g_lx_rr+1+k)%LX_NTH; if(g_lx_pend[j].used&&!g_lx_pend[j].fblocked&&(g_lx_pend[j].parked||!g_lx_pend[j].started)){ i=j; break; } }
    if(i<0)return 0;
    g_lx_rr=i;
    if(g_lx_systrace==1&&g_lx_ser){ g_lx_ser('q'); lxtr((uint64_t)i); g_lx_ser(g_lx_pend[i].parked?'r':'f'); }
    uint64_t parent_fs=rdmsr(0xC0000100u);
    volatile uint64_t p_rsp=g_lx_guest_rsp,p_rip=g_lx_ret_rip,p_flags=g_lx_flags; volatile int idx=i;
    volatile uint64_t p_a0=g_lx_a0,p_a1=g_lx_a1,p_a2=g_lx_a2,p_a3=g_lx_a3,p_a4=g_lx_a4,p_a5=g_lx_a5,p_nr=g_lx_nr;
    amni_jmpbuf_t myjmp; amni_jmpbuf_t* prev=g_lx_clone_cur; uint64_t pc=g_lx_clone_ctid; int pcl=g_lx_clone_clear; int pcur=g_lx_cur_idx;
    int jv=amni_setjmp(&myjmp);
    if(jv==0){
        g_lx_clone_cur=&myjmp; g_lx_clone_ctid=g_lx_pend[idx].ctid; g_lx_clone_clear=g_lx_pend[idx].ctid?1:0; g_lx_cur_idx=idx;
        if(g_lx_pend[idx].forkstyle){
            __asm__ volatile("mov %%cr3,%0":"=r"(g_lx_cow2_pcr3));
            if(g_lx_pend[idx].parked){ g_lx_pend[idx].parked=0; wrmsr(0xC0000100u,g_lx_pend[idx].fs); amni_longjmp_cr3(&g_lx_pend[idx].ctx,1,g_lx_pend[idx].fk_cr3); } /* round 172: this forkstyle park-resume branch was missing the SAME wrmsr the non-forkstyle park-resume (line ~350) already has -- lx_park() (line ~394) saves the CORRECT fs-base into .fs for BOTH branches when a thread parks (e.g. a futex wait), but only the non-forkstyle resume ever restored it. A forkstyle thread (real fork/execve target, e.g. wineserver itself) that parks and later resumes inherited whatever fs-base was active at RESUME time instead of its own saved value -- the precise remaining gap in round 171's own fix (which only covered the FRESH forkstyle-resume path, fk_fsbase, not this already-started/parked one). Root-caused via dumpvmcore+capstone at the crash site: `mov rbp,qword ptr fs:[0]` faulting with cr2=0 -- a real TLS self-pointer read with a zeroed fs-base MSR, not a memory-content bug. */
            g_lx_pend[idx].started=1;
            g_lx_fk_cr3v=g_lx_pend[idx].fk_cr3; g_lx_fk_rip=g_lx_pend[idx].ret_rip; g_lx_fk_fl=g_lx_pend[idx].flags_reg; g_lx_fk_rsp=g_lx_pend[idx].child_stack; g_lx_fk_save=g_lx_pend[idx].save_rsp?g_lx_pend[idx].save_rsp:g_lx_pend[idx].child_stack;
            g_lx_fk_a0=g_lx_pend[idx].fk_a0; g_lx_fk_a1=g_lx_pend[idx].fk_a1; g_lx_fk_a2=g_lx_pend[idx].fk_a2; g_lx_fk_a3=g_lx_pend[idx].fk_a3; g_lx_fk_a4=g_lx_pend[idx].fk_a4; g_lx_fk_a5=g_lx_pend[idx].fk_a5; g_lx_fk_rax=g_lx_pend[idx].spawn_exec?59ull:0ull;
            g_lx_fk_rbx=g_lx_pend[idx].fk_rbx; g_lx_fk_rbp=g_lx_pend[idx].fk_rbp; g_lx_fk_r12=g_lx_pend[idx].fk_r12; g_lx_fk_r13=g_lx_pend[idx].fk_r13; g_lx_fk_r14=g_lx_pend[idx].fk_r14; g_lx_fk_r15=g_lx_pend[idx].fk_r15;
            wrmsr(0xC0000100u,g_lx_pend[idx].fk_fsbase); /* round 171: apply this thread's own FS-base BEFORE resuming it -- the fix for the intermittent post-v3.640.0 race (rounds 166-170). Previously this branch never touched the MSR at all, so a resumed forkstyle thread silently inherited whichever thread's own FS-base happened to be active last. */
            { extern int g_wine_test; if(g_wine_test&&g_lx_ser){ const char* m="[fkres idx="; while(*m)g_lx_ser(*m++); lxhex((uint64_t)idx); m=" r9fn="; while(*m)g_lx_ser(*m++); lxhex(g_lx_fk_a5); m=" rip="; while(*m)g_lx_ser(*m++); lxhex(g_lx_fk_rip); m=" rax="; while(*m)g_lx_ser(*m++); lxhex(g_lx_fk_rax); const char* se=" spawn_exec="; while(*se)g_lx_ser(*se++); g_lx_ser((char)('0'+(g_lx_pend[idx].spawn_exec?1:0))); const char* tid2=" tid="; while(*tid2)g_lx_ser(*tid2++); lxhex((uint64_t)g_lx_pend[idx].tid); g_lx_ser(']'); } }
            __asm__ volatile("movq g_lx_fk_cr3v(%%rip),%%rax\n\t movq %%rax,%%cr3\n\t movq g_lx_fk_rsp(%%rip),%%rsp\n\t movq (%%rsp),%%rax\n\t movq %%rax,g_lx_debug_resume_arg(%%rip)\n\t movq g_lx_fk_fl(%%rip),%%r11\n\t pushq %%r11\n\t popfq\n\t movq g_lx_fk_a0(%%rip),%%rdi\n\t movq g_lx_fk_a1(%%rip),%%rsi\n\t movq g_lx_fk_a2(%%rip),%%rdx\n\t movq g_lx_fk_a3(%%rip),%%r10\n\t movq g_lx_fk_a4(%%rip),%%r8\n\t movq g_lx_fk_a5(%%rip),%%r9\n\t movq g_lx_fk_rbx(%%rip),%%rbx\n\t movq g_lx_fk_rbp(%%rip),%%rbp\n\t movq g_lx_fk_r12(%%rip),%%r12\n\t movq g_lx_fk_r13(%%rip),%%r13\n\t movq g_lx_fk_r14(%%rip),%%r14\n\t movq g_lx_fk_r15(%%rip),%%r15\n\t movq g_lx_fk_rax(%%rip),%%rax\n\t jmpq *g_lx_fk_rip(%%rip)":::"memory"); /* rbx/rbp/r12-r15 now come from the PERSISTENT g_lx_pend[] copy (captured at fork-creation time), not a stack-relative read via g_lx_fk_save -- that transient slot (guest_rsp-136..-176 at fork time) could be silently clobbered by ANY syscall entry that reuses nearby guest-stack memory before this fork gets scheduled to resume. See the fork-creation sites for the capture + the comment there. */ /* round 162: the "movq (%rsp),%rax / movq %rax,g_lx_debug_resume_arg" pair reads *cstk RIGHT AFTER the cr3 switch (i.e. via the CHILD's own page tables, not the caller's) -- round 161's own precise next step, corrected: an earlier same-round attempt at this diagnostic read *rsp BEFORE the cr3 switch, which is a real methodology bug (same VA, wrong address space -- the caller's own mapping, not the child's newly-uncow'd one). Printed after the longjmp returns below, since this jmpq never returns to C code directly. */
            __builtin_unreachable();
        }
        if(g_lx_pend[idx].parked){ g_lx_pend[idx].parked=0; wrmsr(0xC0000100u,g_lx_pend[idx].fs); amni_longjmp(&g_lx_pend[idx].ctx,1); }
        g_lx_pend[idx].started=1;
        if(g_lx_pend[idx].tls)wrmsr(0xC0000100u,g_lx_pend[idx].tls);
        uint64_t cs=g_lx_pend[idx].child_stack,rip=g_lx_pend[idx].ret_rip,fl=g_lx_pend[idx].flags_reg,f9=g_lx_pend[idx].fn,fnc=g_lx_pend[idx].fk_a0,arg=g_lx_pend[idx].fk_a1;
        __asm__ volatile("movq %3,%%r9\n\t movq %4,%%rdx\n\t movq %5,%%r8\n\t movq %2,%%r11\n\t pushq %%r11\n\t popfq\n\t movq %0,%%rsp\n\t xorq %%rax,%%rax\n\t xorq %%rbp,%%rbp\n\t jmpq *%1"::"r"(cs),"r"(rip),"r"(fl),"r"(f9),"r"(fnc),"r"(arg):"rdx","r8","memory","cc");
        __builtin_unreachable();
    }
    g_lx_clone_cur=prev; g_lx_clone_ctid=pc; g_lx_clone_clear=pcl; g_lx_cur_idx=pcur;
    { extern int g_wine_test; if(g_wine_test&&g_lx_ser&&jv==1&&g_lx_pend[idx].forkstyle&&!g_lx_pend[idx].spawn_exec){ const char* m="[RESUME-ARG-POST idx="; while(*m)g_lx_ser(*m++); lxhex((uint64_t)idx); m=" *cstk-at-resume="; while(*m)g_lx_ser(*m++); lxhex(g_lx_debug_resume_arg); g_lx_ser(']'); } }
    if(jv==1)g_lx_pend[idx].used=0;
    g_lx_guest_rsp=p_rsp; g_lx_ret_rip=p_rip; g_lx_flags=p_flags;
    g_lx_a0=p_a0; g_lx_a1=p_a1; g_lx_a2=p_a2; g_lx_a3=p_a3; g_lx_a4=p_a4; g_lx_a5=p_a5; g_lx_nr=p_nr;
    wrmsr(0xC0000100u,parent_fs);
    return 1;
}
int amni_linux_futex_wait(void){
    if(!lx_run_one())return 0;
    g_lx_result=0; return 1;
}
static int g_ws_spawned=0;
void amni_linux_spawn_bg(void){
    if(g_ws_spawned||g_lx_clone_cur||!g_lx_execve)return;
    extern uint64_t amni_fork_cow_cr3(uint64_t);
    uint64_t syscall_site=g_lx_ret_rip-2;
    uint64_t cstk=g_lx_guest_rsp-0x1000;
    uint64_t fcr3=amni_fork_cow_cr3(cstk);
    if(!fcr3)return;
    int fi=-1; for(fi=0;fi<LX_NTH;fi++)if(!g_lx_pend[fi].used)break;
    if(fi<0||fi>=LX_NTH)return;
    g_ws_spawned=1;
    long fpid=++g_lx_pidctr;
    g_lx_pend[fi].used=1; g_lx_pend[fi].started=0; g_lx_pend[fi].parked=0; g_lx_pend[fi].forkstyle=1; g_lx_pend[fi].spawn_exec=1; g_lx_pend[fi].fblocked=0; g_lx_pend[fi].child_stack=cstk; g_lx_pend[fi].save_rsp=g_lx_guest_rsp; g_lx_pend[fi].ret_rip=syscall_site; g_lx_pend[fi].flags_reg=g_lx_flags; g_lx_pend[fi].fk_cr3=fcr3; g_lx_pend[fi].fk_progphys=0; g_lx_pend[fi].fk_a0=0; g_lx_pend[fi].fk_a1=0; g_lx_pend[fi].fk_a2=0; g_lx_pend[fi].fk_a3=0; g_lx_pend[fi].fk_a4=0; g_lx_pend[fi].fk_a5=0; g_lx_pend[fi].tid=fpid; g_lx_pend[fi].ctid=0; g_lx_pend[fi].tls=0; g_lx_pend[fi].fk_fsbase=rdmsr(0xC0000100u); g_lx_cow2_live=1;
    if(g_lx_ser){const char* m="\n[SPAWN-BG wineserver pid="; while(*m)g_lx_ser(*m++); lxhex((uint64_t)fpid); m=" site="; while(*m)g_lx_ser(*m++); lxhex(syscall_site); g_lx_ser(']'); g_lx_ser('\n');}
    for(int p=0;p<48;p++)lx_run_one();
}
static int64_t lx_futex(uint64_t uaddr,uint64_t op,uint64_t val,uint64_t to){
    int bop=(int)(op&0x7full);
    if(bop==1||bop==10){ if(!uaddr)return 0; int want=(int)val,n=0; want=(want<0)?LX_NTH:want; for(int i=0;i<LX_NTH&&n<want;i++)if(g_lx_pend[i].used&&g_lx_pend[i].fblocked&&g_lx_pend[i].fuaddr==uaddr){g_lx_pend[i].fblocked=0;n++;} return n; }
    if(bop==0||bop==9){ if(!uaddr)return -22; if(*(volatile int*)(uintptr_t)uaddr!=(int)val)return -11; if(g_lx_clone_cur&&g_lx_cur_idx>=0){ int idx=g_lx_cur_idx; if(to){ lx_park(); return 0; } g_lx_pend[idx].fblocked=1; g_lx_pend[idx].fuaddr=uaddr; lx_park(); g_lx_pend[idx].fblocked=0; return 0; } int spins=0; while(*(volatile int*)(uintptr_t)uaddr==(int)val){ if(!lx_run_one())break; if(to&&++spins>200000)break; } return 0; }
    return 0;
}
static void(*g_lx_render_pump)(void)=0; void amni_linux_set_render_pump(void(*p)(void)){g_lx_render_pump=p;}
void amni_linux_pump_threads(void){ static int once=0; if(!once&&g_lx_systrace==1&&g_lx_ser){ once=1; g_lx_ser('Q'); } lx_run_one(); if(g_lx_render_pump)g_lx_render_pump(); }
static void lx_park(void){
    int idx=g_lx_cur_idx;
    if(idx<0||!g_lx_clone_cur){ g_lx_result=0; return; }
    g_lx_pend[idx].s_rip=g_lx_ret_rip; g_lx_pend[idx].s_rsp=g_lx_guest_rsp; g_lx_pend[idx].s_flg=g_lx_flags; g_lx_pend[idx].fs=rdmsr(0xC0000100u);
    g_lx_pend[idx].s_a0=g_lx_a0; g_lx_pend[idx].s_a1=g_lx_a1; g_lx_pend[idx].s_a2=g_lx_a2; g_lx_pend[idx].s_a3=g_lx_a3; g_lx_pend[idx].s_a4=g_lx_a4; g_lx_pend[idx].s_a5=g_lx_a5; g_lx_pend[idx].s_nr=g_lx_nr;
    if(g_lx_systrace==1&&g_lx_ser){ g_lx_ser('Y'); lxtr((uint64_t)idx); }
    if(amni_setjmp(&g_lx_pend[idx].ctx)==0){ g_lx_pend[idx].parked=1; g_lx_pend[idx].forkstyle?amni_longjmp_cr3(g_lx_clone_cur,2,g_lx_cow2_pcr3):amni_longjmp(g_lx_clone_cur,2); }
    g_lx_ret_rip=g_lx_pend[idx].s_rip; g_lx_guest_rsp=g_lx_pend[idx].s_rsp; g_lx_flags=g_lx_pend[idx].s_flg;
    g_lx_a0=g_lx_pend[idx].s_a0; g_lx_a1=g_lx_pend[idx].s_a1; g_lx_a2=g_lx_pend[idx].s_a2; g_lx_a3=g_lx_pend[idx].s_a3; g_lx_a4=g_lx_pend[idx].s_a4; g_lx_a5=g_lx_pend[idx].s_a5; g_lx_nr=g_lx_pend[idx].s_nr;
    if(g_lx_systrace==1&&g_lx_ser){ g_lx_ser('Z'); lxtr((uint64_t)idx); }
    g_lx_result=0;
}
uint8_t g_lx_kstacks[(LX_NTH+1)*65536] __attribute__((aligned(16)));
extern void amni_linux_syscall_entry(void);
__asm__(
".text\n"
".globl amni_linux_syscall_entry\n"
"amni_linux_syscall_entry:\n\t"
"movq %rcx, g_lx_ret_rip(%rip)\n\t movq %r11, g_lx_flags(%rip)\n\t movq %rax, g_lx_nr(%rip)\n\t"
"movq %rdi, g_lx_a0(%rip)\n\t movq %rsi, g_lx_a1(%rip)\n\t movq %rdx, g_lx_a2(%rip)\n\t"
"movq %r10, g_lx_a3(%rip)\n\t movq %r8, g_lx_a4(%rip)\n\t movq %r9, g_lx_a5(%rip)\n\t"
"movw g_lx_ss(%rip), %cx\n\t movw %cx, %ss\n\t"
"movq %rsp, g_lx_guest_rsp(%rip)\n\t"
"movq %rbx, -136(%rsp)\n\t movq %rbp, -144(%rsp)\n\t movq %r12, -152(%rsp)\n\t movq %r13, -160(%rsp)\n\t movq %r14, -168(%rsp)\n\t movq %r15, -176(%rsp)\n\t"
"movslq g_lx_cur_idx(%rip), %rax\n\t incq %rax\n\t shlq $16, %rax\n\t leaq g_lx_kstacks(%rip), %r11\n\t addq %rax, %r11\n\t addq $65536, %r11\n\t andq $-16, %r11\n\t subq $32, %r11\n\t movq %r11, %rsp\n\t call amni_linux_syscall0\n\t"
"movq g_lx_guest_rsp(%rip), %rsp\n\t"
"movq -136(%rsp), %rbx\n\t movq -144(%rsp), %rbp\n\t movq -152(%rsp), %r12\n\t movq -160(%rsp), %r13\n\t movq -168(%rsp), %r14\n\t movq -176(%rsp), %r15\n\t"
"movq g_lx_result(%rip), %rax\n\t"
"movq g_lx_a0(%rip), %rdi\n\t movq g_lx_a1(%rip), %rsi\n\t movq g_lx_a2(%rip), %rdx\n\t"
"movq g_lx_a3(%rip), %r10\n\t movq g_lx_a4(%rip), %r8\n\t movq g_lx_a5(%rip), %r9\n\t"
"movq g_lx_flags(%rip), %r11\n\t pushq %r11\n\t popfq\n\t"
"movq g_lx_ret_rip(%rip), %rcx\n\t jmpq *%rcx\n"
);
static uint64_t rdmsr(uint32_t m){ uint32_t lo,hi; __asm__ volatile("rdmsr":"=a"(lo),"=d"(hi):"c"(m)); return ((uint64_t)hi<<32)|lo; }
static void wrmsr(uint32_t m, uint64_t v){ __asm__ volatile("wrmsr"::"a"((uint32_t)v),"d"((uint32_t)(v>>32)),"c"(m)); }
uint64_t g_lx_win_cr3=0, g_lx_fw_cr3=0;
void amni_linux_set_win_cr3(uint64_t cr3){ g_lx_win_cr3=cr3; }
int g_lx_in_program=0;
int amni_linux_run(uint64_t entry, uint8_t* stack_base, uint32_t stack_size, const amni_linux_auxv_t* aux, int argc, char** argv){
    g_lx_in_program=1;
    uint64_t efer=rdmsr(0xC0000080u),star=rdmsr(0xC0000081u),lstar=rdmsr(0xC0000082u),fmask=rdmsr(0xC0000084u),ofsb=rdmsr(0xC0000100u);
    __asm__ volatile("mov %%cr3,%0":"=r"(g_lx_fw_cr3));
    uint64_t cs,oss,ods,oes;
    __asm__ volatile("mov %%cs,%0":"=r"(cs));
    __asm__ volatile("mov %%ss,%0":"=r"(oss));
    __asm__ volatile("mov %%ds,%0":"=r"(ods));
    __asm__ volatile("mov %%es,%0":"=r"(oes));
    g_lx_ss=oss;
    wrmsr(0xC0000081u,(cs<<32)|(cs<<48));
    wrmsr(0xC0000082u,(uint64_t)(uintptr_t)&amni_linux_syscall_entry);
    wrmsr(0xC0000084u,0x200ull);
    wrmsr(0xC0000080u,efer|1ull);
    g_lx_exited=0; g_lx_code=0; g_lx_setfs=0;
    for(int ri=0;ri<LX_NTH;ri++){g_lx_pend[ri].used=0;g_lx_pend[ri].forkstyle=0;} g_lx_cow2_live=0; g_lx_cow2_n=0; amni_sub_cow2_pt_reset(); g_lx_clone_cur=0; g_lx_cur_idx=-1; g_lx_rr=0;
    g_lx_vfork_pending=0; g_lx_pidctr=1; g_lx_zpid=0; g_lx_zreaped=1; g_lx_zt_n=0; amni_linux_proc_reset(); g_lx_cow_active=0;
    lx_reclaim();
    int jv=amni_setjmp(&g_lx_jmp);
    if(jv!=0){
        if(g_lx_win_cr3){ uint64_t fw=g_lx_fw_cr3; __asm__ volatile("movq %0,%%cr3\n\t"::"r"(fw):"memory"); g_lx_win_cr3=0; }
        wrmsr(0xC0000080u,efer); wrmsr(0xC0000081u,star); wrmsr(0xC0000082u,lstar); wrmsr(0xC0000084u,fmask); wrmsr(0xC0000100u,ofsb);
        uint16_t ss16=(uint16_t)oss,ds16=(uint16_t)ods,es16=(uint16_t)oes;
        __asm__ volatile("movw %0,%%ds\n\t movw %1,%%es\n\t movw %2,%%ss\n\t sti\n\t"::"rm"(ds16),"rm"(es16),"rm"(ss16):"memory");
        return g_lx_code;
    }
    for(int i=0;i<16;i++)g_lx_random[i]=(uint8_t)__builtin_ia32_rdtsc();
    amni_linux_auxv_t za={0,0,0,entry}; const amni_linux_auxv_t* a=aux?aux:&za;
    static const char* env[]={"PATH=/bin:/usr/bin:/EFI/amni/programs","HOME=/","TERM=amni","USER=root","PWD=/","SHELL=/bin/busybox","BUN_JSC_useJIT=0","DISPLAY=:0","SSL_CERT_FILE=/etc/ssl/certs/ca-certificates.crt","WINEPREFIX=/wineprefix","WINELOADER=/usr/bin/wine64","WINESERVER=/usr/bin/wineserver","WINEARCH=win64","WINELOADERNOEXEC=1","SDL_AUDIODRIVER=dummy","AUDIODEV=null",0};
    uint64_t argvp[33]; int n=(argc>0&&argv)?(argc>32?32:argc):0;
    for(int k=0;k<n;k++)argvp[k]=(uint64_t)(uintptr_t)argv[k];
    if(n==0){ argvp[0]=(uint64_t)(uintptr_t)"linux"; n=1; }
    uint64_t envp[24]; int en=0;
    for(en=0;env[en]&&en<15;en++)envp[en]=(uint64_t)(uintptr_t)env[en];
    const char* xe[16]; int xn=(g_lx_api&&g_lx_api->load_env)?g_lx_api->load_env(xe,16):0;
    for(int k=0;k<xn&&en<23;k++)envp[en++]=(uint64_t)(uintptr_t)xe[k];
    int used=1+n+1+en+1+16;
    uint64_t* sp=(uint64_t*)(uintptr_t)((((uint64_t)(uintptr_t)(stack_base+stack_size))-(uint64_t)used*8)&~0xFull);
    amni_linux_build_stack(sp,n,argvp,en,envp,a,g_lx_random);
    uint64_t nsp=(uint64_t)(uintptr_t)sp, ent=entry;
    if(g_lx_win_cr3){ uint64_t wc=g_lx_win_cr3; __asm__ volatile("cli\n\t movq %2,%%cr3\n\t movq %0,%%rsp\n\t xorq %%rbp,%%rbp\n\t jmpq *%1\n\t"::"r"(nsp),"r"(ent),"r"(wc):"memory"); }
    else __asm__ volatile("cli\n\t movq %0,%%rsp\n\t xorq %%rbp,%%rbp\n\t jmpq *%1\n\t"::"r"(nsp),"r"(ent):"memory");
    __builtin_unreachable();
}
void amni_linux_exec(uint64_t entry, uint8_t* stack_base, uint32_t stack_size, const amni_linux_auxv_t* aux, int argc, char** argv){
    for(int ri=0;ri<LX_NTH;ri++){g_lx_pend[ri].used=0;g_lx_pend[ri].forkstyle=0;} g_lx_cow2_live=0; g_lx_cow2_n=0; amni_sub_cow2_pt_reset(); g_lx_clone_cur=0; g_lx_cur_idx=-1; g_lx_rr=0;
    g_lx_vfork_pending=0; g_lx_zpid=0; g_lx_zreaped=1; g_lx_zt_n=0; amni_linux_proc_reset(); g_lx_cow_active=0;
    for(int i=0;i<16;i++)g_lx_random[i]=(uint8_t)__builtin_ia32_rdtsc();
    amni_linux_auxv_t za={0,0,0,entry,0}; const amni_linux_auxv_t* a=aux?aux:&za;
    static const char* env[]={"PATH=/bin:/usr/bin:/EFI/amni/programs","HOME=/","TERM=amni","USER=root","PWD=/","SHELL=/bin/busybox","BUN_JSC_useJIT=0","DISPLAY=:0","SSL_CERT_FILE=/etc/ssl/certs/ca-certificates.crt","WINEPREFIX=/wineprefix","WINELOADER=/usr/bin/wine64","WINESERVER=/usr/bin/wineserver","WINEARCH=win64","WINELOADERNOEXEC=1","SDL_AUDIODRIVER=dummy","AUDIODEV=null",0};
    uint64_t argvp[33]; int n=(argc>0&&argv)?(argc>32?32:argc):0;
    for(int k=0;k<n;k++)argvp[k]=(uint64_t)(uintptr_t)argv[k];
    if(n==0){ argvp[0]=(uint64_t)(uintptr_t)"exec"; n=1; }
    uint64_t envp[24]; int en=0;
    for(en=0;env[en]&&en<15;en++)envp[en]=(uint64_t)(uintptr_t)env[en];
    const char* xe[16]; int xn=(g_lx_api&&g_lx_api->load_env)?g_lx_api->load_env(xe,16):0;
    for(int k=0;k<xn&&en<23;k++)envp[en++]=(uint64_t)(uintptr_t)xe[k];
    int used=1+n+1+en+1+16;
    uint64_t* sp=(uint64_t*)(uintptr_t)((((uint64_t)(uintptr_t)(stack_base+stack_size))-(uint64_t)used*8)&~0xFull);
    amni_linux_build_stack(sp,n,argvp,en,envp,a,g_lx_random);
    uint64_t nsp=(uint64_t)(uintptr_t)sp, ent=entry;
    g_lx_setfs=0;
    __asm__ volatile("cli\n\t movq %0,%%rsp\n\t xorq %%rbp,%%rbp\n\t jmpq *%1\n\t"::"r"(nsp),"r"(ent):"memory");
    __builtin_unreachable();
}
int amni_linux_cow_active(void){ return g_lx_cow_active; }
uint64_t amni_linux_cow_child_phys(void){ return g_lx_cow_child_phys; }
uint64_t amni_linux_cow2_exec_phys(void){ return (g_lx_cow2_live&&g_lx_cur_idx>=0&&g_lx_pend[g_lx_cur_idx].forkstyle)?g_lx_pend[g_lx_cur_idx].fk_progphys:0; }
int amni_linux_in_cowfork_child(void){ return (g_lx_clone_cur&&g_lx_cur_idx>=0&&g_lx_cur_idx<LX_NTH&&g_lx_pend[g_lx_cur_idx].forkstyle&&g_lx_pend[g_lx_cur_idx].fk_progphys==0)?1:0; } /* a full-COW fork child (amni_fork_cow_cr3): execve must run CONCURRENTLY so it yields to the parent */
int amni_linux_kill_current_spawn(int status){ /* #PF handler calls this on an unhandled near-null fault inside a forkstyle spawn: mark it a zombie + longjmp to the scheduler (the spawn SIGSEGVs gracefully; its parent reaps it + continues) instead of an OVMF halt. Mirrors the forkstyle-child exit in case 60. */ if(!(g_lx_cow2_live&&g_lx_clone_cur&&g_lx_cur_idx>=0&&g_lx_cur_idx<LX_NTH&&g_lx_pend[g_lx_cur_idx].forkstyle))return 0; int ci=g_lx_cur_idx; if(g_lx_ser){const char* m="\n[SPAWN-KILL pid="; while(*m)g_lx_ser(*m++); lxhex((uint64_t)g_lx_pend[ci].tid); g_lx_ser(']');g_lx_ser('\n');} (g_lx_zt_n<8)?(g_lx_zt[g_lx_zt_n].pid=g_lx_pend[ci].tid,g_lx_zt[g_lx_zt_n].status=status,g_lx_zt_n++,0):0; amni_linux_proc_set_zombie((int)g_lx_pend[ci].tid,status); (g_lx_api&&g_lx_api->wm_close_owner)?g_lx_api->wm_close_owner((int)g_lx_pend[ci].tid):0; amni_longjmp_cr3(g_lx_clone_cur,1,g_lx_cow2_pcr3); return 1; }
int amni_linux_reexec_on_crash(void){ /* the MAIN wine process (g_lx_cur_idx<0) faulted unrecoverably (e.g. jumped through a garbage GOT/atexit pointer in its exit/cleanup AFTER doing its work). Trigger the SAME staged REEXEC as a clean exit (case 60) so it still hands off to the next stage (wineboot -> the user .exe) instead of halting the OS. Returns 0 if not applicable; on success g_lx_execve jumps to the new program and does not return. */ if(!(g_lx_cur_idx<0 && g_lx_cow2_live && g_reexecd<2 && g_lx_execve))return 0; g_reexecd++; char* rexe=(g_reexecd==1)?(char*)"wineboot":g_wine_user_exe; if(!rexe)return 0; static char* rav3[3]={(char*)"/usr/bin/wine64",0,0}; rav3[1]=rexe; static char* rev3[]={(char*)"WINEPREFIX=/wineprefix",(char*)"HOME=/",(char*)"WINELOADER=/usr/bin/wine64",(char*)"WINESERVER=/usr/bin/wineserver",(char*)"WINEARCH=win64",0}; if(g_lx_ser){const char* m="\n[REEXEC-ON-CRASH wine64 "; while(*m)g_lx_ser(*m++); for(char* p=rexe;*p;p++)g_lx_ser(*p); g_lx_ser(']');g_lx_ser('\n');} { extern void amni_efi_unix_reset_all(void); amni_efi_unix_reset_all(); } g_lx_execve("/usr/bin/wine64",rav3,rev3); return 1; }
void amni_linux_forkstyle_exec(uint64_t entry, uint8_t* stack_base, uint32_t stack_size, int argc, char** argv, char** xenv, const amni_linux_auxv_t* aux){ /* execve for a COW fork child: build the new stack + re-launch via lx_run_one's PROVEN aligned forkstyle path (not cow_exec_jump's direct jmp, which left rsp 8-misaligned -> movaps #GP) */
    int idx=g_lx_cur_idx;
    if(idx<0||idx>=LX_NTH||!g_lx_clone_cur){ amni_linux_cow_exec_jump(entry,stack_base,stack_size,argc,argv,xenv,aux); return; }
    for(int i=0;i<16;i++)g_lx_random[i]=(uint8_t)__builtin_ia32_rdtsc();
    amni_linux_auxv_t za={0,0,0,entry,0}; const amni_linux_auxv_t* a=aux?aux:&za;
    static const char* env[]={"PATH=/bin:/usr/bin:/EFI/amni/programs","HOME=/","TERM=amni","USER=root","PWD=/","SHELL=/bin/busybox","DISPLAY=:0",0};
    uint64_t argvp[33]; int n=(argc>0&&argv)?(argc>32?32:argc):0;
    for(int k=0;k<n;k++)argvp[k]=(uint64_t)(uintptr_t)argv[k];
    if(n==0){ argvp[0]=(uint64_t)(uintptr_t)"exec"; n=1; }
    uint64_t envp[32]; int en=0;
    for(en=0;env[en]&&en<24;en++)envp[en]=(uint64_t)(uintptr_t)env[en];
    if(xenv){ for(int k=0;xenv[k]&&en<31;k++)envp[en++]=(uint64_t)(uintptr_t)xenv[k]; }
    int used=1+n+1+en+1+18;
    uint64_t* sp=(uint64_t*)(uintptr_t)((((uint64_t)(uintptr_t)(stack_base+stack_size))-(uint64_t)used*8)&~0xFull);
    amni_linux_build_stack(sp,n,argvp,en,envp,a,g_lx_random);
    g_lx_pend[idx].ret_rip=entry; g_lx_pend[idx].child_stack=(uint64_t)(uintptr_t)sp; g_lx_pend[idx].save_rsp=(uint64_t)(uintptr_t)sp; g_lx_pend[idx].flags_reg=0x202ull; g_lx_pend[idx].started=0; g_lx_pend[idx].parked=0; g_lx_pend[idx].forkstyle=1; g_lx_pend[idx].execd=1; g_lx_pend[idx].fk_a0=0; g_lx_pend[idx].fk_a1=0; g_lx_pend[idx].fk_a2=0; g_lx_pend[idx].fk_a3=0; g_lx_pend[idx].fk_a4=0; g_lx_pend[idx].fk_a5=0; g_lx_pend[idx].tls=0; g_lx_pend[idx].fk_fsbase=0; /* round 171: reset on execve -- the old program's own TLS/FS-base is no longer valid after exec(), matching real Linux semantics; the new program sets its own via arch_prctl before it needs TLS. */
    g_lx_setfs=0;
    if(g_lx_ser){ uint64_t* b=(uint64_t*)(uintptr_t)g_lx_clone_cur; const char* m="\n[fse bufrsp="; while(*m)g_lx_ser(*m++); lxhex(b[6]); m=" pcr3="; while(*m)g_lx_ser(*m++); lxhex(g_lx_cow2_pcr3); m=" sp="; while(*m)g_lx_ser(*m++); lxhex((uint64_t)(uintptr_t)sp); g_lx_ser(']'); g_lx_ser('\n'); }
    amni_longjmp_cr3(g_lx_clone_cur,2,g_lx_cow2_pcr3); /* yield to lx_run_one; it re-launches the child fresh at the new entry */
}
void amni_linux_cow_exec_jump(uint64_t entry, uint8_t* stack_base, uint32_t stack_size, int argc, char** argv, char** xenv, const amni_linux_auxv_t* aux){
    for(int i=0;i<16;i++)g_lx_random[i]=(uint8_t)__builtin_ia32_rdtsc();
    amni_linux_auxv_t za={0,0,0,entry,0}; const amni_linux_auxv_t* a=aux?aux:&za;
    static const char* env[]={"PATH=/bin:/usr/bin:/EFI/amni/programs","HOME=/","TERM=amni","USER=root","PWD=/","SHELL=/bin/busybox","BUN_JSC_useJIT=0","DISPLAY=:0","SSL_CERT_FILE=/etc/ssl/certs/ca-certificates.crt","WINEPREFIX=/wineprefix","WINELOADER=/usr/bin/wine64","WINESERVER=/usr/bin/wineserver","WINEARCH=win64","WINELOADERNOEXEC=1","SDL_AUDIODRIVER=dummy","AUDIODEV=null",0};
    uint64_t argvp[33]; int n=(argc>0&&argv)?(argc>32?32:argc):0;
    for(int k=0;k<n;k++)argvp[k]=(uint64_t)(uintptr_t)argv[k];
    n?0:(argvp[0]=(uint64_t)(uintptr_t)"exec",n=1);
    uint64_t envp[32]; int en=0;
    for(en=0;env[en]&&en<24;en++)envp[en]=(uint64_t)(uintptr_t)env[en];
    xenv?({for(int k=0;xenv[k]&&en<31;k++)envp[en++]=(uint64_t)(uintptr_t)xenv[k];0;}):0;
    int used=1+n+1+en+1+18;
    uint64_t* sp=(uint64_t*)(uintptr_t)((((uint64_t)(uintptr_t)(stack_base+stack_size))-(uint64_t)used*8)&~0xFull);
    amni_linux_build_stack(sp,n,argvp,en,envp,a,g_lx_random);
    uint64_t nsp=(uint64_t)(uintptr_t)sp, ent=entry; g_lx_setfs=0;
    __asm__ volatile("cli\n\t movq %0,%%rsp\n\t xorq %%rbp,%%rbp\n\t jmpq *%1\n\t"::"r"(nsp),"r"(ent):"memory");
    __builtin_unreachable();
}
/* round 64: kill CLONE_THREAD-style siblings (forkstyle=0) before a fresh-CR3 exec -- non-forkstyle g_lx_pend[] entries don't store their own cr3 (they assume the CURRENTLY active one, per lx_run_one's resume path), so a thread cloned under the OLD process image survives exec() and later gets scheduled against the NEW cr3 with its stale entry point -> executes wrong/garbage code. forkstyle=1 entries (real cow2-forked children like wineserver) keep their own fk_cr3 and are left alone -- POSIX exec() only kills sibling threads, not child processes.
   round 66: ALSO clear g_lx_clone_cur/g_lx_cur_idx here. A freshly exec'd process is a brand-new top-level execution context -- it must never be considered "nested inside" some unrelated, still-cooperatively-scheduled forkstyle child's call stack (e.g. wineserver recursively forking connection handlers in the background). If g_lx_clone_cur is left stuck non-null from that background nesting, THIS process's own later vfork()/fork() calls get misrouted by the `!(flags&0x10000)&&!g_lx_clone_cur` check (linuxabi.c ~line 285) into the unprotected CLONE_THREAD branch even though their flags correctly say fork/vfork -- their child-stack-passed arg pointer then gets clobbered before the mis-scheduled "thread" resumes (root-caused in round 65). Deliberately does NOT touch g_lx_cow2_live/g_lx_cow2_n -- those gate the [REEXEC] chain that drives wine's own gen2->3->4->5->6 progression and must survive across this exec. */
void amni_linux_kill_sibling_threads(void){
    for(int ri=0;ri<LX_NTH;ri++){ if(!g_lx_pend[ri].forkstyle) g_lx_pend[ri].used=0; }
    g_lx_clone_cur=0; g_lx_cur_idx=-1;
}
