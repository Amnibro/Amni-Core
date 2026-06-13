static long lsys0(long n){long r;__asm__ volatile("syscall":"=a"(r):"a"(n):"rcx","r11","memory");return r;}
static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static int eq(const char*a,const char*b,int n){for(int i=0;i<n;i++)if(a[i]!=b[i])return 0;return 1;}
static const char PATH[]="/tmp/amni-x17.sock";
static const char PING[]="ping-17";
static const char OKC[]="unixsockc-ok-17 two-procs-rendezvous-by-name\n";
static const char BAD[]="unixsockc-BAD\n";
void _start(void){
    char sa[110];for(int i=0;i<110;i++)sa[i]=0;sa[0]=1;int pl=0;while(PATH[pl]){sa[2+pl]=PATH[pl];pl++;}
    long alen=2+pl+1;
    long ls=lsys3(41,1,1,0);
    long bd=lsys3(49,ls,(long)sa,alen);
    long li=lsys3(50,ls,4,0);
    long pid=lsys0(57);
    if(pid==0){long cs=lsys3(41,1,1,0);long cn=lsys3(42,cs,(long)sa,alen);long w=(cn==0)?lsys3(1,cs,(long)PING,7):-1;lsys3(60,(w==7)?7:8,0,0);__builtin_unreachable();}
    long ac=lsys3(43,ls,0,0);
    char b1[8]={0};
    long r1=(ac>=0)?lsys3(0,ac,(long)b1,7):-1;
    int st=0;long wr=lsys3(61,pid,(long)&st,0);int cok=(wr==pid)&&(((st>>8)&0xff)==7);
    int ok=(ls>=0)&&(bd==0)&&(li==0)&&(ac>=0)&&(r1==7)&&eq(b1,PING,7)&&cok;
    lsys3(1,1,(long)(ok?OKC:BAD),ok?(long)sizeof(OKC)-1:(long)sizeof(BAD)-1);
    lsys3(60,ok?0:1,0,0);
    __builtin_unreachable();
}
