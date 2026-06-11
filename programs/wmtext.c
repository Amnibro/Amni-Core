static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static long lsys6(long n,long a,long b,long c,long d,long e,long f){long r;register long r10 __asm__("r10")=d;register long r8 __asm__("r8")=e;register long r9 __asm__("r9")=f;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c),"r"(r10),"r"(r8),"r"(r9):"rcx","r11","memory");return r;}
static const char DEV[]="/dev/fb0";
static const char OKC[]="wmtext-17 text-rendered-in-window\n";
static const char BAD[]="wmtext-BAD\n";
static const char LBL[]="Amni 17";
static unsigned int g_surf[140*50];
static unsigned char ARG[32];
static unsigned char TXT[24];
static unsigned char* g_fb;static unsigned int g_ll;
static unsigned int px(unsigned int col,unsigned int row){return *(unsigned int*)(void*)(g_fb+(unsigned long)row*g_ll+(unsigned long)col*4);}
void _start(void){long fd=lsys3(2,(long)DEV,2,0);if(fd<0){lsys3(1,1,(long)BAD,(long)sizeof(BAD)-1);lsys3(60,1,0,0);__builtin_unreachable();}unsigned char fix[80]={0};lsys3(16,fd,0x4602,(long)fix);unsigned char var[160]={0};lsys3(16,fd,0x4600,(long)var);unsigned int smem=*(unsigned int*)(void*)(fix+24);g_ll=*(unsigned int*)(void*)(fix+48);g_fb=(unsigned char*)lsys6(9,0,smem,3,1,fd,0);for(int i=0;i<140*50;i++)g_surf[i]=0xFF112233u;for(int i=0;i<32;i++)ARG[i]=0;*(unsigned long*)(void*)(ARG+0)=(unsigned long)(void*)g_surf;*(unsigned int*)(void*)(ARG+8)=140;*(unsigned int*)(void*)(ARG+12)=50;lsys3(16,fd,0x41570001,(long)ARG);unsigned int ox=*(unsigned int*)(void*)(ARG+16),oy=*(unsigned int*)(void*)(ARG+20);int id=*(int*)(void*)(ARG+24);for(int i=0;i<24;i++)TXT[i]=0;*(int*)(void*)(TXT+0)=id;*(int*)(void*)(TXT+4)=8;*(int*)(void*)(TXT+8)=8;*(unsigned int*)(void*)(TXT+12)=0xFFFFFFFFu;*(unsigned long*)(void*)(TXT+16)=(unsigned long)(void*)LBL;lsys3(16,fd,0x41570007,(long)TXT);int white=0;for(unsigned int row=oy+34;row<oy+50;row++)for(unsigned int col=ox+10;col<ox+122;col++)if(px(col,row)==0xFFFFFFFFu)white++;int ok=(id>=0)&&(white>=20);lsys3(1,1,(long)(ok?OKC:BAD),ok?(long)sizeof(OKC)-1:(long)sizeof(BAD)-1);lsys3(60,ok?0:1,0,0);__builtin_unreachable();}
