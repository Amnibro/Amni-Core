typedef unsigned long u64;
static long sc1(long n,long a){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a):"rcx","r11","memory");return r;}
static long sc3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static long sc6(long n,long a,long b,long c,long d,long e,long f){long r;register long r10 __asm__("r10")=d;register long r8 __asm__("r8")=e;register long r9 __asm__("r9")=f;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c),"r"(r10),"r"(r8),"r"(r9):"rcx","r11","memory");return r;}
static u64 slen(const char*s){u64 n=0;while(s[n])n++;return n;}
static void out(const char*s){sc3(1,1,(long)s,(long)slen(s));}
static void outd(long v){char b[24];int i=22;b[23]=0;int neg=v<0;unsigned long u=neg?(unsigned long)(-v):(unsigned long)v;if(!u)b[i--]='0';while(u){b[i--]=(char)('0'+(u%10));u/=10;}if(neg)b[i--]='-';out(b+i+1);}
static void hex2(unsigned c){const char*h="0123456789abcdef";char b[3];b[0]=h[(c>>4)&15];b[1]=h[c&15];b[2]=' ';sc3(1,1,(long)b,3);}
static void probe(const char*path){
out("linuxopen: open(");out(path);out(") -> ");
long fd=sc3(2,(long)path,0,0);
outd(fd);out("\n");
if(fd<0)return;
unsigned char st[160];for(int i=0;i<160;i++)st[i]=0;long fr=sc3(5,fd,(long)st,0);long sz=*(long*)(st+48);
out("  fstat rc=");outd(fr);out(" size=");outd(sz);out("\n");
unsigned char hd[16];long rr=sc3(0,fd,(long)hd,16);
out("  read16 rc=");outd(rr);out(" magic=");for(int i=0;i<4&&i<rr;i++)hex2(hd[i]);out("\n");
long m=sc6(9,0,4096,1,2,fd,0);
out("  mmap rc=");outd(m);if(m>0){out(" mapmagic=");unsigned char*p=(unsigned char*)m;for(int i=0;i<4;i++)hex2(p[i]);}out("\n");
long ml=(sz+4095)&~4095L;
long fm=sc6(9,0,ml,3,2,fd,0);
out("  fullmmap(len=");outd(ml);out(") rc=");outd(fm);if(fm>0){out(" magic=");unsigned char*p=(unsigned char*)fm;for(int i=0;i<4;i++)hex2(p[i]);}out("\n");
if(fm>0){long mf=sc6(9,fm+4096,4096,3,2|16,fd,4096);out("  MAP_FIXED(base+4096) rc=");outd(mf);out(" want=");outd(fm+4096);if(mf>0){out(" b0=");unsigned char*q=(unsigned char*)mf;hex2(q[0]);}out("\n");}
sc1(3,fd);
}
void _start(void){
out("linuxopen: probing staged shared libraries (open/fstat/read/mmap)\n");
probe("/usr/lib/libz.so.1");
probe("/lib/ld-musl-x86_64.so.1");
out("linuxopen: done\n");
sc1(60,0);
}
