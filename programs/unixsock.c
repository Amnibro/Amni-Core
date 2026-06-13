static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static int eq(const char*a,const char*b,int n){for(int i=0;i<n;i++)if(a[i]!=b[i])return 0;return 1;}
static const char PATH[]="/tmp/amni-x17.sock";
static const char PING[]="ping-17";
static const char PONG[]="pong-17";
static const char OK[]="unixsock-ok-17 named-socket bind-listen-connect-accept\n";
static const char BAD[]="unixsock-BAD\n";
void _start(void){
    char sa[110];for(int i=0;i<110;i++)sa[i]=0;sa[0]=1;int pl=0;while(PATH[pl]){sa[2+pl]=PATH[pl];pl++;}
    long alen=2+pl+1;
    long ls=lsys3(41,1,1,0);
    long bd=lsys3(49,ls,(long)sa,alen);
    long li=lsys3(50,ls,4,0);
    long cs=lsys3(41,1,1,0);
    long cn=lsys3(42,cs,(long)sa,alen);
    long ac=lsys3(43,ls,0,0);
    char b1[8]={0},b2[8]={0};
    long w1=lsys3(1,cs,(long)PING,7);
    long r1=lsys3(0,ac,(long)b1,7);
    long w2=lsys3(1,ac,(long)PONG,7);
    long r2=lsys3(0,cs,(long)b2,7);
    int ok=(ls>=0)&&(bd==0)&&(li==0)&&(cs>=0)&&(cn==0)&&(ac>=0)&&(w1==7)&&(r1==7)&&eq(b1,PING,7)&&(w2==7)&&(r2==7)&&eq(b2,PONG,7);
    lsys3(1,1,(long)(ok?OK:BAD),(long)(ok?sizeof(OK)-1:sizeof(BAD)-1));
    lsys3(60,ok?0:1,0,0);
    __builtin_unreachable();
}
