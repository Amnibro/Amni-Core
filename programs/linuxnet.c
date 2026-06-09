typedef unsigned long u64;
static long sc3(long n, long a, long b, long c){ long r; __asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory"); return r; }
static long sc1(long n, long a){ long r; __asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a):"rcx","r11","memory"); return r; }
static u64 slen(const char* s){ u64 n=0; while(s[n]) n++; return n; }
static void out(const char* s){ sc3(1, 1, (long)s, (long)slen(s)); }
static void outd(long v){ char b[24]; int i=22; b[23]=0; int neg=v<0; unsigned long u=neg?(unsigned long)(-v):(unsigned long)v; if(!u) b[i--]='0'; while(u){ b[i--]=(char)('0'+(u%10)); u/=10; } if(neg) b[i--]='-'; out(b+i+1); }
void _start(void){
    out("linuxnet: socket(AF_INET, SOCK_STREAM)...\n");
    long fd = sc3(41, 2, 1, 0);
    out("linuxnet: socket() -> fd "); outd(fd); out("\n");
    unsigned char sa[16]; for(int i=0;i<16;i++) sa[i]=0;
    sa[0]=2; sa[1]=0; sa[2]=0; sa[3]=80; sa[4]=10; sa[5]=0; sa[6]=2; sa[7]=2;
    long c = sc3(42, fd, (long)sa, 16);
    out("linuxnet: connect(10.0.2.2:80) -> "); outd(c); out("\n");
    out("linuxnet: socket layer up (socket fd + sockaddr parse); TCP connect/pump is the next rung\n");
    sc1(60, 0);
}
