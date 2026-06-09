typedef unsigned long u64;
static long sc1(long n,long a){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a):"rcx","r11","memory");return r;}
static long sc3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static u64 slen(const char* s){u64 n=0;while(s[n])n++;return n;}
static void out(const char* s){sc3(1,1,(long)s,(long)slen(s));}
struct iov{const void* b;u64 l;};
void _start(void){
    const char* s0="linuxwritev: ";const char* s1="writev gathers ";const char* s2="3 iovecs into 1 write\n";
    struct iov v[3]={{s0,slen(s0)},{s1,slen(s1)},{s2,slen(s2)}};
    long w=sc3(20,1,(long)v,3);
    long total=(long)(slen(s0)+slen(s1)+slen(s2));
    static char st[144];for(int i=0;i<144;i++)st[i]=0;
    sc3(5,1,(long)st,0);
    unsigned mode=*(unsigned*)(void*)(st+24);
    static long req[2]={0,1000};
    long ns=sc3(35,(long)req,0,0);
    out(w==total&&mode==0x2000u&&ns==0?"linuxwritev: writev+fstat+nanosleep ALL OK\n":"linuxwritev: CHECK FAILED\n");
    sc1(60,0);
}
