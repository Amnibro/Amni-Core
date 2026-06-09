static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static const char MSG[]="Hello from a REAL Linux ELF on Amni-Core\n";
void _start(void){lsys3(1,1,(long)MSG,(long)(sizeof(MSG)-1));lsys3(60,0,0,0);__builtin_unreachable();}
