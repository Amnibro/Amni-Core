static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static long lsys6(long n,long a,long b,long c,long d,long e,long f){long r;register long r10 __asm__("r10")=d;register long r8 __asm__("r8")=e;register long r9 __asm__("r9")=f;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c),"r"(r10),"r"(r8),"r"(r9):"rcx","r11","memory");return r;}
static const char DEV[]="/dev/fb0";
static const char BAD[]="wmcolor-BAD\n";
static const char L0[]="red line";
static const char L1[]="green line";
static const char L2[]="blue line";
static unsigned int g_surf[160*100];
static unsigned char AR[32],PA[24];
static unsigned char* g_fb;static unsigned int g_ll;
static unsigned int px(unsigned int col,unsigned int row){return *(unsigned int*)(void*)(g_fb+(unsigned long)row*g_ll+(unsigned long)col*4);}
static int bandc(unsigned int ox,unsigned int oy,unsigned int rowi,unsigned int color){int n=0;unsigned int y0=oy+30+rowi*10;for(unsigned int y=y0;y<y0+8;y++)for(unsigned int x=ox+6;x<ox+150;x++)if(px(x,y)==color)n++;return n;}
static long g_fd;static int g_id;
static void puts1(unsigned int fg,const char* s){for(int i=0;i<24;i++)PA[i]=0;*(int*)(void*)(PA+0)=g_id;*(unsigned int*)(void*)(PA+4)=fg;*(unsigned int*)(void*)(PA+8)=0xFF101820u;*(unsigned long*)(void*)(PA+16)=(unsigned long)(void*)s;lsys3(16,g_fd,0x4157000A,(long)PA);}
void _start(void){g_fd=lsys3(2,(long)DEV,2,0);if(g_fd<0){lsys3(1,1,(long)BAD,(long)sizeof(BAD)-1);lsys3(60,1,0,0);__builtin_unreachable();}unsigned char fix[80]={0};lsys3(16,g_fd,0x4602,(long)fix);unsigned int smem=*(unsigned int*)(void*)(fix+24);g_ll=*(unsigned int*)(void*)(fix+48);g_fb=(unsigned char*)lsys6(9,0,smem,3,1,g_fd,0);for(int i=0;i<160*100;i++)g_surf[i]=0xFF101820u;for(int i=0;i<32;i++)AR[i]=0;*(unsigned long*)(void*)(AR+0)=(unsigned long)(void*)g_surf;*(unsigned int*)(void*)(AR+8)=160;*(unsigned int*)(void*)(AR+12)=100;lsys3(16,g_fd,0x41570001,(long)AR);unsigned int ox=*(unsigned int*)(void*)(AR+16),oy=*(unsigned int*)(void*)(AR+20);g_id=*(int*)(void*)(AR+24);unsigned int RED=0xFFFF4040u,GRN=0xFF40FF40u,BLU=0xFF4080FFu;puts1(RED,L0);puts1(GRN,L1);puts1(BLU,L2);int r0=bandc(ox,oy,0,RED),g1=bandc(ox,oy,1,GRN),b2=bandc(ox,oy,2,BLU);int ok=(g_id>=0)&&(r0>0)&&(g1>0)&&(b2>0);if(ok){const char* m="wmcolor-17 three-colored-lines r=";int mi=0;char b[64];while(m[mi]){b[mi]=m[mi];mi++;}b[mi++]='0'+(r0/10)%10;b[mi++]='0'+r0%10;const char* m2=" g=";int k=0;while(m2[k])b[mi++]=m2[k++];b[mi++]='0'+(g1/10)%10;b[mi++]='0'+g1%10;const char* m3=" b=";k=0;while(m3[k])b[mi++]=m3[k++];b[mi++]='0'+(b2/10)%10;b[mi++]='0'+b2%10;b[mi++]='\n';lsys3(1,1,(long)b,(long)mi);}else{lsys3(1,1,(long)BAD,(long)sizeof(BAD)-1);}lsys3(60,ok?0:1,0,0);__builtin_unreachable();}
