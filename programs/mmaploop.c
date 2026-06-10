static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static long lsys6(long n,long a,long b,long c,long d,long e,long f){long r;register long r10 __asm__("r10")=d;register long r8 __asm__("r8")=e;register long r9 __asm__("r9")=f;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c),"r"(r10),"r"(r8),"r"(r9):"rcx","r11","memory");return r;}
static const char OK[]="mmaploop-ok-17\n";
static const char BAD[]="mmaploop-BAD\n";
void _start(void){long len=268435456L;int ok=1;for(int i=0;i<20;i++){long m=lsys6(9,0,len,3,0x22,-1,0);if((unsigned long)m>=(unsigned long)-4095){ok=0;break;}*(volatile char*)m=17;*(volatile char*)(m+len-1)=17;lsys6(11,m,len,0,0,0,0);}lsys3(1,1,(long)(ok?OK:BAD),(long)(ok?sizeof(OK)-1:sizeof(BAD)-1));lsys3(60,ok?0:1,0,0);__builtin_unreachable();}
