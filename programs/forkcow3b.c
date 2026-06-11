static long lsys0(long n){long r;__asm__ volatile("syscall":"=a"(r):"a"(n):"rcx","r11","memory");return r;}
static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static volatile int g_pg=1000;
static const char OKC[]="forkcow3b-2kids-17 both-concurrent-isolated\n";
static const char BAD[]="forkcow3b-BAD\n";
void _start(void){long a=lsys0(57);if(a==0){for(int i=0;i<2;i++){g_pg+=1;lsys0(24);}lsys3(60,5,0,0);__builtin_unreachable();}long b=lsys0(57);if(b==0){for(int i=0;i<2;i++){g_pg+=1;lsys0(24);}lsys3(60,6,0,0);__builtin_unreachable();}g_pg+=100;int s1=0,s2=0;long w1=lsys3(61,-1,(long)&s1,0);long w2=lsys3(61,-1,(long)&s2,0);int t1=(s1>>8)&0xff,t2=(s2>>8)&0xff;int ok=(w1>0)&&(w2>0)&&(w1!=w2)&&((t1+t2)==11)&&(g_pg==1100);lsys3(1,1,(long)(ok?OKC:BAD),ok?(long)sizeof(OKC)-1:(long)sizeof(BAD)-1);lsys3(60,ok?0:1,0,0);__builtin_unreachable();}
