static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static long lsys6(long n,long a,long b,long c,long d,long e,long f){long r;register long r10 __asm__("r10")=d;register long r8 __asm__("r8")=e;register long r9 __asm__("r9")=f;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c),"r"(r10),"r"(r8),"r"(r9):"rcx","r11","memory");return r;}
static const char DEV[]="/dev/fb0";
static const char BAD[]="wmbtn-BAD\n";
static unsigned int g_surf[100*70];
static unsigned char AR[32],CL[16],CC[16];
static unsigned char* g_fb;static unsigned int g_ll,g_W;static long g_fd;
static unsigned int px(unsigned int col,unsigned int row){return *(unsigned int*)(void*)(g_fb+(unsigned long)row*g_ll+(unsigned long)col*4);}
static int present(unsigned int color,unsigned int* ox,unsigned int* oy){for(int i=0;i<100*70;i++)g_surf[i]=color;for(int i=0;i<32;i++)AR[i]=0;*(unsigned long*)(void*)(AR+0)=(unsigned long)(void*)g_surf;*(unsigned int*)(void*)(AR+8)=100;*(unsigned int*)(void*)(AR+12)=70;lsys3(16,g_fd,0x41570001,(long)AR);*ox=*(unsigned int*)(void*)(AR+16);*oy=*(unsigned int*)(void*)(AR+20);return *(int*)(void*)(AR+24);}
static void click(unsigned int sx,unsigned int sy){for(int i=0;i<16;i++)CL[i]=0;*(unsigned int*)(void*)(CL+0)=sx;*(unsigned int*)(void*)(CL+4)=sy;*(int*)(void*)(CL+8)=1;lsys3(16,g_fd,0x41570002,(long)CL);}
void _start(void){g_fd=lsys3(2,(long)DEV,2,0);if(g_fd<0){lsys3(1,1,(long)BAD,(long)sizeof(BAD)-1);lsys3(60,1,0,0);__builtin_unreachable();}unsigned char fix[80]={0};lsys3(16,g_fd,0x4602,(long)fix);unsigned char var[160]={0};lsys3(16,g_fd,0x4600,(long)var);unsigned int smem=*(unsigned int*)(void*)(fix+24);g_ll=*(unsigned int*)(void*)(fix+48);g_W=*(unsigned int*)(void*)(var+0);g_fb=(unsigned char*)lsys6(9,0,smem,3,1,g_fd,0);
unsigned int axo,ayo;int ida=present(0xFF229944u,&axo,&ayo);unsigned int winw=104;unsigned int before=px(300,300);
click(axo+winw-40+8,ayo+12);unsigned int maxed=px(300,300);int maxok=(maxed!=before);
click(g_W-20+8,12);unsigned int afterclose=px(300,300);for(int i=0;i<16;i++)CC[i]=0;*(int*)(void*)(CC+0)=ida;int cl=(lsys3(16,g_fd,0x41570009,(long)CC),*(int*)(void*)(CC+4));int closeok=(afterclose==before)&&(cl==0);
unsigned int bxo,byo;int idb=present(0xFF2266CCu,&bxo,&byo);(void)idb;unsigned int shownB=px(bxo+30,byo+40);click(bxo+winw-60+8,byo+12);unsigned int hidB=px(bxo+30,byo+40);int minok=(shownB!=hidB)&&(hidB==before);
int ok=(ida>=0)&&maxok&&closeok&&minok;
if(ok){const char* m="wmbtn-17 titlebar-buttons-min-max-close mouse-driven (max+close+min routed)\n";int mi=0;while(m[mi])mi++;lsys3(1,1,(long)m,(long)mi);}else{lsys3(1,1,(long)BAD,(long)sizeof(BAD)-1);}
unsigned int cx,cy;int idc=present(0xFF33AA66u,&cx,&cy);(void)idc;for(int i=0;i<16;i++)CC[i]=0;*(int*)(void*)(CC+0)=idc;*(unsigned long*)(void*)(CC+8)=(unsigned long)(void*)"Buttons";lsys3(16,g_fd,0x4157000D,(long)CC);
present(0xFFCC8844u,&cx,&cy);while(1)lsys3(35,0,0,0);}
