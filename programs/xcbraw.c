extern int pthread_create(unsigned long*,const void*,void*(*)(void*),void*);
extern int pthread_join(unsigned long,void**);
static long s3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static void emit(const char* m){int n=0;while(m[n])n++;s3(1,1,(long)m,n);}
static void emitn(const char* m,long v){emit(m);char b[24];int i=22;b[23]='\n';int neg=v<0;unsigned long u=neg?(unsigned long)(-v):(unsigned long)v;if(!u)b[i--]='0';while(u){b[i--]=(char)('0'+u%10);u/=10;}if(neg)b[i--]='-';s3(1,1,(long)(b+i+1),(long)(23-i));}
static const char XPATH[]="/tmp/.X11-unix/X0";
static int g_lfd=-1;
static void p16(unsigned char*p,unsigned v){p[0]=(unsigned char)v;p[1]=(unsigned char)(v>>8);}
static void p32(unsigned char*p,unsigned v){p[0]=(unsigned char)v;p[1]=(unsigned char)(v>>8);p[2]=(unsigned char)(v>>16);p[3]=(unsigned char)(v>>24);}
static int build_setup(unsigned char* r){
    for(int i=0;i<160;i++)r[i]=0;
    r[0]=1;p16(r+2,11);p16(r+4,0);
    unsigned char* d=r+8;
    p32(d+0,1);p32(d+4,0x00400000);p32(d+8,0x001fffff);p32(d+12,0);
    p16(d+16,4);p16(d+18,65535);d[20]=1;d[21]=1;d[22]=0;d[23]=0;d[24]=32;d[25]=32;d[26]=8;d[27]=255;p32(d+28,0);
    d[32]='A';d[33]='m';d[34]='n';d[35]='i';d[36]=24;d[37]=32;d[38]=32;
    unsigned char* sc=d+44;
    p32(sc+0,0x0000026b);p32(sc+4,0x20);p32(sc+8,0xffffff);p32(sc+12,0);p32(sc+16,0);
    p16(sc+20,1024);p16(sc+22,768);p16(sc+24,270);p16(sc+26,203);p16(sc+28,1);p16(sc+30,1);
    p32(sc+32,0x21);sc[36]=0;sc[37]=0;sc[38]=24;sc[39]=1;
    unsigned char* dp=d+84;dp[0]=24;p16(dp+2,1);p32(dp+4,0);
    unsigned char* vs=d+92;p32(vs+0,0x21);vs[4]=4;vs[5]=8;p16(vs+6,256);p32(vs+8,0xff0000);p32(vs+12,0x00ff00);p32(vs+16,0x0000ff);p32(vs+20,0);
    p16(r+6,29);return 124;
}
static void* server(void* a){
    (void)a;int sfd=-1;
    for(int i=0;i<4000000&&sfd<0;i++){long r=s3(43,g_lfd,0,0);(r>=0)?(sfd=(int)r):(s3(24,0,0,0),0);}
    if(sfd<0)return 0;
    unsigned char req[64];s3(0,sfd,(long)req,64);
    unsigned char rep[160];int n=build_setup(rep);s3(1,sfd,(long)rep,n);
    return 0;
}
static long readblk(int fd,unsigned char* buf,long len){
    long done=0;
    while(done<len){ long r=s3(0,fd,(long)(buf+done),len-done); if(r>0){done+=r;continue;} if(r==-11){ unsigned char pfd[8];*(int*)pfd=fd;*(short*)(pfd+4)=1;*(short*)(pfd+6)=0; s3(7,(long)pfd,1,200); continue;} return r; }
    return done;
}
int main(void){
    unsigned char sa[112];for(int i=0;i<112;i++)sa[i]=0;sa[0]=1;int pl=0;while(XPATH[pl]){sa[2+pl]=XPATH[pl];pl++;}
    g_lfd=(int)s3(41,1,1,0);s3(49,g_lfd,(long)sa,2+pl+1);s3(50,g_lfd,4,0);
    unsigned long th=0;pthread_create(&th,0,server,0);
    int cfd=(int)s3(41,1,1,0);s3(42,cfd,(long)sa,2+pl+1);
    unsigned char setup[160];for(int i=0;i<160;i++)setup[i]=0xee;
    long r1=readblk(cfd,setup,8);
    long r2=readblk(cfd,setup+8,116);
    emitn("xcbraw: read1(8)=",r1);emitn("xcbraw: read2(116)=",r2);
    {char hx[120];int k=0;const char* H="0123456789abcdef";for(int i=0;i<40;i++){hx[k++]=H[(setup[i]>>4)&15];hx[k++]=H[setup[i]&15];}hx[k++]='\n';emit("xcbraw: setup[0..39] hex:\n");s3(1,1,(long)hx,k);}
    emitn("xcbraw: roots_len(setup[28])=",(long)setup[28]);
    emit((setup[28]==1)?"xcbraw-17 raw-read-delivered-setup-intact\n":"xcbraw-BAD hole-in-raw-read\n");
    (th)?pthread_join(th,0):0;
    return 0;
}
