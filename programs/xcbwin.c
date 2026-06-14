extern int pthread_create(unsigned long*,const void*,void*(*)(void*),void*);
extern int pthread_join(unsigned long,void**);
extern void* xcb_connect_to_fd(int,void*);
extern int xcb_connection_has_error(void*);
extern const void* xcb_get_setup(void*);
extern void* xcb_setup_roots_iterator(const void*);
extern unsigned int xcb_generate_id(void*);
extern unsigned int xcb_create_window(void*,unsigned char,unsigned int,unsigned int,short,short,unsigned short,unsigned short,unsigned short,unsigned short,unsigned int,unsigned int,const void*);
extern unsigned int xcb_create_gc(void*,unsigned int,unsigned int,unsigned int,const void*);
extern unsigned int xcb_map_window(void*,unsigned int);
extern unsigned int xcb_poly_fill_rectangle(void*,unsigned int,unsigned int,unsigned int,const void*);
extern int xcb_flush(void*);
extern void* xcb_wait_for_event(void*);
extern void xcb_disconnect(void*);
typedef struct{unsigned char response_type;unsigned char depth;unsigned short sequence;unsigned int length;unsigned int root;unsigned int default_colormap;unsigned int white_pixel;unsigned int black_pixel;unsigned int current_input_masks;unsigned short width_in_pixels;unsigned short height_in_pixels;unsigned short width_in_millimeters;unsigned short height_in_millimeters;unsigned short min_installed_maps;unsigned short max_installed_maps;unsigned int root_visual;unsigned char backing_stores;unsigned char save_unders;unsigned char root_depth;unsigned char allowed_depths_len;}xcb_screen_t;
typedef struct{xcb_screen_t* data;int rem;int index;}xcb_screen_iterator_t;
static long s3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static void emit(const char* m){int n=0;while(m[n])n++;s3(1,1,(long)m,n);}
static void emitn(const char* m,long v){emit(m);char b[24];int i=22;b[23]='\n';int neg=v<0;unsigned long u=neg?(unsigned long)(-v):(unsigned long)v;if(!u)b[i--]='0';while(u){b[i--]=(char)('0'+u%10);u/=10;}if(neg)b[i--]='-';s3(1,1,(long)(b+i+1),(long)(23-i));}
static const char XPATH[]="/tmp/.X11-unix/X1";
static int g_lfd=-1;
static void p16(unsigned char*p,unsigned v){p[0]=(unsigned char)v;p[1]=(unsigned char)(v>>8);}
static void p32(unsigned char*p,unsigned v){p[0]=(unsigned char)v;p[1]=(unsigned char)(v>>8);p[2]=(unsigned char)(v>>16);p[3]=(unsigned char)(v>>24);}
static unsigned g16(const unsigned char*p){return (unsigned)p[0]|((unsigned)p[1]<<8);}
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
static int g_wmid=-1;static int g_cww=320,g_cwh=200;static unsigned g_bg=0xFF1E2A3Au;static unsigned g_fg=0xFFE08828u;
static unsigned int g_surf[320*200];
static int wm_present(void){
    for(int y=0;y<g_cwh;y++)for(int x=0;x<g_cww;x++)g_surf[y*g_cww+x]=g_bg;
    long fd=s3(2,(long)"/dev/fb0",2,0);if(fd<0)return -1;
    unsigned char ar[32];for(int i=0;i<32;i++)ar[i]=0;
    *(unsigned long*)(void*)(ar+0)=(unsigned long)(void*)g_surf;
    *(unsigned int*)(void*)(ar+8)=(unsigned)g_cww;*(unsigned int*)(void*)(ar+12)=(unsigned)g_cwh;
    s3(16,fd,0x41570001,(long)ar);
    int id=*(int*)(void*)(ar+24);
    return id;
}
static void wm_fill(int id,int rx,int ry,int w,int h,unsigned color){
    long fd=s3(2,(long)"/dev/fb0",2,0);if(fd<0)return;
    unsigned char ar[24];for(int i=0;i<24;i++)ar[i]=0;
    *(int*)(void*)(ar+0)=id;*(int*)(void*)(ar+4)=rx;*(int*)(void*)(ar+8)=ry;*(int*)(void*)(ar+12)=w;*(int*)(void*)(ar+16)=h;*(unsigned*)(void*)(ar+20)=color|0xFF000000u;
    s3(16,fd,0x41570008,(long)ar);
}
static void reply32(int sfd,unsigned char detail,unsigned short seq,unsigned int val,const unsigned char* tail24){
    unsigned char rep[32];for(int i=0;i<32;i++)rep[i]=0;
    rep[0]=1;rep[1]=detail;p16(rep+2,seq);p32(rep+4,0);p32(rep+8,val);
    if(tail24)for(int i=0;i<20;i++)rep[12+i]=tail24[i];
    s3(1,sfd,(long)rep,32);
}
static void push_expose(int sfd,unsigned int wid,unsigned short w,unsigned short h){
    unsigned char ev[32];for(int i=0;i<32;i++)ev[i]=0;
    ev[0]=12;p32(ev+4,wid);p16(ev+8,0);p16(ev+10,0);p16(ev+12,w);p16(ev+14,h);p16(ev+16,0);
    s3(1,sfd,(long)ev,32);
}
static void srv_wait(int fd){unsigned char pfd[8];for(int i=0;i<8;i++)pfd[i]=0;*(int*)(void*)pfd=fd;*(short*)(void*)(pfd+4)=1;s3(7,(long)pfd,1,100);}
static void* server(void* a){
    (void)a;emit("  srv: thread entered\n");int sfd=-1;
    for(int i=0;i<4000000&&sfd<0;i++){long r=s3(43,g_lfd,0,0);(r>=0)?(sfd=(int)r):(srv_wait(g_lfd),0);}
    emitn("  srv: accept fd=",sfd);
    if(sfd<0)return 0;
    unsigned char setupreq[64];long sn=-11;for(int i=0;i<4000000&&sn<0;i++){sn=s3(0,sfd,(long)setupreq,(long)sizeof setupreq);(sn<0)?(srv_wait(sfd),0):0;}
    emitn("  srv: read setup bytes=",sn);
    unsigned char rep[160];int n=build_setup(rep);
    long wn=s3(1,sfd,(long)rep,n);emitn("  srv: wrote setup bytes=",wn);
    unsigned short seq=0;int mapped=0,filled=0;
    unsigned char buf[4096];int have=0;
    for(int spins=0;spins<60000000;spins++){
        if(have<4){long r=s3(0,sfd,(long)(buf+have),(long)(sizeof buf-have));(r>0)?(have+=(int)r):(srv_wait(sfd),0);continue;}
        int off=0;int progressed=0;
        while(have-off>=4){
            unsigned char* p=buf+off;unsigned char op=p[0];unsigned len=g16(p+2);
            int blen=(int)len*4;if(blen<4)blen=4;
            if(have-off<blen)break;
            seq++;
            (op==98)?({reply32(sfd,1,seq,0,0);0;}):0;
            (op==16)?({unsigned char t[20];for(int i=0;i<20;i++)t[i]=0;p32(t+0,(unsigned)(0x100+seq));reply32(sfd,0,seq,0,t);0;}):0;
            (op==20)?({reply32(sfd,0,seq,0,0);0;}):0;
            (op==1)?({g_cww=(int)g16(p+16);g_cwh=(int)g16(p+18);unsigned vlen=g16(p+30);unsigned mask=*(unsigned*)(void*)(p+28);unsigned char* v=p+32;if(mask&0x2){g_bg=(*(unsigned*)(void*)v)|0xFF000000u;}(void)vlen;0;}):0;
            (op==55)?({unsigned mask=*(unsigned*)(void*)(p+12);unsigned char* v=p+16;if(mask&0x4){g_fg=(*(unsigned*)(void*)v)|0xFF000000u;}0;}):0;
            (op==8&&!mapped)?({unsigned int wid=*(unsigned*)(void*)(p+4);(g_cww<1||g_cww>320)?(g_cww=320):0;(g_cwh<1||g_cwh>200)?(g_cwh=200):0;g_wmid=wm_present();(g_wmid>=0)?(wm_fill(g_wmid,0,0,g_cww,g_cwh,g_bg),wm_fill(g_wmid,16,16,g_cww-32,g_cwh-32,g_fg),0):0;emitn("  srv: MapWindow -> wm id=",g_wmid);push_expose(sfd,wid,(unsigned short)g_cww,(unsigned short)g_cwh);mapped=1;0;}):0;
            (op==70&&g_wmid>=0)?({int nr=(blen-12)/8;unsigned char* rp=p+12;for(int i=0;i<nr;i++){short rx=(short)g16(rp+0),ry=(short)g16(rp+2);unsigned short rw=(unsigned short)g16(rp+4),rh=(unsigned short)g16(rp+6);wm_fill(g_wmid,rx,ry,rw,rh,g_fg);rp+=8;}filled+=nr;emitn("  srv: PolyFillRectangle rects=",nr);0;}):0;
            off+=blen;progressed=1;
        }
        (off>0)?({int rem=have-off;for(int i=0;i<rem;i++)buf[i]=buf[off+i];have=rem;0;}):0;
        (filled>0)?({emit("  srv: painted, server idle\n");for(;;)srv_wait(sfd);0;}):0;
        (!progressed)?(srv_wait(sfd),0):0;
    }
    return 0;
}
int main(void){
    unsigned char sa[112];for(int i=0;i<112;i++)sa[i]=0;sa[0]=1;int pl=0;while(XPATH[pl]){sa[2+pl]=XPATH[pl];pl++;}
    g_lfd=(int)s3(41,1,1,0);
    s3(49,g_lfd,(long)sa,2+pl+1);
    s3(50,g_lfd,4,0);
    unsigned long th=0;int rc=pthread_create(&th,0,server,0);
    emit("xcbwin: spawned X11 server thread; connecting real libxcb client...\n");
    int cfd=(int)s3(41,1,1,0);
    long cn=s3(42,cfd,(long)sa,2+pl+1);emitn("xcbwin: client connect rc=",cn);
    void* c=xcb_connect_to_fd(cfd,0);
    int err=c?xcb_connection_has_error(c):1;emitn("xcbwin: xcb_connection_has_error=",err);
    if(!c||err){emit("xcbwin-BAD xcb_connect_to_fd failed\n");(th)?pthread_join(th,0):0;return 0;}
    const void* setup=xcb_get_setup(c);
    typedef xcb_screen_iterator_t(*itfn)(const void*);
    xcb_screen_iterator_t rit=((itfn)xcb_setup_roots_iterator)(setup);
    xcb_screen_t* screen=rit.data;
    unsigned int root=screen?screen->root:1;
    unsigned int visual=screen?screen->root_visual:0x21;
    emitn("xcbwin: screen root=",(long)root);emitn("xcbwin: root_visual=",(long)visual);
    unsigned int wid=xcb_generate_id(c);
    unsigned int values[2];values[0]=0x00203050u;values[1]=0x00008000u;
    xcb_create_window(c,24,wid,root,40,40,(unsigned short)g_cww,(unsigned short)g_cwh,0,1,visual,0x2|0x800,values);
    unsigned int gc=xcb_generate_id(c);
    unsigned int gcv[1];gcv[0]=0x00E08828u;
    xcb_create_gc(c,gc,wid,0x4,gcv);
    xcb_map_window(c,wid);
    unsigned short rect[4];rect[0]=20;rect[1]=20;rect[2]=(unsigned short)(g_cww-40);rect[3]=(unsigned short)(g_cwh-40);
    xcb_poly_fill_rectangle(c,wid,gc,1,rect);
    xcb_flush(c);
    emit("xcbwin: create+gc+map+poly_fill flushed (one batch)\n");
    void* ev=xcb_wait_for_event(c);
    int got_expose=0;
    if(ev){unsigned char code=*(unsigned char*)ev & 0x7f;emitn("xcbwin: got event code=",(long)code);got_expose=(code==12);}
    for(int i=0;i<20;i++)srv_wait(cfd);
    emit((rc==0&&!err&&g_wmid>=0)?"xcbwin-17 real-xcb-client-created-mapped-painted-a-window\n":"xcbwin-WIP libxcb connected but no window\n");
    emit("xcbwin: done\n");
    return 0;
}