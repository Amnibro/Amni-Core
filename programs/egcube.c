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
extern void* xcb_poll_for_event(void*);
extern void* xcb_wait_for_event(void*);
typedef void(*f4f)(float,float,float,float);
typedef void(*f1u)(unsigned);
typedef void(*f3f)(float,float,float);
typedef void(*fv)(void);
typedef void(*f3v)(float,float,float);
typedef void(*f4i)(int,int,int,int);
typedef void(*frp)(int,int,int,int,unsigned,unsigned,void*);
typedef void(*f6d)(double,double,double,double,double,double);
typedef void(*f4ff)(float,float,float,float);
static long sw(const char* m){int n=0;while(m[n])n++;long r;__asm__ volatile("syscall":"=a"(r):"a"(1L),"D"(1L),"S"((long)m),"d"((long)n):"rcx","r11","memory");return r;}
static long nowms(void){ long ts[2]={0,0}; long r; __asm__ volatile("syscall":"=a"(r):"a"(228L),"D"(1L),"S"((long)ts):"rcx","r11","memory"); (void)r; return ts[0]*1000L+ts[1]/1000000L; }
#define W 300
#define H 300
static unsigned char buf[W*H*4];
static unsigned char img[W*H*4];
static f3f p_color; static f3v p_vertex3;
static void face(float r,float g,float b,float v[4][3]){ p_color(r,g,b); p_vertex3(v[0][0],v[0][1],v[0][2]); p_vertex3(v[1][0],v[1][1],v[1][2]); p_vertex3(v[2][0],v[2][1],v[2][2]); p_vertex3(v[3][0],v[3][1],v[3][2]); }
int main(void){
    void* dpy=eglGetPlatformDisplay(0x31DD,(void*)0,0);
    if(!dpy){ sw("EC-DPY-FAIL\n"); return 1; }
    int maj=0,min=0; if(!eglInitialize(dpy,&maj,&min)){ sw("EC-INIT-FAIL\n"); return 1; }
    eglBindAPI(0x30A2);
    int cfgattr[5]={0x3033,0x0001,0x3040,0x0008,0x3038}; void* cfg=0; int n=0;
    if(!eglChooseConfig(dpy,cfgattr,&cfg,1,&n)||n<1){ sw("EC-CFG-FAIL\n"); return 1; }
    void* ctx=eglCreateContext(dpy,cfg,(void*)0,(int[]){0x3038});
    if(!ctx){ sw("EC-CTX-FAIL\n"); return 1; }
    void* surf=eglCreatePbufferSurface(dpy,cfg,(int[]){0x3057,W,0x3056,H,0x3038});
    if(!surf){ sw("EC-PB-FAIL\n"); return 1; }
    if(!eglMakeCurrent(dpy,surf,surf,ctx)){ sw("EC-CUR-FAIL\n"); return 1; }
    sw("EC-CUR-OK\n");
    f1u p_enable=(f1u)eglGetProcAddress("glEnable");
    f4f p_clearcolor=(f4f)eglGetProcAddress("glClearColor");
    f1u p_clear=(f1u)eglGetProcAddress("glClear");
    f1u p_begin=(f1u)eglGetProcAddress("glBegin");
    fv p_end=(fv)eglGetProcAddress("glEnd");
    fv p_finish=(fv)eglGetProcAddress("glFinish");
    f4i p_viewport=(f4i)eglGetProcAddress("glViewport");
    frp p_read=(frp)eglGetProcAddress("glReadPixels");
    f1u p_mmode=(f1u)eglGetProcAddress("glMatrixMode");
    fv p_loadid=(fv)eglGetProcAddress("glLoadIdentity");
    f6d p_frustum=(f6d)eglGetProcAddress("glFrustum");
    f3v p_translate=(f3v)eglGetProcAddress("glTranslatef");
    f4ff p_rotate=(f4ff)eglGetProcAddress("glRotatef");
    p_color=(f3f)eglGetProcAddress("glColor3f");
    p_vertex3=(f3v)eglGetProcAddress("glVertex3f");
    if(!p_enable||!p_frustum||!p_rotate||!p_vertex3||!p_read){ sw("EC-PROC-FAIL\n"); return 1; }
    p_enable(0x0B71);
    p_viewport(0,0,W,H);
    p_mmode(0x1701); p_loadid(); p_frustum(-1.0,1.0,-1.0,1.0,2.0,20.0); p_mmode(0x1700);
    void* c=xcb_connect(":0",0);
    if(!c||xcb_connection_has_error(c)){ sw("EC-XERR\n"); return 0; }
    unsigned win=xcb_generate_id(c), gc=xcb_generate_id(c);
    unsigned wv[1]={0x0A0A14};
    xcb_create_window(c,0,win,0x26b,60,40,W,H,0,1,0x21,0x2,wv);
    xcb_create_gc(c,gc,win,0,0);
    xcb_map_window(c,win); xcb_flush(c);
    void* e0=xcb_wait_for_event(c); (void)e0;
    float P[8][3]={{-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},{-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1}};
    long frames=0;
    for(;;){
        float a=(float)((nowms()/12)%360);
        p_clearcolor(0.04f,0.04f,0.09f,1.0f);
        p_clear(0x4100);
        p_loadid(); p_translate(0.0f,0.0f,-6.0f); p_rotate(a,1.0f,0.0f,0.0f); p_rotate(a*0.6f,0.0f,1.0f,0.0f);
        p_begin(0x0007);
        { float v[4][3]={{P[4][0],P[4][1],P[4][2]},{P[5][0],P[5][1],P[5][2]},{P[6][0],P[6][1],P[6][2]},{P[7][0],P[7][1],P[7][2]}}; face(0.90f,0.20f,0.20f,v); }
        { float v[4][3]={{P[1][0],P[1][1],P[1][2]},{P[0][0],P[0][1],P[0][2]},{P[3][0],P[3][1],P[3][2]},{P[2][0],P[2][1],P[2][2]}}; face(0.20f,0.80f,0.30f,v); }
        { float v[4][3]={{P[0][0],P[0][1],P[0][2]},{P[4][0],P[4][1],P[4][2]},{P[7][0],P[7][1],P[7][2]},{P[3][0],P[3][1],P[3][2]}}; face(0.25f,0.45f,0.95f,v); }
        { float v[4][3]={{P[5][0],P[5][1],P[5][2]},{P[1][0],P[1][1],P[1][2]},{P[2][0],P[2][1],P[2][2]},{P[6][0],P[6][1],P[6][2]}}; face(0.95f,0.80f,0.15f,v); }
        { float v[4][3]={{P[3][0],P[3][1],P[3][2]},{P[7][0],P[7][1],P[7][2]},{P[6][0],P[6][1],P[6][2]},{P[2][0],P[2][1],P[2][2]}}; face(0.85f,0.30f,0.85f,v); }
        { float v[4][3]={{P[4][0],P[4][1],P[4][2]},{P[0][0],P[0][1],P[0][2]},{P[1][0],P[1][1],P[1][2]},{P[5][0],P[5][1],P[5][2]}}; face(0.20f,0.85f,0.90f,v); }
        p_end();
        p_finish();
        p_read(0,0,W,H,0x1908,0x1401,buf);
        for(int y=0;y<H;y++)for(int x=0;x<W;x++){ unsigned char* s=buf+(((H-1-y)*W+x)*4); unsigned char* d=img+((y*W+x)*4); d[0]=s[2]; d[1]=s[1]; d[2]=s[0]; d[3]=0; }
        xcb_put_image(c,2,win,gc,W,H,0,0,0,24,W*H*4,img); xcb_flush(c);
        void* e=xcb_poll_for_event(c); (void)e;
        frames++;
        (frames==1)?sw("EC-F1\n"):0;
        (frames==60)?sw("EC-F60\n"):0;
    }
    return 0;
}
