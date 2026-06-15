extern void* OSMesaCreateContext(unsigned,void*);
extern int OSMesaMakeCurrent(void*,void*,unsigned,int,int);
extern void glClearColor(float,float,float,float);
extern void glClear(unsigned);
extern void glColor3f(float,float,float);
extern void glBegin(unsigned);
extern void glEnd(void);
extern void glVertex2f(float,float);
extern void glFinish(void);
extern void glViewport(int,int,int,int);
extern void* xcb_connect(const char*,int*);
extern int xcb_connection_has_error(void*);
extern unsigned xcb_generate_id(void*);
extern unsigned xcb_create_window(void*,unsigned char,unsigned,unsigned,short,short,unsigned short,unsigned short,unsigned short,unsigned short,unsigned,unsigned,const void*);
extern unsigned xcb_create_gc(void*,unsigned,unsigned,unsigned,const void*);
extern unsigned xcb_map_window(void*,unsigned);
extern unsigned xcb_put_image(void*,unsigned char,unsigned,unsigned,unsigned short,unsigned short,short,short,unsigned char,unsigned char,unsigned,const void*);
extern int xcb_flush(void*);
extern void* xcb_wait_for_event(void*);
static long sw(const char* m){int n=0;while(m[n])n++;long r;__asm__ volatile("syscall":"=a"(r):"a"(1L),"D"(1L),"S"((long)m),"d"((long)n):"rcx","r11","memory");return r;}
static void hx(unsigned v,char* o){const char* h="0123456789abcdef";for(int i=0;i<8;i++)o[i]=h[(v>>((7-i)*4))&15];}
#define W 200
#define H 200
static unsigned char buf[W*H*4];
static unsigned char img[W*H*4];
int main(void){
    void* ctx=OSMesaCreateContext(0x1908,0);
    if(!ctx){ sw("OSM-CTX-FAIL\n"); return 1; }
    sw("OSM-CTX-OK\n");
    if(!OSMesaMakeCurrent(ctx,buf,0x1401,W,H)){ sw("OSM-CUR-FAIL\n"); return 1; }
    sw("OSM-CUR-OK\n");
    glViewport(0,0,W,H);
    glClearColor(0.10f,0.12f,0.40f,1.0f);
    glClear(0x4000);
    glColor3f(0.95f,0.55f,0.15f);
    glBegin(0x0004); glVertex2f(-0.8f,-0.7f); glVertex2f(0.8f,-0.7f); glVertex2f(0.0f,0.85f); glEnd();
    glFinish();
    unsigned ci=(100*W+100)*4, ei=(4*W+4)*4;
    char o[40]; for(int i=0;i<40;i++)o[i]=0; o[0]='C';o[1]='=';hx((buf[ci]<<24)|(buf[ci+1]<<16)|(buf[ci+2]<<8)|buf[ci+3],o+2); o[10]=' ';o[11]='E';o[12]='=';hx((buf[ei]<<24)|(buf[ei+1]<<16)|(buf[ei+2]<<8)|buf[ei+3],o+13); o[21]='\n'; sw(o);
    (buf[ci]>140&&buf[ci]>buf[ci+2]&&buf[ei+2]>buf[ei])?sw("OSM-TRI-OK\n"):sw("OSM-TRI-CHECK\n");
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){ unsigned char* s=buf+(((H-1-y)*W+x)*4); unsigned char* d=img+((y*W+x)*4); d[0]=s[2]; d[1]=s[1]; d[2]=s[0]; d[3]=0; }
    void* c=xcb_connect(":0",0);
    if(!c||xcb_connection_has_error(c)){ sw("X-ERR\n"); return 0; }
    unsigned win=xcb_generate_id(c), gc=xcb_generate_id(c);
    unsigned wv[1]={0x101828};
    xcb_create_window(c,0,win,0x26b,60,40,W,H,0,1,0x21,0x2,wv);
    xcb_create_gc(c,gc,win,0,0);
    xcb_map_window(c,win);
    xcb_flush(c);
    void* e0=xcb_wait_for_event(c); (void)e0;
    for(int i=0;i<3;i++){ xcb_put_image(c,2,win,gc,W,H,0,0,0,24,W*H*4,img); xcb_flush(c); }
    sw("X-PUTIMG\n");
    for(;;){ void* e=xcb_wait_for_event(c); (void)e; }
    return 0;
}
