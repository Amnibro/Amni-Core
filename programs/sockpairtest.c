static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static long lsys4(long n,long a,long b,long c,long d){long r;register long r10 __asm__("r10")=d;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c),"r"(r10):"rcx","r11","memory");return r;}
static int eq(const char*a,const char*b,int n){for(int i=0;i<n;i++)if(a[i]!=b[i])return 0;return 1;}
static const char PING[]="ping-17";
static const char PONG[]="pong-17";
static const char OK[]="sockpair-ok-17\n";
static const char BAD[]="sockpair-BAD\n";
void _start(void){int sv[2]={-1,-1};long r=lsys4(53,1,1,0,(long)sv);char b1[8]={0},b2[8]={0};long w1=(r==0)?lsys3(1,sv[0],(long)PING,7):-1;long r1=(r==0)?lsys3(0,sv[1],(long)b1,7):-1;long w2=(r==0)?lsys3(1,sv[1],(long)PONG,7):-1;long r2=(r==0)?lsys3(0,sv[0],(long)b2,7):-1;int ok=(r==0)&&(w1==7)&&(r1==7)&&eq(b1,PING,7)&&(w2==7)&&(r2==7)&&eq(b2,PONG,7);lsys3(1,1,(long)(ok?OK:BAD),(long)(ok?sizeof(OK)-1:sizeof(BAD)-1));lsys3(60,ok?0:1,0,0);__builtin_unreachable();}
