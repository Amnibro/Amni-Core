static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static int fds[2];
static char buf[40];
static const char MSG[]="dupwrite-17\n";
static const char OKC[]="dupwrite-ok-17 stdout-redirected-to-pipe\n";
static const char BAD[]="dupwrite-BAD\n";
void _start(void){lsys3(22,(long)fds,0,0);lsys3(33,(long)fds[1],1,0);lsys3(1,1,(long)MSG,12);long n=lsys3(0,(long)fds[0],(long)buf,40);int ok=(n>=12)&&buf[0]=='d'&&buf[3]=='w'&&buf[9]=='1'&&buf[10]=='7';lsys3(1,2,(long)(ok?OKC:BAD),ok?(long)sizeof(OKC)-1:(long)sizeof(BAD)-1);lsys3(60,ok?0:1,0,0);__builtin_unreachable();}
