static long lsys2(long n,long a,long b){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b):"rcx","r11","memory");return r;}
static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static const char F1[]="/exectest";
static const char F2[]="/zzznope17absent";
static const char OK[]="accesstest-ok-17\n";
static const char BAD[]="accesstest-BAD\n";
void _start(void){long r1=lsys2(21,(long)F1,0);long r2=lsys2(21,(long)F2,0);int ok=(r1==0)&&(r2<0);lsys3(1,1,(long)(ok?OK:BAD),ok?(long)sizeof(OK)-1:(long)sizeof(BAD)-1);lsys3(60,ok?0:1,0,0);__builtin_unreachable();}
