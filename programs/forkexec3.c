static long lsys0(long n){long r;__asm__ volatile("syscall":"=a"(r):"a"(n):"rcx","r11","memory");return r;}
static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static const char P[]="/dynhello";
static const char OK[]="forkexec3-prog-17 launched\n";
static const char BAD[]="forkexec3-prog-BAD\n";
void _start(void){long pid=lsys0(57);if(pid==0){char* av[2];av[0]=(char*)P;av[1]=0;lsys3(59,(long)P,(long)av,0);lsys3(60,127,0,0);__builtin_unreachable();}int st=0;long w=lsys3(61,pid,(long)&st,0);int ok=(w==pid)&&(((st>>8)&0xff)==0);lsys3(1,1,(long)(ok?OK:BAD),ok?(long)sizeof(OK)-1:(long)sizeof(BAD)-1);lsys3(60,ok?0:1,0,0);__builtin_unreachable();}
