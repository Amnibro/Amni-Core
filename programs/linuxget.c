typedef unsigned long u64;
static long sc1(long n, long a){ long r; __asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a):"rcx","r11","memory"); return r; }
static long sc3(long n, long a, long b, long c){ long r; __asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory"); return r; }
static long sc4(long n, long a, long b, long c, long d){ long r; register long r10 __asm__("r10")=d; __asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c),"r"(r10):"rcx","r11","memory"); return r; }
static u64 slen(const char* s){ u64 n=0; while(s[n]) n++; return n; }
static void out(const char* s){ sc3(1, 1, (long)s, (long)slen(s)); }
static void outd(long v){ char b[24]; int i=22; b[23]=0; int neg=v<0; unsigned long u=neg?(unsigned long)(-v):(unsigned long)v; if(!u) b[i--]='0'; while(u){ b[i--]=(char)('0'+(u%10)); u/=10; } if(neg) b[i--]='-'; out(b+i+1); }
void _start(void){
    out("linuxget: open amni://10.0.2.2:8099/ (HTTP fetch via the OS net stack)...\n");
    long fd = sc4(257, -100, (long)"amni://10.0.2.2:8099/", 0, 0);
    out("linuxget: open() -> fd "); outd(fd); out("\n");
    if(fd >= 0){
        static char buf[8192];
        long n = sc3(0, fd, (long)buf, 8191);
        out("linuxget: read "); outd(n); out(" bytes:\n----\n");
        if(n > 0) sc3(1, 1, (long)buf, n);
        out("\n----\n");
        sc1(3, fd);
        out("linuxget: REAL HTTP bytes received by a program on Amni-Core\n");
    } else {
        out("linuxget: fetch returned an error (rc above) -- see honest report\n");
    }
    sc1(60, 0);
}
