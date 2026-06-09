typedef unsigned long u64;
static long sc1(long n,long a){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a):"rcx","r11","memory");return r;}
static long sc3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static long sc4(long n,long a,long b,long c,long d){long r;register long r10 __asm__("r10")=d;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c),"r"(r10):"rcx","r11","memory");return r;}
static long sc6(long n,long a,long b,long c,long d,long e,long f){long r;register long r10 __asm__("r10")=d;register long r8 __asm__("r8")=e;register long r9 __asm__("r9")=f;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c),"r"(r10),"r"(r8),"r"(r9):"rcx","r11","memory");return r;}
static u64 slen(const char*s){u64 n=0;while(s[n])n++;return n;}
static void out(const char*s){sc3(1,1,(long)s,(long)slen(s));}
static void outd(long v){char b[24];int i=22;b[23]=0;int neg=v<0;unsigned long u=neg?(unsigned long)(-v):(unsigned long)v;if(!u)b[i--]='0';while(u){b[i--]=(char)('0'+(u%10));u/=10;}if(neg)b[i--]='-';out(b+i+1);}
static int gMissing=0,gTotal=0;
static long probe(const char*name,long ret){gTotal++;out("linuxgap:  ");out(name);out(" -> ");outd(ret);if(ret==-38){gMissing++;out("  [MISSING/ENOSYS]");}else out("  [ok]");out("\n");return ret;}
void _start(void){
out("linuxgap: probing the syscall sequence real Node/libuv hits at startup\n");
u64 ts[2]={0,0};
probe("clock_gettime(MONOTONIC)",sc3(228,1,(long)ts,0));
probe("clock_gettime(REALTIME)",sc3(228,0,(long)ts,0));
unsigned char rnd[16];
probe("getrandom",sc3(318,(long)rnd,16,0));
probe("eventfd2",sc3(290,0,0,0));
long ep=probe("epoll_create1",sc1(291,0));
long pf[2]={0,0};
probe("pipe2",sc3(293,(long)pf,0,0));
long tfd=probe("timerfd_create(MONOTONIC)",sc3(283,1,0,0));
u64 its[4]={0,0,0,10000000};
probe("timerfd_settime",sc4(286,tfd,0,(long)its,0));
u64 mask=0;
probe("signalfd4",sc4(289,-1,(long)&mask,8,0));
char nm[16]="amni-node";
probe("prctl(PR_SET_NAME)",sc3(157,15,(long)nm,0));
u64 rl[3]={0,0,0};
probe("set_robust_list",sc3(273,(long)rl,24,0));
probe("rt_sigprocmask",sc4(14,0,0,0,0));
u64 fw=0;
probe("futex(WAKE)",sc3(202,(long)&fw,1,1));
probe("madvise",sc3(28,0,0,0));
long m=probe("mmap(1MB anon)",sc6(9,0,1048576,3,0x22,-1,0));
out("linuxgap: ---- summary: ");outd(gMissing);out(" MISSING of ");outd(gTotal);out(" probed ----\n");
out("linuxgap: now proving the NEW timerfd actually fires THROUGH epoll...\n");
if(tfd<0||ep<0){out("linuxgap: timerfd/epoll unavailable, skipping demo\n");sc1(60,1);}
unsigned char ev[12];ev[0]=1;ev[1]=0;ev[2]=0;ev[3]=0;for(int b=0;b<8;b++)ev[4+b]=(unsigned char)((unsigned long)tfd>>(b*8));
sc4(233,ep,1,tfd,(long)ev);
long spins=0,fired=0;
for(long r=0;r<5000000;r++){unsigned char evs[8*12];long ne=sc4(232,ep,(long)evs,8,0);spins++;if(ne>0){fired=1;break;}}
if(fired){u64 expirations=0;long rr=sc3(0,tfd,(long)&expirations,8);out("linuxgap: timerfd FIRED through epoll after ");outd(spins);out(" epoll_wait spins; read()->");outd(rr);out(" bytes, expirations=");outd((long)expirations);out("\n");out("linuxgap: TIMERFD + EPOLL WORK -- a libuv timer primitive is live!\n");(void)m;sc1(60,0);}
out("linuxgap: timerfd did NOT fire within budget\n");
sc1(60,2);
}
