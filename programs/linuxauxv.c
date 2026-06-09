typedef unsigned long u64;
static long sc1(long n,long a){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a):"rcx","r11","memory");return r;}
static long sc3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static void out(const char* s){u64 n=0;while(s[n])n++;sc3(1,1,(long)s,(long)n);}
static char g_hx[19];
static const char HX[16]={'0','1','2','3','4','5','6','7','8','9','a','b','c','d','e','f'};
static void outhex(u64 v){g_hx[0]='0';g_hx[1]='x';for(int i=0;i<16;i++)g_hx[2+i]=HX[(v>>((15-i)*4))&0xF];g_hx[18]=0;out(g_hx);}
void lstart(u64* sp){
    u64 argc=sp[0];u64* p=sp+1+argc+1;while(*p)p++;p++;
    u64 phdr=0,phent=0,phnum=0,pagesz=0,entry=0,rnd=0;
    for(u64* x=p;x[0];x+=2){u64 t=x[0],v=x[1];phdr=t==3?v:phdr;phent=t==4?v:phent;phnum=t==5?v:phnum;pagesz=t==6?v:pagesz;entry=t==9?v:entry;rnd=t==25?v:rnd;}
    out("linuxauxv: argc=");outhex(argc);out("\n");
    out("AT_PAGESZ=");outhex(pagesz);out(" AT_PHENT=");outhex(phent);out(" AT_PHNUM=");outhex(phnum);out("\n");
    out("AT_PHDR=");outhex(phdr);out(" AT_ENTRY=");outhex(entry);out(" AT_RANDOM=");outhex(rnd);out("\n");
    int rok=0;if(rnd){unsigned char* rb=(unsigned char*)rnd;for(int i=0;i<16;i++)rok=rb[i]?1:rok;}
    int auxok=(pagesz==4096&&phent==56&&phnum>0&&phdr!=0&&entry!=0&&rok);
    char uts[390];for(int i=0;i<390;i++)uts[i]=0;
    long ur=sc1(63,(long)uts);
    out("uname sysname='");out(uts);out("' machine='");out(uts+260);out("' ret=");outhex((u64)ur);out("\n");
    int uok=(uts[0]=='L'&&uts[1]=='i'&&uts[2]=='n'&&uts[3]=='u'&&uts[4]=='x');
    int fv=0;long fr=sc3(202,(long)&fv,1,1);
    out("futex(WAKE) ret=");outhex((u64)fr);out("\n");
    out(auxok&&uok&&fr==0?"linuxauxv: AUXV + uname + futex ALL OK\n":"linuxauxv: CHECK FAILED\n");
    sc1(60,0);
}
__asm__(".text\n.globl _start\n_start:\n\tmovq %rsp,%rdi\n\txorq %rbp,%rbp\n\tcall lstart\n\thlt\n");
