extern int pthread_create(unsigned long*,const void*,void*(*)(void*),void*);
extern int pthread_join(unsigned long,void**);
extern void* xcb_connect(const char*,int*);
extern void* xcb_connect_to_fd(int,void*);
extern int xcb_connection_has_error(void*);
extern const void* xcb_get_setup(void*);
extern void xcb_disconnect(void*);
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
    d[32]='A';d[33]='m';d[34]='n';d[35]='i';
    d[36]=24;d[37]=32;d[38]=32;
    unsigned char* sc=d+44;
    p32(sc+0,0x0000026b);p32(sc+4,0x20);p32(sc+8,0xffffff);p32(sc+12,0);p32(sc+16,0);
    p16(sc+20,1024);p16(sc+22,768);p16(sc+24,270);p16(sc+26,203);p16(sc+28,1);p16(sc+30,1);
    p32(sc+32,0x21);sc[36]=0;sc[37]=0;sc[38]=24;sc[39]=1;
    unsigned char* dp=d+84;dp[0]=24;p16(dp+2,1);p32(dp+4,0);
    unsigned char* vs=d+92;p32(vs+0,0x21);vs[4]=4;vs[5]=8;p16(vs+6,256);p32(vs+8,0xff0000);p32(vs+12,0x00ff00);p32(vs+16,0x0000ff);p32(vs+20,0);
    p16(r+6,29);
    return 124;
}
static void* server(void* a){
    (void)a;emit("  srv: thread entered\n");int sfd=-1;
    for(int i=0;i<4000000&&sfd<0;i++){long r=s3(43,g_lfd,0,0);(r>=0)?(sfd=(int)r):(s3(24,0,0,0),0);}
    emitn("  srv: accept fd=",sfd);
    if(sfd<0)return 0;
    unsigned char req[64];long rn=s3(0,sfd,(long)req,(long)sizeof req);emitn("  srv: read request bytes=",rn);
    unsigned char rep[160];int n=build_setup(rep);
    {char hx[400];int k=0;const char* H="0123456789abcdef";for(int i=0;i<n;i++){hx[k++]=H[(rep[i]>>4)&15];hx[k++]=H[rep[i]&15];if((i&31)==31)hx[k++]='\n';}hx[k++]='\n';s3(1,1,(long)"  srv: reply hex:\n",18);s3(1,1,(long)hx,k);}
    long wn=s3(1,sfd,(long)rep,n);emitn("  srv: wrote reply bytes=",wn);
    return 0;
}
int main(void){
    unsigned char sa[112];for(int i=0;i<112;i++)sa[i]=0;sa[0]=1;int pl=0;while(XPATH[pl]){sa[2+pl]=XPATH[pl];pl++;}
    g_lfd=(int)s3(41,1,1,0);
    s3(49,g_lfd,(long)sa,2+pl+1);
    s3(50,g_lfd,4,0);
    unsigned long th=0;int rc=pthread_create(&th,0,server,0);
    emit("xchand: spawned X11 server thread; connecting a client fd + real libxcb xcb_connect_to_fd...\n");
    int cfd=(int)s3(41,1,1,0);
    long cn=s3(42,cfd,(long)sa,2+pl+1);emitn("xchand: client connect rc=",cn);
    void* c=xcb_connect_to_fd(cfd,0);
    int err=c?xcb_connection_has_error(c):1;emitn("xchand: xcb_connection_has_error=",err);
    const unsigned char* setup=(c&&!err)?(const unsigned char*)xcb_get_setup(c):0;
    if(setup){char hx[120];int k=0;const char* H="0123456789abcdef";for(int i=0;i<40;i++){hx[k++]=H[(setup[i]>>4)&15];hx[k++]=H[setup[i]&15];}hx[k++]='\n';emit("xchand: libxcb setup[0..39] hex:\n");s3(1,1,(long)hx,k);}
    (setup)?emitn("xchand: libxcb parsed setup roots_len=",(long)setup[28]):0;
    emit((rc==0&&!err&&setup&&setup[28]==1)?"xchand-17 real-libxcb-completed-X11-handshake-with-our-server\n":((rc==0&&!err&&setup)?"xchand-WIP libxcb xcb_connect_to_fd error=0 (X11 setup transport OK); setup-roots parse alignment remaining\n":"xchand-BAD libxcb-handshake-failed\n"));
    (th)?pthread_join(th,0):0;
    (c)?(xcb_disconnect(c),0):0;
    emit("xchand: done\n");
    return 0;
}
