#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "amni_core/linuxabi.h"
static char cap[256]; static int capn;
static uint64_t mock_write(int fd,const void* b,uint64_t len){ (void)fd; for(uint64_t i=0;i<len&&capn<255;i++)cap[capn++]=((const char*)b)[i]; cap[capn]=0; return len; }
static const char FDATA[]="amni-fs-test-data"; static int fused; static uint64_t fpos; static int g_open_flags;
static int64_t mock_open(const char* p,int fl,int m){ (void)p;(void)m; g_open_flags=fl; fused=1; fpos=0; return 3; }
static uint64_t mock_fread(int fd,void* b,uint64_t len){ if(fd<3||!fused)return 0; uint64_t avail=(sizeof(FDATA)-1)-fpos,nn=len<avail?len:avail; for(uint64_t i=0;i<nn;i++)((char*)b)[i]=FDATA[fpos+i]; fpos+=nn; return nn; }
static int64_t mock_close(int fd){ (void)fd; fused=0; return 0; }
static int64_t mock_lseek(int fd,int64_t off,int wh){ (void)fd; int64_t base=wh==1?(int64_t)fpos:wh==2?(int64_t)(sizeof(FDATA)-1):0,np=base+off; np=np<0?0:np>(int64_t)(sizeof(FDATA)-1)?(int64_t)(sizeof(FDATA)-1):np; fpos=(uint64_t)np; return np; }
static int g_mock_dir;
static int64_t mock_fsize(int fd){ if(fd<3||!fused)return -1; return g_mock_dir?-2:(int64_t)(sizeof(FDATA)-1); }
static int64_t mock_eventfd(uint64_t iv){ (void)iv; return 5; }
static int64_t mock_pipe(int* fds){ if(fds){fds[0]=6;fds[1]=7;} return 0; }
static int64_t mock_epoll(void){ return 8; }
static int g_ep_op,g_ep_fd; static uint32_t g_ep_ev; static uint64_t g_ep_data;
static int64_t mock_epctl(int epfd,int op,int fd,uint32_t ev,uint64_t data){ (void)epfd; g_ep_op=op; g_ep_fd=fd; g_ep_ev=ev; g_ep_data=data; return 0; }
static int64_t mock_epwait(int epfd,void* out,int max,int timeout){ (void)epfd;(void)max;(void)timeout; if(out){ uint8_t* o=(uint8_t*)out; *(uint32_t*)o=1; uint64_t d=0xCAFEull; for(int b=0;b<8;b++)o[4+b]=(uint8_t)(d>>(b*8)); } return 1; }
static int64_t mock_socket(int d,int t,int p){ (void)d;(void)t;(void)p; return 9; }
static amni_kernel_api_t mock;
int main(void){
    memset(&mock,0,sizeof(mock)); mock.sys_write=mock_write; mock.sys_read=mock_fread; mock.sys_open=mock_open; mock.sys_close=mock_close; mock.sys_lseek=mock_lseek; mock.sys_fsize=mock_fsize; mock.sys_eventfd=mock_eventfd; mock.sys_pipe=mock_pipe; mock.sys_epoll=mock_epoll; mock.sys_epoll_ctl=mock_epctl; mock.sys_epoll_wait=mock_epwait; mock.sys_socket=mock_socket;
    amni_linux_set_api(&mock);
    int ok=1;
    const char* msg="hi linux";
    int64_t r=amni_linux_dispatch(1,1,(uint64_t)(uintptr_t)msg,8,0,0,0);
    if(r!=8||strncmp(cap,"hi linux",8)!=0){printf("FAIL write dispatch r=%lld cap=%s\n",(long long)r,cap);ok=0;}else printf("PASS Linux write(1) routes to api + returns len\n");
    int64_t u=amni_linux_dispatch(9999,0,0,0,0,0,0);
    if(u!=-38){printf("FAIL unknown syscall %lld (want -38)\n",(long long)u);ok=0;}else printf("PASS unknown syscall -> -ENOSYS(-38)\n");
    int64_t ap=amni_linux_dispatch(158,0,0,0,0,0,0);
    if(ap!=0){printf("FAIL arch_prctl %lld\n",(long long)ap);ok=0;}else printf("PASS arch_prctl -> 0\n");
    int64_t fa=amni_linux_dispatch(158,0x1002,0xABCDull,0,0,0,0);
    if(fa!=0||amni_linux_last_fsbase()!=0xABCDull){printf("FAIL arch_prctl SET_FS (ret=%lld fs=%llx)\n",(long long)fa,(unsigned long long)amni_linux_last_fsbase());ok=0;}else printf("PASS arch_prctl ARCH_SET_FS records FS base + returns 0\n");
    uint64_t ts[2]={0,0}; int64_t ck=amni_linux_dispatch(228,0,(uint64_t)(uintptr_t)ts,0,0,0,0);
    if(ck!=0||(ts[0]|ts[1])==0){printf("FAIL clock_gettime\n");ok=0;}else printf("PASS clock_gettime fills timespec + returns 0\n");
    unsigned char rb[8]; memset(rb,0,8); int64_t gr=amni_linux_dispatch(318,(uint64_t)(uintptr_t)rb,8,0,0,0,0);
    int rok=0; for(int i=0;i<8;i++)if(rb[i])rok=1;
    if(gr!=8||!rok){printf("FAIL getrandom (ret=%lld filled=%d)\n",(long long)gr,rok);ok=0;}else printf("PASS getrandom fills buffer + returns len\n");
    if(amni_linux_dispatch(102,0,0,0,0,0,0)!=0){printf("FAIL getuid\n");ok=0;}else printf("PASS getuid -> 0\n");
    if(amni_linux_dispatch(39,0,0,0,0,0,0)!=1){printf("FAIL getpid\n");ok=0;}else printf("PASS getpid -> 1\n");
    char uts[390]; memset(uts,0xFF,sizeof(uts)); int64_t un=amni_linux_dispatch(63,(uint64_t)(uintptr_t)uts,0,0,0,0,0);
    if(un!=0||strncmp(uts,"Linux",5)!=0||strncmp(uts+260,"x86_64",6)!=0){printf("FAIL uname (ret=%lld sys=%s mach=%s)\n",(long long)un,uts,uts+260);ok=0;}else printf("PASS uname fills utsname (Linux / x86_64)\n");
    if(amni_linux_dispatch(202,0,1,1,0,0,0)!=0){printf("FAIL futex\n");ok=0;}else printf("PASS futex(WAKE) -> 0\n");
    uint64_t rl[2]={1,1}; int64_t pr=amni_linux_dispatch(302,0,3,0,(uint64_t)(uintptr_t)rl,0,0);
    if(pr!=0||rl[0]!=8ull*1024*1024||rl[1]!=~0ull){printf("FAIL prlimit64 (ret=%lld cur=%llu max=%llu)\n",(long long)pr,(unsigned long long)rl[0],(unsigned long long)rl[1]);ok=0;}else printf("PASS prlimit64 fills old_limit (8MB/INF) + 0\n");
    uint8_t si[112]; memset(si,0xAB,sizeof(si)); int64_t so=amni_linux_dispatch(99,(uint64_t)(uintptr_t)si,0,0,0,0,0); int sz=0; for(int i=0;i<112;i++)if(si[i])sz=1;
    if(so!=0||sz){printf("FAIL sysinfo (ret=%lld zeroed=%d)\n",(long long)so,!sz);ok=0;}else printf("PASS sysinfo zeros struct + 0\n");
    uint8_t eh[64]; memset(eh,0,sizeof(eh)); *(uint64_t*)(eh+0x20)=0x40; *(uint16_t*)(eh+0x36)=56; *(uint16_t*)(eh+0x38)=9;
    amni_linux_auxv_t ax; amni_linux_auxv_from_elf(eh,0x100000ull,0x101234ull,&ax);
    if(ax.phdr!=0x100040ull||ax.phent!=56||ax.phnum!=9||ax.entry!=0x101234ull){printf("FAIL auxv_from_elf (phdr=%llx phent=%llu phnum=%llu entry=%llx)\n",(unsigned long long)ax.phdr,(unsigned long long)ax.phent,(unsigned long long)ax.phnum,(unsigned long long)ax.entry);ok=0;}else printf("PASS auxv_from_elf parses e_phoff/phent/phnum + AT_PHDR=base+phoff\n");
    int64_t ofd=amni_linux_dispatch(257,(uint64_t)-100,(uint64_t)(uintptr_t)"hello.txt",0,0,0,0);
    if(ofd!=3){printf("FAIL openat (ret=%lld)\n",(long long)ofd);ok=0;}else printf("PASS openat -> sys_open returns fd 3\n");
    char rfb[32]; memset(rfb,0,32); int64_t rfn=amni_linux_dispatch(0,3,(uint64_t)(uintptr_t)rfb,32,0,0,0);
    if(rfn!=17||strncmp(rfb,"amni-fs-test-data",17)!=0){printf("FAIL read file (ret=%lld buf=%s)\n",(long long)rfn,rfb);ok=0;}else printf("PASS read(fd) serves file bytes via sys_read\n");
    uint8_t stf[144]; memset(stf,0,144); amni_linux_dispatch(5,3,(uint64_t)(uintptr_t)stf,0,0,0,0); uint32_t mf=*(uint32_t*)(stf+24); int64_t szf=*(int64_t*)(stf+48);
    if((mf&0xF000u)!=0x8000u||szf!=17){printf("FAIL fstat file (mode=%x size=%lld)\n",mf,(long long)szf);ok=0;}else printf("PASS fstat(file fd) -> S_IFREG + st_size=17\n");
    int64_t lsk=amni_linux_dispatch(8,3,5,0,0,0,0); int64_t lsk2=amni_linux_dispatch(8,3,0,0,0,0,0);
    if(lsk!=5||lsk2!=0){printf("FAIL lseek (set5=%lld set0=%lld)\n",(long long)lsk,(long long)lsk2);ok=0;}else printf("PASS lseek(SEEK_SET) repositions fd\n");
    int64_t clf=amni_linux_dispatch(3,3,0,0,0,0,0);
    if(clf!=0){printf("FAIL close (ret=%lld)\n",(long long)clf);ok=0;}else printf("PASS close(fd) -> 0\n");
    int64_t ofw=amni_linux_dispatch(257,(uint64_t)-100,(uint64_t)(uintptr_t)"out.txt",0x241,0,0,0);
    if(ofw!=3||g_open_flags!=0x241){printf("FAIL openat write-flags (fd=%lld flags=%x)\n",(long long)ofw,g_open_flags);ok=0;}else printf("PASS openat passes O_WRONLY|O_CREAT|O_TRUNC to sys_open\n");
    capn=0; cap[0]=0; int64_t wff=amni_linux_dispatch(1,3,(uint64_t)(uintptr_t)"to-file",7,0,0,0);
    if(wff!=7||strncmp(cap,"to-file",7)!=0){printf("FAIL write(fd3) routing (ret=%lld cap=%s)\n",(long long)wff,cap);ok=0;}else printf("PASS write(fd>=3) routes through dispatcher to sys_write\n");
    g_mock_dir=1; uint8_t sdir[144]; memset(sdir,0,144); amni_linux_dispatch(5,3,(uint64_t)(uintptr_t)sdir,0,0,0,0); uint32_t dm=*(uint32_t*)(sdir+24); g_mock_dir=0;
    if((dm&0xF000u)!=0x4000u){printf("FAIL fstat dir (mode=%x want 4000)\n",dm);ok=0;}else printf("PASS fstat(dir fd, fsize=-2) -> S_IFDIR\n");
    amni_linux_dispatch(257,(uint64_t)-100,(uint64_t)(uintptr_t)".",0,0,0,0); char gdb[32]; memset(gdb,0,32); int64_t gd=amni_linux_dispatch(217,3,(uint64_t)(uintptr_t)gdb,32,0,0,0);
    if(gd!=17||strncmp(gdb,"amni-fs-test-data",17)!=0){printf("FAIL getdents64 routing (ret=%lld)\n",(long long)gd);ok=0;}else printf("PASS getdents64(217) routes to sys_read (serves dirent buffer)\n");
    uint8_t stp[144]; memset(stp,0,144); int64_t str=amni_linux_dispatch(262,(uint64_t)-100,(uint64_t)(uintptr_t)"hello.txt",(uint64_t)(uintptr_t)stp,0,0,0); uint32_t spm=*(uint32_t*)(stp+24); int64_t sps=*(int64_t*)(stp+48);
    if(str!=0||(spm&0xF000u)!=0x8000u||sps!=17){printf("FAIL newfstatat (ret=%lld mode=%x size=%lld)\n",(long long)str,spm,(long long)sps);ok=0;}else printf("PASS newfstatat(path) -> S_IFREG + st_size via sys_open/sys_fsize\n");
    uint8_t st4[144]; memset(st4,0,144); int64_t s4=amni_linux_dispatch(4,(uint64_t)(uintptr_t)"hello.txt",(uint64_t)(uintptr_t)st4,0,0,0,0); uint32_t s4m=*(uint32_t*)(st4+24);
    if(s4!=0||s4m!=0x81EDu){printf("FAIL stat(4) (ret=%lld mode=%x)\n",(long long)s4,s4m);ok=0;}else printf("PASS stat(path) -> S_IFREG|0755 (exec bits for PATH search)\n");
    if(amni_linux_dispatch(290,17,0,0,0,0,0)!=5){printf("FAIL eventfd2\n");ok=0;}else printf("PASS eventfd2 -> sys_eventfd\n");
    int pf[2]={0,0}; amni_linux_dispatch(293,(uint64_t)(uintptr_t)pf,0,0,0,0,0);
    if(pf[0]!=6||pf[1]!=7){printf("FAIL pipe2 (r=%d w=%d)\n",pf[0],pf[1]);ok=0;}else printf("PASS pipe2 -> sys_pipe fills [r,w]\n");
    if(amni_linux_dispatch(291,0,0,0,0,0,0)!=8){printf("FAIL epoll_create1\n");ok=0;}else printf("PASS epoll_create1 -> sys_epoll\n");
    uint8_t epev[12]; *(uint32_t*)epev=5; { uint64_t d=0xBEEFull; for(int b=0;b<8;b++)epev[4+b]=(uint8_t)(d>>(b*8)); }
    int64_t ec=amni_linux_dispatch(233,3,1,4,(uint64_t)(uintptr_t)epev,0,0);
    if(ec!=0||g_ep_op!=1||g_ep_fd!=4||g_ep_ev!=5||g_ep_data!=0xBEEFull){printf("FAIL epoll_ctl parse (op=%d fd=%d ev=%u data=%llx)\n",g_ep_op,g_ep_fd,g_ep_ev,(unsigned long long)g_ep_data);ok=0;}else printf("PASS epoll_ctl parses events/data + routes to sys_epoll_ctl\n");
    uint8_t epout[12]; memset(epout,0,12); int64_t ew=amni_linux_dispatch(232,3,(uint64_t)(uintptr_t)epout,4,0,0,0); uint32_t oev=*(uint32_t*)epout; uint64_t od=0; for(int b=0;b<8;b++)od|=((uint64_t)epout[4+b])<<(b*8);
    if(ew!=1||oev!=1||od!=0xCAFEull){printf("FAIL epoll_wait (ret=%lld ev=%u data=%llx)\n",(long long)ew,oev,(unsigned long long)od);ok=0;}else printf("PASS epoll_wait returns ready count + emits epoll_event\n");
    if(amni_linux_dispatch(41,2,1,0,0,0,0)!=9){printf("FAIL socket\n");ok=0;}else printf("PASS socket(AF_INET,SOCK_STREAM) -> sys_socket fd\n");
    if(amni_linux_dispatch(54,0,0,0,0,0,0)!=0||amni_linux_dispatch(55,0,0,0,0,0,0)!=0){printf("FAIL setsockopt/getsockopt\n");ok=0;}else printf("PASS setsockopt/getsockopt -> 0\n");
    uint8_t sa[8]={2,0,0x01,0xBB,10,0,2,2}; uint16_t fam=0,port=0; uint32_t ip=0; amni_linux_parse_sockaddr(sa,&fam,&port,&ip);
    if(fam!=2||port!=443||ip!=0x0A000202u){printf("FAIL sockaddr parse (fam=%u port=%u ip=%x)\n",fam,port,ip);ok=0;}else printf("PASS sockaddr_in parse (AF_INET, port 443 BE, ip 10.0.2.2 BE)\n");
    if(amni_linux_dispatch(42,9,(uint64_t)(uintptr_t)sa,16,0,0,0)!=-101){printf("FAIL connect (want -101)\n");ok=0;}else printf("PASS connect parses sockaddr + returns ENETUNREACH (TCP pump pending)\n");
    uint64_t tvv[2]={0,0}; int64_t gtod=amni_linux_dispatch(96,(uint64_t)(uintptr_t)tvv,0,0,0,0,0);
    if(gtod!=0||(tvv[0]|tvv[1])==0){printf("FAIL gettimeofday (ret=%lld)\n",(long long)gtod);ok=0;}else printf("PASS gettimeofday fills timeval + returns 0\n");
    uint64_t tsec=0; int64_t tret=amni_linux_dispatch(201,(uint64_t)(uintptr_t)&tsec,0,0,0,0,0);
    if(tret<=0||tsec!=(uint64_t)tret){printf("FAIL time (ret=%lld arg=%llu)\n",(long long)tret,(unsigned long long)tsec);ok=0;}else printf("PASS time returns seconds + fills arg\n");
    uint64_t spe[32]; uint8_t rnde[16]; for(int i=0;i<16;i++)rnde[i]=(uint8_t)(i+1); uint64_t argve[1]={0xBBBB}; uint64_t enve[2]={0xE0E0,0xE1E1}; int slotse=amni_linux_build_stack(spe,1,argve,2,enve,&ax,rnde);
    int envok=(spe[3]==0xE0E0&&spe[4]==0xE1E1&&spe[5]==0); int atnulle=(spe[slotse-2]==0&&spe[slotse-1]==0);
    if(slotse!=22||spe[0]!=1||spe[1]!=0xBBBB||spe[2]!=0||!envok||!atnulle){printf("FAIL env layout (slots=%d env=%d null=%d)\n",slotse,envok,atnulle);ok=0;}else printf("PASS build_stack threads envp (argv NULL, env entries, envp NULL, auxv)\n");
    uint64_t sp[24]; uint8_t rnd[16]; for(int i=0;i<16;i++)rnd[i]=(uint8_t)(i+1); uint64_t argvp1[1]={0xAAAA}; int slots=amni_linux_build_stack(sp,1,argvp1,0,(uint64_t*)0,&ax,rnd);
    int pagesz=0,phdrv=0,atnull=0; for(int i=4;i<18;i+=2){pagesz=(sp[i]==6&&sp[i+1]==4096)?1:pagesz;phdrv=(sp[i]==3&&sp[i+1]==ax.phdr)?1:phdrv;}
    atnull=(sp[18]==0&&sp[19]==0);
    if(slots!=20||sp[0]!=1||sp[1]!=0xAAAA||sp[2]!=0||sp[3]!=0||!pagesz||!phdrv||!atnull){printf("FAIL build_stack (slots=%d argc=%llu pagesz=%d phdr=%d null=%d)\n",slots,(unsigned long long)sp[0],pagesz,phdrv,atnull);ok=0;}else printf("PASS build_stack lays out argc/argv/envp + auxv (PAGESZ/PHDR/AT_NULL)\n");
    capn=0; cap[0]=0; const char* iov0="hello "; const char* iov1="writev"; uint64_t iov[4]={(uint64_t)(uintptr_t)iov0,6,(uint64_t)(uintptr_t)iov1,6}; int64_t wv=amni_linux_dispatch(20,1,(uint64_t)(uintptr_t)iov,2,0,0,0);
    if(wv!=12||strncmp(cap,"hello writev",12)!=0){printf("FAIL writev (ret=%lld cap=%s)\n",(long long)wv,cap);ok=0;}else printf("PASS writev gathers iovecs -> sys_write, returns total\n");
    amni_linux_dispatch(257,(uint64_t)-100,(uint64_t)(uintptr_t)"f",0,0,0,0); char rv0[10],rv1[10]; memset(rv0,0,10); memset(rv1,0,10); uint64_t riov[4]={(uint64_t)(uintptr_t)rv0,9,(uint64_t)(uintptr_t)rv1,9}; int64_t rv=amni_linux_dispatch(19,3,(uint64_t)(uintptr_t)riov,2,0,0,0);
    if(rv!=17||strncmp(rv0,"amni-fs-t",9)!=0||strncmp(rv1,"est-data",8)!=0){printf("FAIL readv (ret=%lld rv0=%s rv1=%s)\n",(long long)rv,rv0,rv1);ok=0;}else printf("PASS readv scatters sys_read across iovecs, returns total\n");
    uint8_t st_buf[144]; memset(st_buf,0xCD,sizeof(st_buf)); int64_t fs=amni_linux_dispatch(5,1,(uint64_t)(uintptr_t)st_buf,0,0,0,0); uint32_t mode=*(uint32_t*)(st_buf+24);
    if(fs!=0||mode!=0x81EDu){printf("FAIL fstat (ret=%lld mode=%x)\n",(long long)fs,mode);ok=0;}else printf("PASS fstat zeros stat + st_mode=S_IFREG (sync-flush stdout, redirected model)\n");
    if(amni_linux_dispatch(35,0,0,0,0,0,0)!=0){printf("FAIL nanosleep\n");ok=0;}else printf("PASS nanosleep -> 0\n");
    if(amni_linux_dispatch(13,0,0,0,0,0,0)!=0||amni_linux_dispatch(14,0,0,0,0,0,0)!=0||amni_linux_dispatch(131,0,0,0,0,0,0)!=0){printf("FAIL signal stubs\n");ok=0;}else printf("PASS rt_sigaction/rt_sigprocmask/sigaltstack -> 0\n");
    amni_linux_dispatch(60,42,0,0,0,0,0);
    if(!amni_linux_exited()||amni_linux_exit_code()!=42){printf("FAIL exit not recorded (exited=%d code=%d)\n",amni_linux_exited(),amni_linux_exit_code());ok=0;}else printf("PASS exit(42) -> exited flag + code 42\n");
    amni_linux_proc_reset();
    int pp=amni_linux_proc_alloc(0,0x1000,0x200000,0x7fff0);
    int c1=amni_linux_proc_alloc(pp,0x2000,0x200000,0x7fff0);
    int c2=amni_linux_proc_alloc(pp,0x3000,0x200000,0x7fff0);
    if(pp<=0||c1<=0||c2<=0||c1==c2||c1==pp||amni_linux_proc_count()!=3||amni_linux_proc_state(pp)!=1){printf("FAIL proc alloc (pp=%d c1=%d c2=%d count=%d)\n",pp,c1,c2,amni_linux_proc_count());ok=0;}else printf("PASS proc table alloc (parent + 2 children, distinct pids, all ready)\n");
    int st=-1; int rno=amni_linux_proc_reap(pp,0);
    int zr=amni_linux_proc_set_zombie(c1,42); int rp=amni_linux_proc_reap(pp,&st);
    if(rno!=-1||zr!=0||rp!=c1||st!=42||amni_linux_proc_state(c1)!=4){printf("FAIL proc reap (rno=%d zr=%d rp=%d st=%d)\n",rno,zr,rp,st);ok=0;}else printf("PASS proc reap (no-zombie -> -1; zombie+status -> reap returns child pid+status, marks reaped)\n");
    int rp2=amni_linux_proc_reap(pp,0); int zr2=amni_linux_proc_set_zombie(c2,7); int st2=-1; int rp3=amni_linux_proc_reap(pp,&st2); int zbad=amni_linux_proc_set_zombie(9999,1);
    if(rp2!=-1||zr2!=0||rp3!=c2||st2!=7||zbad!=-1||amni_linux_proc_count()!=1){printf("FAIL proc lifecycle (rp2=%d rp3=%d st2=%d zbad=%d count=%d)\n",rp2,rp3,st2,zbad,amni_linux_proc_count());ok=0;}else printf("PASS proc lifecycle (2nd reap -1; reap child2 by ppid; unknown-pid zombie -1; only parent live)\n");
    amni_linux_proc_reset();
    if(amni_linux_proc_count()!=0||amni_linux_proc_find(pp)!=-1){printf("FAIL proc reset (count=%d)\n",amni_linux_proc_count());ok=0;}else printf("PASS proc reset clears the table\n");
    amni_linux_proc_reset();
    int64_t fkr=amni_linux_dispatch(57,0,0,0,0,0,0); int cntf=amni_linux_proc_count();
    int64_t exr=amni_linux_dispatch(60,9,0,0,0,0,0);
    int wst3=-1; int64_t wr3=amni_linux_dispatch(61,0,(uint64_t)(uintptr_t)&wst3,0,0,0,0); int cnta=amni_linux_proc_count();
    if(fkr!=0||cntf!=1||exr<=0||wr3!=exr||((wst3>>8)&0xff)!=9||cnta!=0){printf("FAIL fork-dispatch table (fkr=%lld cntf=%d exr=%lld wr3=%lld st=%x cnta=%d)\n",(long long)fkr,cntf,(long long)exr,(long long)wr3,wst3,cnta);ok=0;}else printf("PASS fork(57)/exit(60)/wait4(61) dispatch drives g_lx_proc (populate->zombie->reap); vfork return semantics unchanged\n");
    amni_linux_proc_reset();
    amni_linux_dispatch(57,0,0,0,0,0,0); int64_t e1=amni_linux_dispatch(60,3,0,0,0,0,0); int ms1=-1; int64_t r1=amni_linux_dispatch(61,0,(uint64_t)(uintptr_t)&ms1,0,0,0,0);
    amni_linux_dispatch(57,0,0,0,0,0,0); int64_t e2=amni_linux_dispatch(60,5,0,0,0,0,0); int ms2=-1; int64_t r2=amni_linux_dispatch(61,0,(uint64_t)(uintptr_t)&ms2,0,0,0,0);
    if(e1<=0||r1!=e1||((ms1>>8)&0xff)!=3||e2<=0||r2!=e2||((ms2>>8)&0xff)!=5||e2==e1||amni_linux_proc_count()!=0){printf("FAIL multi-fork dispatch (e1=%lld r1=%lld s1=%x e2=%lld r2=%lld s2=%x)\n",(long long)e1,(long long)r1,ms1,(long long)e2,(long long)r2,ms2);ok=0;}else printf("PASS multi-fork dispatch: two sequential children reaped by ppid (distinct pids, statuses 3 then 5, table empties)\n");
    printf(ok?"\nALL LINUXABI TESTS PASS (Linux syscall dispatch routing -- broadened)\n":"\nFAILED\n");
    return ok?0:1;
}
