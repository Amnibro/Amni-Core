static long lsys0(long n){long r;__asm__ volatile("syscall":"=a"(r):"a"(n):"rcx","r11","memory");return r;}
static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static volatile int g_mark=22;
static const char ISO[]="coforked-prog-17 isolated\n";
static const char SHR[]="coforked-prog-17 shared\n";
static const char BAD[]="coforked-prog-BAD\n";
void _start(void){long pid=lsys0(57);if(pid==0){g_mark=99;lsys3(60,7,0,0);__builtin_unreachable();}int st=0;long w=lsys3(61,pid,(long)&st,0);int statusok=(w==pid)&&(((st>>8)&0xff)==7);const char* msg=!statusok?BAD:(g_mark==22?ISO:SHR);long len=!statusok?(long)sizeof(BAD)-1:(g_mark==22?(long)sizeof(ISO)-1:(long)sizeof(SHR)-1);lsys3(1,1,(long)msg,len);lsys3(60,statusok?0:1,0,0);__builtin_unreachable();}
