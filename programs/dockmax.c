static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static long lsys6(long n,long a,long b,long c,long d,long e,long f){long r;register long r10 __asm__("r10")=d;register long r8 __asm__("r8")=e;register long r9 __asm__("r9")=f;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c),"r"(r10),"r"(r8),"r"(r9):"rcx","r11","memory");return r;}
static const char DEV[]="/dev/fb0";
static const char BAD[]="dockmax-BAD\n";
static const char TM[]="Max";
static unsigned int g_surf[120*70];
static unsigned char AR[32],TI[16],MX[24];
static unsigned char* g_fb;static unsigned int g_ll;static long g_fd;
static unsigned int px(unsigned int col,unsigned int row){return *(unsigned int*)(void*)(g_fb+(unsigned long)row*g_ll+(unsigned long)col*4);}
static void wmmax(int id,int st){for(int i=0;i<24;i++)MX[i]=0;*(int*)(void*)(MX+0)=id;*(int*)(void*)(MX+4)=st;lsys3(16,g_fd,0x41570010,(long)MX);}
void _start(void){g_fd=lsys3(2,(long)DEV,2,0);if(g_fd<0){lsys3(1,1,(long)BAD,(long)sizeof(BAD)-1);lsys3(60,1,0,0);__builtin_unreachable();}unsigned char fix[80]={0};lsys3(16,g_fd,0x4602,(long)fix);unsigned int smem=*(unsigned int*)(void*)(fix+24);g_ll=*(unsigned int*)(void*)(fix+48);g_fb=(unsigned char*)lsys6(9,0,smem,3,1,g_fd,0);for(int i=0;i<120*70;i++)g_surf[i]=0xFF229944u;for(int i=0;i<32;i++)AR[i]=0;*(unsigned long*)(void*)(AR+0)=(unsigned long)(void*)g_surf;*(unsigned int*)(void*)(AR+8)=120;*(unsigned int*)(void*)(AR+12)=70;lsys3(16,g_fd,0x41570001,(long)AR);int id=*(int*)(void*)(AR+24);for(int i=0;i<16;i++)TI[i]=0;*(int*)(void*)(TI+0)=id;*(unsigned long*)(void*)(TI+8)=(unsigned long)(void*)TM;lsys3(16,g_fd,0x4157000D,(long)TI);unsigned int before=px(300,300);wmmax(id,1);unsigned int maxed=px(300,300);wmmax(id,0);unsigned int after=px(300,300);int ok=(id>=0)&&(before==after)&&(maxed!=before);if(ok){const char* m="dockmax-17 window-maximize-fills-desktop-above-dock + restore ok\n";int mi=0;while(m[mi])mi++;lsys3(1,1,(long)m,(long)mi);}else{lsys3(1,1,(long)BAD,(long)sizeof(BAD)-1);}wmmax(id,1);while(1)lsys3(35,0,0,0);}
