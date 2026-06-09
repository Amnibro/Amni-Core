typedef unsigned long u64;
static long sc1(long n,long a){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a):"rcx","r11","memory");return r;}
static long sc3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static long sc6(long n,long a,long b,long c,long d,long e,long f){long r;register long r10 __asm__("r10")=d;register long r8 __asm__("r8")=e;register long r9 __asm__("r9")=f;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c),"r"(r10),"r"(r8),"r"(r9):"rcx","r11","memory");return r;}
static u64 slen(const char*s){u64 n=0;while(s[n])n++;return n;}
static void out(const char*s){sc3(1,1,(long)s,(long)slen(s));}
static void outd(long v){char b[24];int i=22;b[23]=0;int neg=v<0;unsigned long u=neg?(unsigned long)(-v):(unsigned long)v;if(!u)b[i--]='0';while(u){b[i--]=(char)('0'+(u%10));u/=10;}if(neg)b[i--]='-';out(b+i+1);}
void _start(void){
out("linuxmmap: file-backed mmap(fd,offset) probe (the capability ld.so needs)\n");
long fd=sc3(2,(long)"mmaptest.txt",0,0);
out("linuxmmap: open(mmaptest.txt) -> fd ");outd(fd);out("\n");
if(fd<0){out("linuxmmap: open FAILED (staging?)\n");sc1(60,1);}
long m=sc6(9,0,4096,1,2,fd,0);
out("linuxmmap: mmap(NULL,4096,PROT_READ,MAP_PRIVATE,fd,0) -> ");outd(m);out("\n");
if(m<0||m==0){out("linuxmmap: mmap FAILED\n");sc1(60,2);}
const char*want="MMAP-FILE-OK-17";const char*got=(const char*)m;
out("linuxmmap: mapped bytes = '");for(int i=0;i<15;i++){char c[2];c[0]=got[i];c[1]=0;out(c);}out("'\n");
int ok=1;for(int i=0;i<15;i++)if(got[i]!=want[i]){ok=0;break;}
if(ok)out("linuxmmap: FILE-BACKED MMAP WORKS -- mapping holds the file's bytes!\n");else out("linuxmmap: MISMATCH (mapping did not hold the file's bytes)\n");
sc1(3,fd);
sc1(60,ok?0:3);
}
