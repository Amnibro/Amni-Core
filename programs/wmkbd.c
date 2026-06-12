static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static long lsys6(long n,long a,long b,long c,long d,long e,long f){long r;register long r10 __asm__("r10")=d;register long r8 __asm__("r8")=e;register long r9 __asm__("r9")=f;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c),"r"(r10),"r"(r8),"r"(r9):"rcx","r11","memory");return r;}
static const char DEV[]="/dev/fb0";
static const char BAD[]="wmkbd-BAD\n";
static unsigned int g_surf[100*70];
static unsigned char AR[32],EV[16],TI[16],PL[20];
static unsigned char* g_fb;static unsigned int g_ll,g_W;static long g_fd;
static unsigned int px(unsigned int col,unsigned int row){return *(unsigned int*)(void*)(g_fb+(unsigned long)row*g_ll+(unsigned long)col*4);}
static int present(unsigned int color){for(int i=0;i<100*70;i++)g_surf[i]=color;for(int i=0;i<32;i++)AR[i]=0;*(unsigned long*)(void*)(AR+0)=(unsigned long)(void*)g_surf;*(unsigned int*)(void*)(AR+8)=100;*(unsigned int*)(void*)(AR+12)=70;lsys3(16,g_fd,0x41570001,(long)AR);return *(int*)(void*)(AR+24);}
static void inj(int type,int code,int value){for(int i=0;i<16;i++)EV[i]=0;*(int*)(void*)(EV+0)=type;*(int*)(void*)(EV+4)=code;*(int*)(void*)(EV+8)=value;lsys3(16,g_fd,0x41570006,(long)EV);}
static void csuper(int arrow){inj(1,125,1);inj(1,arrow,1);inj(1,arrow,0);inj(1,125,0);}
static void calt(int key){inj(1,56,1);inj(1,key,1);inj(1,key,0);inj(1,56,0);}
static void title(int id,const char* s){for(int i=0;i<16;i++)TI[i]=0;*(int*)(void*)(TI+0)=id;*(unsigned long*)(void*)(TI+8)=(unsigned long)(void*)s;lsys3(16,g_fd,0x4157000D,(long)TI);}
static int pfocus(int id){for(int i=0;i<20;i++)PL[i]=0;*(int*)(void*)(PL+0)=id;lsys3(16,g_fd,0x41570003,(long)PL);return *(int*)(void*)(PL+0);}
void _start(void){g_fd=lsys3(2,(long)DEV,2,0);if(g_fd<0){lsys3(1,1,(long)BAD,(long)sizeof(BAD)-1);lsys3(60,1,0,0);__builtin_unreachable();}unsigned char fix[80]={0};lsys3(16,g_fd,0x4602,(long)fix);unsigned char var[160]={0};lsys3(16,g_fd,0x4600,(long)var);unsigned int smem=*(unsigned int*)(void*)(fix+24);g_ll=*(unsigned int*)(void*)(fix+48);g_W=*(unsigned int*)(void*)(var+0);g_fb=(unsigned char*)lsys6(9,0,smem,3,1,g_fd,0);
int idA=present(0xFF229944u);title(idA,"Alpha");int idB=present(0xFF2266CCu);title(idB,"Beta");unsigned int rc=g_W*3u/4u,ry=400,bg0=px(rc,ry);
csuper(105);unsigned int lL=px(100,ry),lR=px(rc,ry);int snapok=(lL!=bg0)&&(lR==bg0);
calt(15);int fA=pfocus(idA),fB=pfocus(idB);int cycleok=(fA==1)&&(fB==0);
int ok=(idA>=0)&&(idB>=0)&&snapok&&cycleok;
if(ok){const char* m="wmkbd-17 keyboard-chords Super+Left-snaps-focused + Alt+Tab-cycles-focus\n";int mi=0;while(m[mi])mi++;lsys3(1,1,(long)m,(long)mi);}else{lsys3(1,1,(long)BAD,(long)sizeof(BAD)-1);}
csuper(106);
while(1)lsys3(35,0,0,0);}
