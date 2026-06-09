static long s1(long n,long a){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a):"rcx","r11","memory");return r;}
static long s3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static void w(const char*s){long n=0;while(s[n])n++;s3(1,1,(long)s,n);}
void _start(void){
    long cur=s1(12,0);
    long nb=s1(12,cur+4096);
    long ap=s3(158,0x1002,0x600000,0);
    long ts[2]={0,0}; long ck=s3(228,0,(long)ts,0);
    unsigned char rnd[8]; for(int i=0;i<8;i++)rnd[i]=0; long gr=s3(318,(long)rnd,8,0);
    int rndok=0; for(int i=0;i<8;i++)if(rnd[i])rndok=1;
    int ok=(nb>cur)&&(ap==0)&&(ck==0)&&((ts[0]|ts[1])!=0)&&(gr==8)&&rndok;
    w(ok?"linuxhello2: brk+arch_prctl+clock_gettime+getrandom ALL OK\n":"linuxhello2: SOME NEW SYSCALLS FAILED\n");
    s1(60,0);
    __builtin_unreachable();
}
