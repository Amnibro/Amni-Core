static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static long lsys6(long n,long a,long b,long c,long d,long e,long f){long r;register long r10 __asm__("r10")=d;register long r8 __asm__("r8")=e;register long r9 __asm__("r9")=f;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c),"r"(r10),"r"(r8),"r"(r9):"rcx","r11","memory");return r;}
static const char DEV[]="/dev/fb0";
static const char OKC[]="wmrealdrag-17 window-followed-evdev-pointer\n";
static const char BAD[]="wmrealdrag-BAD\n";
static unsigned int g_surf[100*70];
static unsigned char ARG[32];
static unsigned char EV[12];
static unsigned char* g_fb;static unsigned int g_ll;
static unsigned int px(unsigned int col,unsigned int row){return *(unsigned int*)(void*)(g_fb+(unsigned long)row*g_ll+(unsigned long)col*4);}
static void inject(long fd,int type,int code,int value){*(int*)(void*)(EV+0)=type;*(int*)(void*)(EV+4)=code;*(int*)(void*)(EV+8)=value;lsys3(16,fd,0x41570006,(long)EV);}
static void present(long fd,unsigned int color,unsigned int* ox,unsigned int* oy,int* id){for(int i=0;i<100*70;i++)g_surf[i]=color;for(int i=0;i<32;i++)ARG[i]=0;*(unsigned long*)(void*)(ARG+0)=(unsigned long)(void*)g_surf;*(unsigned int*)(void*)(ARG+8)=100;*(unsigned int*)(void*)(ARG+12)=70;lsys3(16,fd,0x41570001,(long)ARG);*ox=*(unsigned int*)(void*)(ARG+16);*oy=*(unsigned int*)(void*)(ARG+20);*id=*(int*)(void*)(ARG+24);}
void _start(void){long fd=lsys3(2,(long)DEV,2,0);if(fd<0){lsys3(1,1,(long)BAD,(long)sizeof(BAD)-1);lsys3(60,1,0,0);__builtin_unreachable();}unsigned char fix[80]={0};lsys3(16,fd,0x4602,(long)fix);unsigned char var[160]={0};lsys3(16,fd,0x4600,(long)var);unsigned int smem=*(unsigned int*)(void*)(fix+24);g_ll=*(unsigned int*)(void*)(fix+48);g_fb=(unsigned char*)lsys6(9,0,smem,3,1,fd,0);unsigned int ox,oy;int id;present(fd,0xFF00FF00u,&ox,&oy,&id);inject(fd,3,0,60);inject(fd,3,1,50);inject(fd,1,0x110,1);inject(fd,3,0,200);inject(fd,3,1,150);inject(fd,1,0x110,0);unsigned int np=px(192,176),op=px(50,50);int ok=(id>=0)&&(np==0xFF00FF00u)&&(op!=0xFF00FF00u);lsys3(1,1,(long)(ok?OKC:BAD),ok?(long)sizeof(OKC)-1:(long)sizeof(BAD)-1);lsys3(60,ok?0:1,0,0);__builtin_unreachable();}
