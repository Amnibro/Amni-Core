static long sysc(long n,long a,long b,long c,long d,long e,long f){ long r; register long r10 asm("r10")=d; register long r8 asm("r8")=e; register long r9 asm("r9")=f; __asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c),"r"(r10),"r"(r8),"r"(r9):"rcx","r11","memory"); return r; }
static void sw(const char* m){ int n=0; while(m[n])n++; sysc(1,1,(long)m,n,0,0,0); }
void _start(void){
    long sz=128L*1024*1024;
    long p=sysc(9,0,sz,3,0x22,-1,0);
    if(p<=0||(unsigned long)p>(unsigned long)-4096){ sw("MMAP-FAIL\n"); sysc(60,1,0,0,0,0,0); }
    unsigned char* m=(unsigned char*)p;
    long np=sz/4096;
    for(long i=0;i<np;i++) m[i*4096]=(unsigned char)((i*7+3)&0xff);
    int ok=1;
    for(long i=0;i<np;i++) if(m[i*4096]!=(unsigned char)((i*7+3)&0xff)){ ok=0; break; }
    sw(ok?"MMAP-128M-OK\n":"MMAP-128M-BAD\n");
    sysc(60,ok?0:2,0,0,0,0,0);
}
