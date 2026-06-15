static long sysc(long n,long a,long b,long c){ long r; __asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory"); return r; }
static int slen(const char* s){ int n=0; while(s[n])n++; return n; }
static void w(const char* s){ sysc(1,1,(long)s,slen(s)); }
__attribute__((used)) static void real_start(long* sp){
    long argc=sp[0];
    char** argv=(char**)(sp+1);
    char nb[2]; nb[0]=(char)('0'+(argc%10)); nb[1]='\n';
    w("ARGC="); sysc(1,1,(long)nb,2);
    for(long i=0;i<argc&&i<8;i++){ w("ARGV="); w(argv[i]); w("\n"); }
    sysc(60,(int)argc,0,0);
}
__attribute__((naked)) void _start(void){ __asm__ volatile("mov %rsp,%rdi; and $-16,%rsp; call real_start"); }
