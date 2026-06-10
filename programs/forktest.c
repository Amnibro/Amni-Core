static long lsys0(long n){long r;__asm__ volatile("syscall":"=a"(r):"a"(n):"rcx","r11","memory");return r;}
static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static const char C[]="forktest-child-17\n";
static const char P[]="forktest-parent-17\n";
static const char B[]="forktest-BAD\n";
void _start(void){long pid=lsys0(57);if(pid==0){lsys3(1,1,(long)C,sizeof(C)-1);lsys3(60,17,0,0);__builtin_unreachable();}int st=0;long w=lsys3(61,pid,(long)&st,0);int ok=(w==pid)&&(((st>>8)&0xff)==17);lsys3(1,1,(long)(ok?P:B),(long)(ok?sizeof(P)-1:sizeof(B)-1));lsys3(60,ok?0:1,0,0);__builtin_unreachable();}
