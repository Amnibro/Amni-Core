extern void* OSMesaCreateContextExt(unsigned,int,int,int,void*);
extern int OSMesaMakeCurrent(void*,void*,unsigned,int,int);
extern void glEnable(unsigned);
extern void glClearColor(float,float,float,float);
extern void glClear(unsigned);
extern void glColor3f(float,float,float);
extern void glBegin(unsigned);
extern void glEnd(void);
extern void glVertex3f(float,float,float);
extern void glFinish(void);
extern void glViewport(int,int,int,int);
extern void glMatrixMode(unsigned);
extern void glLoadIdentity(void);
extern void glFrustum(double,double,double,double,double,double);
extern void glTranslatef(float,float,float);
extern void glRotatef(float,float,float,float);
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
static long sw(const char* m){int n=0;while(m[n])n++;long r;__asm__ volatile("syscall":"=a"(r):"a"(1L),"D"(1L),"S"((long)m),"d"((long)n):"rcx","r11","memory");return r;}
static long nowms(void){ long ts[2]={0,0}; long r; __asm__ volatile("syscall":"=a"(r):"a"(228L),"D"(1L),"S"((long)ts):"rcx","r11","memory"); (void)r; return ts[0]*1000L+ts[1]/1000000L; }
#define W 180
#define H 180
static unsigned char buf[W*H*4];
static unsigned char img[W*H*4];
static void face(float r,float g,float b,float v[4][3]){ glColor3f(r,g,b); glVertex3f(v[0][0],v[0][1],v[0][2]); glVertex3f(v[1][0],v[1][1],v[1][2]); glVertex3f(v[2][0],v[2][1],v[2][2]); glVertex3f(v[3][0],v[3][1],v[3][2]); }
int main(void){
    void* ctx=OSMesaCreateContextExt(0x1908,24,0,0,0);
    if(!ctx){ sw("CUBE-CTX-FAIL\n"); return 1; }
    if(!OSMesaMakeCurrent(ctx,buf,0x1401,W,H)){ sw("CUBE-CUR-FAIL\n"); return 1; }
    sw("CUBE-CUR-OK\n");
    glEnable(0x0B71);
    glViewport(0,0,W,H);
    glMatrixMode(0x1701); glLoadIdentity(); glFrustum(-1.0,1.0,-1.0,1.0,2.0,20.0);
    glMatrixMode(0x1700);
    void* c=xcb_connect(":0",0);
    if(!c||xcb_connection_has_error(c)){ sw("CUBE-XERR\n"); return 0; }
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
        glClearColor(0.04f,0.04f,0.09f,1.0f);
        glClear(0x4100);
        glLoadIdentity(); glTranslatef(0.0f,0.0f,-6.0f); glRotatef(a,1.0f,0.0f,0.0f); glRotatef(a*0.6f,0.0f,1.0f,0.0f);
        glBegin(0x0007);
        { float v[4][3]={{P[4][0],P[4][1],P[4][2]},{P[5][0],P[5][1],P[5][2]},{P[6][0],P[6][1],P[6][2]},{P[7][0],P[7][1],P[7][2]}}; face(0.90f,0.20f,0.20f,v); }
        { float v[4][3]={{P[1][0],P[1][1],P[1][2]},{P[0][0],P[0][1],P[0][2]},{P[3][0],P[3][1],P[3][2]},{P[2][0],P[2][1],P[2][2]}}; face(0.20f,0.80f,0.30f,v); }
        { float v[4][3]={{P[0][0],P[0][1],P[0][2]},{P[4][0],P[4][1],P[4][2]},{P[7][0],P[7][1],P[7][2]},{P[3][0],P[3][1],P[3][2]}}; face(0.25f,0.45f,0.95f,v); }
        { float v[4][3]={{P[5][0],P[5][1],P[5][2]},{P[1][0],P[1][1],P[1][2]},{P[2][0],P[2][1],P[2][2]},{P[6][0],P[6][1],P[6][2]}}; face(0.95f,0.80f,0.15f,v); }
        { float v[4][3]={{P[3][0],P[3][1],P[3][2]},{P[7][0],P[7][1],P[7][2]},{P[6][0],P[6][1],P[6][2]},{P[2][0],P[2][1],P[2][2]}}; face(0.85f,0.30f,0.85f,v); }
        { float v[4][3]={{P[4][0],P[4][1],P[4][2]},{P[0][0],P[0][1],P[0][2]},{P[1][0],P[1][1],P[1][2]},{P[5][0],P[5][1],P[5][2]}}; face(0.20f,0.85f,0.90f,v); }
        glEnd();
        glFinish();
        for(int y=0;y<H;y++)for(int x=0;x<W;x++){ unsigned char* s=buf+(((H-1-y)*W+x)*4); unsigned char* d=img+((y*W+x)*4); d[0]=s[2]; d[1]=s[1]; d[2]=s[0]; d[3]=0; }
        xcb_put_image(c,2,win,gc,W,H,0,0,0,24,W*H*4,img); xcb_flush(c);
        void* e=xcb_poll_for_event(c); (void)e;
        frames++;
        (frames==1)?sw("CUBE-F1\n"):0;
        (frames==80)?sw("CUBE-F80\n"):0;
    }
    return 0;
}
