static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static long lsys6(long n,long a,long b,long c,long d,long e,long f){long r;register long r10 __asm__("r10")=d;register long r8 __asm__("r8")=e;register long r9 __asm__("r9")=f;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c),"r"(r10),"r"(r8),"r"(r9):"rcx","r11","memory");return r;}
static const char NM[]="shm";
static const char OK[]="shmtest-ok-17\n";
static const char BAD[]="shmtest-BAD\n";
void _start(void){long fd=lsys3(319,(long)NM,0,0);long t=(fd>=0)?lsys3(77,fd,4096,0):-1;unsigned char* A=(fd>=0&&t==0)?(unsigned char*)lsys6(9,0,4096,3,1,fd,0):0;int okA=A&&((unsigned long)A<(unsigned long)-4095);if(okA){A[0]=17;A[1000]=42;A[4095]=99;}unsigned char* B=okA?(unsigned char*)lsys6(9,0,4096,3,1,fd,0):0;int okB=B&&((unsigned long)B<(unsigned long)-4095);int ok=(fd>=0)&&(t==0)&&okA&&okB&&B[0]==17&&B[1000]==42&&B[4095]==99;lsys3(1,1,(long)(ok?OK:BAD),(long)(ok?sizeof(OK)-1:sizeof(BAD)-1));lsys3(60,ok?0:1,0,0);__builtin_unreachable();}
