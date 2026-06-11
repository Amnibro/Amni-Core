typedef unsigned long u64;
static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static const char TAG[]="exectest2-arg=";
static const char NL[]="\n";
void lstart2(u64* sp){u64 argc=sp[0];char** argv=(char**)(sp+1);lsys3(1,1,(long)TAG,(long)sizeof(TAG)-1);(argc>1&&argv[1])?({const char* a=argv[1];long n=0;while(a[n])n++;lsys3(1,1,(long)a,n);0;}):0;lsys3(1,1,(long)NL,1);lsys3(60,0,0,0);}
__asm__(".text\n.globl _start\n_start:\n\tmovq %rsp,%rdi\n\txorq %rbp,%rbp\n\tcall lstart2\n\thlt\n");
