static long lsys0(long n){long r;__asm__ volatile("syscall":"=a"(r):"a"(n):"rcx","r11","memory");return r;}
static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static volatile int g_pg=1000;
static const char OKC[]="forkcow3-prog-17 concurrent-isolated\n";
static const char BAD[]="forkcow3-prog-BAD\n";
void _start(void){long pid=lsys0(57);if(pid==0){for(int i=0;i<3;i++){g_pg+=1;lsys0(24);}lsys3(60,9,0,0);__builtin_unreachable();}for(int i=0;i<3;i++){g_pg+=10;lsys0(24);}int st=0;long w=lsys3(61,pid,(long)&st,0);int ok=(w==pid)&&(((st>>8)&0xff)==9)&&(g_pg==1030);lsys3(1,1,(long)(ok?OKC:BAD),ok?(long)sizeof(OKC)-1:(long)sizeof(BAD)-1);lsys3(60,ok?0:1,0,0);__builtin_unreachable();}
