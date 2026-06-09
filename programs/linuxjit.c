typedef unsigned long u64;
static long sc6(long n,long a,long b,long c,long d,long e,long f){register long r10 __asm__("r10")=d;register long r8 __asm__("r8")=e;register long r9 __asm__("r9")=f;long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c),"r"(r10),"r"(r8),"r"(r9):"rcx","r11","memory");return r;}
static long sc3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static long sc1(long n,long a){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a):"rcx","r11","memory");return r;}
static u64 slen(const char*s){u64 n=0;while(s[n])n++;return n;}
static void out(const char*s){sc3(1,1,(long)s,(long)slen(s));}
static void outd(long v){char b[24];int i=22;b[23]=0;int neg=v<0;unsigned long u=neg?(unsigned long)(-v):(unsigned long)v;if(!u)b[i--]='0';while(u){b[i--]=(char)('0'+(u%10));u/=10;}if(neg)b[i--]='-';out(b+i+1);}
void _start(void){
out("linuxjit: mmap(4096, PROT_READ|WRITE|EXEC, MAP_PRIVATE|ANON)...\n");
long p=sc6(9,0,4096,7,0x22,-1,0);
out("linuxjit: mmap -> ");outd(p);out("\n");
if(p<=0){out("linuxjit: mmap FAILED -- exec-from-mmap not testable this way\n");sc1(60,1);}
unsigned char*code=(unsigned char*)p;
code[0]=0xB8;code[1]=0x11;code[2]=0x00;code[3]=0x00;code[4]=0x00;code[5]=0xC3;
out("linuxjit: wrote x86-64 'mov eax,17; ret' into the page; calling it as a function...\n");
int(*fn)(void)=(int(*)(void))(void*)code;
int r=fn();
out("linuxjit: JIT-style function returned ");outd(r);
out(r==17?" -- EXEC-FROM-MMAP WORKS! (V8 JIT codegen feasible, no --jitless needed)\n":" -- UNEXPECTED (page not executable?)\n");
sc1(60,r==17?0:2);
}
