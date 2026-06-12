static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static long lsys6(long n,long a,long b,long c,long d,long e,long f){long r;register long r10 __asm__("r10")=d;register long r8 __asm__("r8")=e;register long r9 __asm__("r9")=f;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c),"r"(r10),"r"(r8),"r"(r9):"rcx","r11","memory");return r;}
static const char DEV[]="/dev/fb0";
static const char BAD[]="wmsnap-BAD\n";
static unsigned int g_surf[100*70];
static unsigned char AR[32],SN[16],TI[16];
static unsigned char* g_fb;static unsigned int g_ll,g_W;static long g_fd;
static unsigned int px(unsigned int col,unsigned int row){return *(unsigned int*)(void*)(g_fb+(unsigned long)row*g_ll+(unsigned long)col*4);}
static int present(unsigned int color){for(int i=0;i<100*70;i++)g_surf[i]=color;for(int i=0;i<32;i++)AR[i]=0;*(unsigned long*)(void*)(AR+0)=(unsigned long)(void*)g_surf;*(unsigned int*)(void*)(AR+8)=100;*(unsigned int*)(void*)(AR+12)=70;lsys3(16,g_fd,0x41570001,(long)AR);return *(int*)(void*)(AR+24);}
static void snap(int id,int side){for(int i=0;i<16;i++)SN[i]=0;*(int*)(void*)(SN+0)=id;*(int*)(void*)(SN+4)=side;lsys3(16,g_fd,0x41570020,(long)SN);}
static void title(int id,const char* s){for(int i=0;i<16;i++)TI[i]=0;*(int*)(void*)(TI+0)=id;*(unsigned long*)(void*)(TI+8)=(unsigned long)(void*)s;lsys3(16,g_fd,0x4157000D,(long)TI);}
void _start(void){g_fd=lsys3(2,(long)DEV,2,0);if(g_fd<0){lsys3(1,1,(long)BAD,(long)sizeof(BAD)-1);lsys3(60,1,0,0);__builtin_unreachable();}unsigned char fix[80]={0};lsys3(16,g_fd,0x4602,(long)fix);unsigned char var[160]={0};lsys3(16,g_fd,0x4600,(long)var);unsigned int smem=*(unsigned int*)(void*)(fix+24);g_ll=*(unsigned int*)(void*)(fix+48);g_W=*(unsigned int*)(void*)(var+0);g_fb=(unsigned char*)lsys6(9,0,smem,3,1,g_fd,0);
int ida=present(0xFF229944u);unsigned int lc=100,rc=g_W*3u/4u,ry=400;unsigned int bgL=px(lc,ry),bgR=px(rc,ry);
snap(ida,1);unsigned int lL=px(lc,ry),lR=px(rc,ry);int leftok=(lL!=bgL)&&(lR==bgR);
snap(ida,2);unsigned int rL=px(lc,ry),rR=px(rc,ry);int rightok=(rL==bgL)&&(rR!=bgR);
snap(ida,0);unsigned int aL=px(lc,ry);int restok=(aL==bgL);
int ok=(ida>=0)&&leftok&&rightok&&restok;
if(ok){const char* m="wmsnap-17 window-snap-left-right-half (snap-L+snap-R+restore ok)\n";int mi=0;while(m[mi])mi++;lsys3(1,1,(long)m,(long)mi);}else{lsys3(1,1,(long)BAD,(long)sizeof(BAD)-1);}
title(ida,"Left");snap(ida,1);int idb=present(0xFF2266CCu);title(idb,"Right");snap(idb,2);
while(1)lsys3(35,0,0,0);}
