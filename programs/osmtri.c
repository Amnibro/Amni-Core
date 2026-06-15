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
static long sw(const char* m){int n=0;while(m[n])n++;long r;__asm__ volatile("syscall":"=a"(r):"a"(1L),"D"(1L),"S"((long)m),"d"((long)n):"rcx","r11","memory");return r;}
static void hx(unsigned v,char* o){const char* h="0123456789abcdef";for(int i=0;i<8;i++)o[i]=h[(v>>((7-i)*4))&15];}
static unsigned char buf[200*200*4];
int main(void){
    void* ctx=OSMesaCreateContext(0x1908,0);
    if(!ctx){ sw("OSM-CTX-FAIL\n"); return 1; }
    sw("OSM-CTX-OK\n");
    if(!OSMesaMakeCurrent(ctx,buf,0x1401,200,200)){ sw("OSM-CUR-FAIL\n"); return 1; }
    sw("OSM-CUR-OK\n");
    glViewport(0,0,200,200);
    glClearColor(0.1f,0.1f,0.35f,1.0f);
    glClear(0x4000);
    glColor3f(0.2f,0.9f,0.4f);
    glBegin(0x0004); glVertex2f(-0.7f,-0.7f); glVertex2f(0.7f,-0.7f); glVertex2f(0.0f,0.8f); glEnd();
    glFinish();
    unsigned ci=(100*200+100)*4, ei=(4*200+4)*4;
    char o[40]; for(int i=0;i<40;i++)o[i]=0; o[0]='C';o[1]='=';hx((buf[ci]<<24)|(buf[ci+1]<<16)|(buf[ci+2]<<8)|buf[ci+3],o+2); o[10]=' ';o[11]='E';o[12]='=';hx((buf[ei]<<24)|(buf[ei+1]<<16)|(buf[ei+2]<<8)|buf[ei+3],o+13); o[21]='\n'; sw(o);
    (buf[ci+1]>120&&buf[ci+1]>buf[ci]&&buf[ei+2]>buf[ei+1])?sw("OSM-TRI-OK\n"):sw("OSM-TRI-CHECK\n");
    return 0;
}
