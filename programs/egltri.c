extern void* eglGetPlatformDisplay(unsigned,void*,const void*);
extern unsigned eglInitialize(void*,int*,int*);
extern unsigned eglChooseConfig(void*,const int*,void**,int,int*);
extern unsigned eglBindAPI(unsigned);
extern void* eglCreateContext(void*,void*,void*,const int*);
extern void* eglCreatePbufferSurface(void*,void*,const int*);
extern unsigned eglMakeCurrent(void*,void*,void*,void*);
extern void* eglGetProcAddress(const char*);
extern unsigned eglGetError(void);
extern void* xcb_connect(const char*,int*);
extern int xcb_connection_has_error(void*);
extern unsigned xcb_generate_id(void*);
extern unsigned xcb_create_window(void*,unsigned char,unsigned,unsigned,short,short,unsigned short,unsigned short,unsigned short,unsigned short,unsigned,unsigned,const void*);
extern unsigned xcb_create_gc(void*,unsigned,unsigned,unsigned,const void*);
extern unsigned xcb_map_window(void*,unsigned);
extern unsigned xcb_put_image(void*,unsigned char,unsigned,unsigned,unsigned short,unsigned short,short,short,unsigned char,unsigned char,unsigned,const void*);
extern int xcb_flush(void*);
extern void* xcb_wait_for_event(void*);
typedef void(*f4f)(float,float,float,float);
typedef void(*f1u)(unsigned);
typedef void(*f3f)(float,float,float);
typedef void(*fv)(void);
typedef void(*f2f)(float,float);
typedef void(*f4i)(int,int,int,int);
typedef void(*frp)(int,int,int,int,unsigned,unsigned,void*);
static long sw(const char* m){int n=0;while(m[n])n++;long r;__asm__ volatile("syscall":"=a"(r):"a"(1L),"D"(1L),"S"((long)m),"d"((long)n):"rcx","r11","memory");return r;}
static void emit(const char* tag,unsigned v){ char o[40]; int i=0; while(tag[i]){o[i]=tag[i];i++;} const char* h="0123456789abcdef"; for(int k=0;k<8;k++)o[i+k]=h[(v>>((7-k)*4))&15]; o[i+8]='\n'; o[i+9]=0; sw(o); }
#define W 200
#define H 200
static unsigned char buf[W*H*4];
static unsigned char img[W*H*4];
int main(void){
    void* dpy=eglGetPlatformDisplay(0x31DD,(void*)0,0);
    if(!dpy){ sw("EGLT-DPY-FAIL\n"); return 1; }
    int maj=0,min=0; if(!eglInitialize(dpy,&maj,&min)){ emit("EGLT-INIT-FAIL e=",eglGetError()); return 1; }
    eglBindAPI(0x30A2);
    int cfgattr[5]={0x3033,0x0001,0x3040,0x0008,0x3038}; void* cfg=0; int n=0;
    if(!eglChooseConfig(dpy,cfgattr,&cfg,1,&n)||n<1){ sw("EGLT-CFG-FAIL\n"); return 1; }
    int ctxattr[1]={0x3038}; void* ctx=eglCreateContext(dpy,cfg,(void*)0,ctxattr);
    if(!ctx){ emit("EGLT-CTX-FAIL e=",eglGetError()); return 1; }
    int pba[5]={0x3057,W,0x3056,H,0x3038}; void* surf=eglCreatePbufferSurface(dpy,cfg,pba);
    if(!surf){ emit("EGLT-PB-FAIL e=",eglGetError()); return 1; }
    if(!eglMakeCurrent(dpy,surf,surf,ctx)){ emit("EGLT-CUR-FAIL e=",eglGetError()); return 1; }
    sw("EGLT-CUR-OK\n");
    f4f p_clearcolor=(f4f)eglGetProcAddress("glClearColor");
    f1u p_clear=(f1u)eglGetProcAddress("glClear");
    f3f p_color=(f3f)eglGetProcAddress("glColor3f");
    f1u p_begin=(f1u)eglGetProcAddress("glBegin");
    fv p_end=(fv)eglGetProcAddress("glEnd");
    f2f p_vertex=(f2f)eglGetProcAddress("glVertex2f");
    fv p_finish=(fv)eglGetProcAddress("glFinish");
    f4i p_viewport=(f4i)eglGetProcAddress("glViewport");
    frp p_read=(frp)eglGetProcAddress("glReadPixels");
    if(!p_clear||!p_begin||!p_vertex||!p_read){ sw("EGLT-PROC-FAIL\n"); return 1; }
    p_viewport(0,0,W,H);
    p_clearcolor(0.10f,0.12f,0.40f,1.0f);
    p_clear(0x4000);
    p_color(0.95f,0.55f,0.15f);
    p_begin(0x0004); p_vertex(-0.8f,-0.7f); p_vertex(0.8f,-0.7f); p_vertex(0.0f,0.85f); p_end();
    p_finish();
    p_read(0,0,W,H,0x1908,0x1401,buf);
    unsigned ci=(100*W+100)*4, ei=(4*W+4)*4;
    emit("EGLT-C=",(buf[ci]<<24)|(buf[ci+1]<<16)|(buf[ci+2]<<8)|buf[ci+3]);
    (buf[ci]>140&&buf[ci]>buf[ci+2]&&buf[ei+2]>buf[ei])?sw("EGLT-TRI-OK\n"):sw("EGLT-TRI-CHECK\n");
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){ unsigned char* s=buf+(((H-1-y)*W+x)*4); unsigned char* d=img+((y*W+x)*4); d[0]=s[2]; d[1]=s[1]; d[2]=s[0]; d[3]=0; }
    void* c=xcb_connect(":0",0);
    if(!c||xcb_connection_has_error(c)){ sw("EGLT-XERR\n"); return 0; }
    unsigned win=xcb_generate_id(c), gc=xcb_generate_id(c);
    unsigned wv[1]={0x101828};
    xcb_create_window(c,0,win,0x26b,60,40,W,H,0,1,0x21,0x2,wv);
    xcb_create_gc(c,gc,win,0,0);
    xcb_map_window(c,win); xcb_flush(c);
    void* e0=xcb_wait_for_event(c); (void)e0;
    for(int i=0;i<3;i++){ xcb_put_image(c,2,win,gc,W,H,0,0,0,24,W*H*4,img); xcb_flush(c); }
    sw("EGLT-PUT\n");
    for(;;){ void* e=xcb_wait_for_event(c); (void)e; }
    return 0;
}
