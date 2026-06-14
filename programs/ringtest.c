static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static long lsys4(long n,long a,long b,long c,long d){long r;register long r10 __asm__("r10")=d;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c),"r"(r10):"rcx","r11","memory");return r;}
static const char OK[]="ringtest-17 wraparound-byte-exact-100KB\n";
static const char BAD[]="ringtest-BAD wrap-corruption\n";
static unsigned char wb[20000];static unsigned char rb[20000];
void _start(void){
    int sv[2]={-1,-1};long r=lsys4(53,1,1,0,(long)sv);
    unsigned long ctr=0;int ok=(r==0);
    for(int round=0;round<6&&ok;round++){
        for(int i=0;i<20000;i++)wb[i]=(unsigned char)((ctr+(unsigned long)i)%251);
        long w=lsys3(1,sv[0],(long)wb,20000);
        long got=0;while(got<20000){long rd=lsys3(0,sv[1],(long)(rb+got),20000-got);if(rd<=0)break;got+=rd;}
        if(w!=20000||got!=20000){ok=0;break;}
        for(int i=0;i<20000;i++)if(rb[i]!=(unsigned char)((ctr+(unsigned long)i)%251)){ok=0;break;}
        ctr+=20000;
    }
    lsys3(1,1,(long)(ok?OK:BAD),(long)(ok?sizeof(OK)-1:sizeof(BAD)-1));
    lsys3(60,ok?0:1,0,0);
    __builtin_unreachable();
}
