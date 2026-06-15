extern void* eglGetPlatformDisplay(unsigned,void*,const void*);
extern void* eglGetDisplay(void*);
extern unsigned eglInitialize(void*,int*,int*);
extern unsigned eglChooseConfig(void*,const int*,void**,int,int*);
extern unsigned eglBindAPI(unsigned);
extern void* eglCreateContext(void*,void*,void*,const int*);
extern unsigned eglMakeCurrent(void*,void*,void*,void*);
extern unsigned eglGetError(void);
static long sw(const char* m){int n=0;while(m[n])n++;long r;__asm__ volatile("syscall":"=a"(r):"a"(1L),"D"(1L),"S"((long)m),"d"((long)n):"rcx","r11","memory");return r;}
static void emit(const char* tag,unsigned v){ char o[40]; int i=0; while(tag[i]){o[i]=tag[i];i++;} const char* h="0123456789abcdef"; for(int k=0;k<8;k++)o[i+k]=h[(v>>((7-k)*4))&15]; o[i+8]='\n'; o[i+9]=0; sw(o); }
int main(void){
    sw("EGL-START\n");
    void* dpy=eglGetPlatformDisplay(0x31DD,(void*)0,0);
    if(!dpy){ dpy=eglGetDisplay((void*)0); }
    if(!dpy){ emit("EGL-DPY-FAIL e=",eglGetError()); return 1; }
    sw("EGL-DPY-OK\n");
    int maj=0,min=0;
    if(!eglInitialize(dpy,&maj,&min)){ emit("EGL-INIT-FAIL e=",eglGetError()); return 1; }
    emit("EGL-INIT-OK v=",(unsigned)(maj*256+min));
    eglBindAPI(0x30A2);
    int cfgattr[5]={0x3033,0x0001,0x3040,0x0008,0x3038};
    void* cfg=0; int n=0;
    if(!eglChooseConfig(dpy,cfgattr,&cfg,1,&n)||n<1){ emit("EGL-CFG-N e=",(unsigned)n); emit("EGL-CFG-FAIL e=",eglGetError()); return 1; }
    emit("EGL-CFG-OK n=",(unsigned)n);
    sw("EGL-CFG-OK\n");
    int ctxattr[1]={0x3038};
    void* ctx=eglCreateContext(dpy,cfg,(void*)0,ctxattr);
    if(!ctx){ emit("EGL-CTX-FAIL e=",eglGetError()); return 1; }
    sw("EGL-CTX-OK\n");
    if(!eglMakeCurrent(dpy,(void*)0,(void*)0,ctx)){ emit("EGL-CUR-FAIL e=",eglGetError()); return 1; }
    sw("EGL-CUR-OK\n");
    return 0;
}
