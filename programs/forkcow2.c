static long lsys0(long n){long r;__asm__ volatile("syscall":"=a"(r):"a"(n):"rcx","r11","memory");return r;}
static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static volatile int g_mark=11;
static const char ISO[]="forkcow2-prog-17 isolated\n";
static const char SHR[]="forkcow2-prog-17 shared\n";
static const char BAD[]="forkcow2-prog-BAD\n";
void _start(void){long p1=lsys0(57);if(p1==0){g_mark=101;lsys3(60,3,0,0);__builtin_unreachable();}int s1=0;long w1=lsys3(61,p1,(long)&s1,0);long p2=lsys0(57);if(p2==0){g_mark=102;lsys3(60,5,0,0);__builtin_unreachable();}int s2=0;long w2=lsys3(61,p2,(long)&s2,0);int ok=(w1==p1)&&(((s1>>8)&0xff)==3)&&(w2==p2)&&(((s2>>8)&0xff)==5)&&(p2!=p1);int iso=(g_mark==11);const char* msg=!ok?BAD:(iso?ISO:SHR);long len=!ok?(long)sizeof(BAD)-1:(iso?(long)sizeof(ISO)-1:(long)sizeof(SHR)-1);lsys3(1,1,(long)msg,len);lsys3(60,(ok&&iso)?0:1,0,0);__builtin_unreachable();}
