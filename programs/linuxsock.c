typedef unsigned long u64;
static long sc3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static long sc1(long n,long a){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a):"rcx","r11","memory");return r;}
static u64 slen(const char*s){u64 n=0;while(s[n])n++;return n;}
static void out(const char*s){sc3(1,1,(long)s,(long)slen(s));}
static void outd(long v){char b[24];int i=22;b[23]=0;int neg=v<0;unsigned long u=neg?(unsigned long)(-v):(unsigned long)v;if(!u)b[i--]='0';while(u){b[i--]=(char)('0'+(u%10));u/=10;}if(neg)b[i--]='-';out(b+i+1);}
void _start(void){
out("linuxsock: socket(AF_INET, SOCK_STREAM)...\n");
long fd=sc3(41,2,1,0);
out("linuxsock: socket() -> fd ");outd(fd);out("\n");
if(fd<0){out("linuxsock: socket FAILED\n");sc1(60,1);}
unsigned char sa[16];for(int i=0;i<16;i++)sa[i]=0;
sa[0]=2;sa[2]=(8099>>8)&0xff;sa[3]=8099&0xff;sa[4]=10;sa[5]=0;sa[6]=2;sa[7]=2;
out("linuxsock: connect(10.0.2.2:8099) via RAW POSIX socket...\n");
long c=sc3(42,fd,(long)sa,16);
out("linuxsock: connect() -> ");outd(c);out("\n");
if(c<0){out("linuxsock: connect FAILED (network down? run dhcp)\n");sc1(60,2);}
const char*req="GET / HTTP/1.0\r\nHost: amni\r\nConnection: close\r\n\r\n";
long s=sc3(44,fd,(long)req,(long)slen(req));
out("linuxsock: send() -> ");outd(s);out(" bytes; recv()...\n");
char buf[2048];long total=0;
for(int k=0;k<64;k++){long n=sc3(45,fd,(long)buf,2047);if(n<=0)break;buf[n]=0;out(buf);total+=n;if(total>1400)break;}
out("\nlinuxsock: received ");outd(total);out(" bytes over a RAW POSIX socket (socket/connect/send/recv). close+exit 0\n");
sc1(3,fd);
sc1(60,0);
}
