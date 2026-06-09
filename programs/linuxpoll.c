typedef unsigned long u64;
static long sc1(long n,long a){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a):"rcx","r11","memory");return r;}
static long sc3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static long sc4(long n,long a,long b,long c,long d){long r;register long r10 __asm__("r10")=d;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c),"r"(r10):"rcx","r11","memory");return r;}
static u64 slen(const char*s){u64 n=0;while(s[n])n++;return n;}
static void out(const char*s){sc3(1,1,(long)s,(long)slen(s));}
static void outd(long v){char b[24];int i=22;b[23]=0;int neg=v<0;unsigned long u=neg?(unsigned long)(-v):(unsigned long)v;if(!u)b[i--]='0';while(u){b[i--]=(char)('0'+(u%10));u/=10;}if(neg)b[i--]='-';out(b+i+1);}
static void mksa(unsigned char*sa){for(int i=0;i<16;i++)sa[i]=0;sa[0]=2;sa[2]=(8099>>8)&0xff;sa[3]=8099&0xff;sa[4]=10;sa[5]=0;sa[6]=2;sa[7]=2;}
static void evset(unsigned char*e,long fd){e[0]=1;e[1]=0;e[2]=0;e[3]=0;for(int b=0;b<8;b++)e[4+b]=(unsigned char)((unsigned long)fd>>(b*8));}
void _start(void){
out("linuxpoll: libuv-readiness -- multi-socket + non-blocking + epoll-on-socket\n");
long fdA=sc3(41,2,0x801,0);
long fdB=sc3(41,2,0x801,0);
out("linuxpoll: 2 non-blocking sockets (SOCK_NONBLOCK) fdA=");outd(fdA);out(" fdB=");outd(fdB);out("\n");
if(fdA<0||fdB<0){out("linuxpoll: socket FAILED\n");sc1(60,1);}
long ep=sc1(291,0);
out("linuxpoll: epoll_create1 -> ");outd(ep);out("\n");
if(ep<0){out("linuxpoll: epoll FAILED\n");sc1(60,2);}
unsigned char eva[12],evb[12];evset(eva,fdA);evset(evb,fdB);
long ra=sc4(233,ep,1,fdA,(long)eva);
long rb=sc4(233,ep,1,fdB,(long)evb);
out("linuxpoll: epoll_ctl ADD (EPOLLIN) fdA->");outd(ra);out(" fdB->");outd(rb);out("\n");
unsigned char sa[16];mksa(sa);
long cA=sc3(42,fdA,(long)sa,16);
long cB=sc3(42,fdB,(long)sa,16);
out("linuxpoll: connect 10.0.2.2:8099 fdA->");outd(cA);out(" fdB->");outd(cB);out("\n");
if(cA<0||cB<0){out("linuxpoll: connect FAILED (run dhcp?)\n");sc1(60,3);}
const char*req="GET / HTTP/1.0\r\nHost: amni\r\nConnection: close\r\n\r\n";
long sA=sc3(44,fdA,(long)req,(long)slen(req));
long sB=sc3(44,fdB,(long)req,(long)slen(req));
out("linuxpoll: sent GET on both (");outd(sA);out(",");outd(sB);out(" bytes)\n");
char buf[1200];
long e0=sc3(45,fdA,(long)buf,256);
out("linuxpoll: immediate non-blocking recv(fdA) -> ");outd(e0);
int eagain=(e0==-11);
if(eagain)out(" == -EAGAIN (NON-BLOCKING WORKS: no data yet, did NOT block)\n");else out(" (data already arrived)\n");
long totalA=(e0>0)?e0:0,totalB=0;int doneA=0,doneB=0,fired=0;
for(int r=0;r<300&&!(doneA&&doneB);r++){
unsigned char evs[8*12];
long ne=sc4(232,ep,(long)evs,8,50);
if(ne>0){fired+=(int)ne;
for(long j=0;j<ne;j++){unsigned char*e=evs+j*12;long dfd=0;for(int b=0;b<4;b++)dfd|=((long)e[4+b])<<(b*8);
long n=sc3(45,dfd,(long)buf,1024);
if(dfd==fdA){if(n>0)totalA+=n;else if(n==0)doneA=1;}else if(dfd==fdB){if(n>0)totalB+=n;else if(n==0)doneB=1;}}}
}
out("linuxpoll: epoll reported EPOLLIN ");outd(fired);out(" times across both sockets\n");
out("linuxpoll: fdA received ");outd(totalA);out(" bytes; fdB received ");outd(totalB);out(" bytes\n");
sc1(3,fdA);sc1(3,fdB);sc1(3,ep);
int ok=(totalA>0&&totalB>0);
if(ok)out("linuxpoll: 2 CONCURRENT NON-BLOCKING SOCKETS DRIVEN BY EPOLL -- LIBUV-READY!\n");else out("linuxpoll: INCOMPLETE (see byte counts)\n");
sc1(60,ok?0:4);
}
