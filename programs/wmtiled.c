static long lsys0(long n){long r;__asm__ volatile("syscall":"=a"(r):"a"(n):"rcx","r11","memory");return r;}
static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static long lsys6(long n,long a,long b,long c,long d,long e,long f){long r;register long r10 __asm__("r10")=d;register long r8 __asm__("r8")=e;register long r9 __asm__("r9")=f;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c),"r"(r10),"r"(r8),"r"(r9):"rcx","r11","memory");return r;}
static const char DEV[]="/dev/fb0";
static const char BAD[]="wmtiled-BAD\n";
static unsigned int g_surf[100*60];
static unsigned char AR[32],MV[24],WR[32],TI[16];
static char ba[64],bb[64],bc[64];
static long g_fd;static unsigned char* g_fb;static unsigned int g_ll;
static unsigned int px(unsigned int col,unsigned int row){return *(unsigned int*)(void*)(g_fb+(unsigned long)row*g_ll+(unsigned long)col*4);}
static int bandrows(unsigned int ox,unsigned int oy){int rows=0;for(unsigned int k=0;k<5;k++){int c=0;unsigned int y0=oy+30+k*10;for(unsigned int y=y0;y<y0+8;y++)for(unsigned int x=ox+6;x<ox+96;x++)if(px(x,y)==0xFFFFFFFFu)c++;rows+=(c>0)?1:0;}return rows;}
static int present(void){for(int i=0;i<100*60;i++)g_surf[i]=0xFF101820u;for(int i=0;i<32;i++)AR[i]=0;*(unsigned long*)(void*)(AR+0)=(unsigned long)(void*)g_surf;*(unsigned int*)(void*)(AR+8)=100;*(unsigned int*)(void*)(AR+12)=60;lsys3(16,g_fd,0x41570001,(long)AR);return *(int*)(void*)(AR+24);}
static void move(int id,unsigned int x,unsigned int y){for(int i=0;i<24;i++)MV[i]=0;*(int*)(void*)(MV+0)=id;*(unsigned int*)(void*)(MV+4)=x;*(unsigned int*)(void*)(MV+8)=y;lsys3(16,g_fd,0x41570004,(long)MV);}
static void title(int id,const char* s){for(int i=0;i<16;i++)TI[i]=0;*(int*)(void*)(TI+0)=id;*(unsigned long*)(void*)(TI+8)=(unsigned long)(void*)s;lsys3(16,g_fd,0x4157000D,(long)TI);}
static void wwrite(int id,char* buf,int n){for(int q=0;q<32;q++)WR[q]=0;*(int*)(void*)(WR)=id;*(unsigned int*)(void*)(WR+4)=0xFFFFFFFFu;*(unsigned int*)(void*)(WR+8)=0xFF101820u;*(unsigned long*)(void*)(WR+16)=(unsigned long)(void*)buf;*(int*)(void*)(WR+24)=n;lsys3(16,g_fd,0x4157000B,(long)WR);}
static void kid(int wfd,const char* l0,const char* l1,const char* l2,int code){int n0=0,n1=0,n2=0;while(l0[n0])n0++;while(l1[n1])n1++;while(l2[n2])n2++;lsys3(1,wfd,(long)l0,n0);lsys0(24);lsys3(1,wfd,(long)l1,n1);lsys0(24);lsys3(1,wfd,(long)l2,n2);lsys0(24);lsys3(60,code,0,0);__builtin_unreachable();}
void _start(void){g_fd=lsys3(2,(long)DEV,2,0);if(g_fd<0){lsys3(1,1,(long)BAD,(long)sizeof(BAD)-1);lsys3(60,1,0,0);__builtin_unreachable();}unsigned char fix[80]={0};lsys3(16,g_fd,0x4602,(long)fix);unsigned int smem=*(unsigned int*)(void*)(fix+24);g_ll=*(unsigned int*)(void*)(fix+48);g_fb=(unsigned char*)lsys6(9,0,smem,3,1,g_fd,0);
int idA=present(),idB=present(),idC=present();unsigned int ax=60,ay=80,bx=300,by=80,cx=540,cy=80;move(idA,ax,ay);move(idB,bx,by);move(idC,cx,cy);title(idA,"Browser");title(idB,"Claude");title(idC,"Steam");
int pfA[2]={-1,-1},pfB[2]={-1,-1},pfC[2]={-1,-1};lsys3(22,(long)pfA,0,0);lsys3(22,(long)pfB,0,0);lsys3(22,(long)pfC,0,0);
long p1=lsys0(57);if(p1==0)kid(pfA[1],"GET amni\n","200 OK\n","render\n",5);
long p2=lsys0(57);if(p2==0)kid(pfB[1],"prompt\n","tool run\n","reply\n",6);
long p3=lsys0(57);if(p3==0)kid(pfC[1],"library\n","launch\n","playing\n",7);
int gA=0,gB=0,gC=0;for(int i=0;i<15;i++){lsys0(24);long nA=lsys3(0,pfA[0],(long)ba,64);(nA>0)?(gA++,wwrite(idA,ba,(int)nA),0):0;long nB=lsys3(0,pfB[0],(long)bb,64);(nB>0)?(gB++,wwrite(idB,bb,(int)nB),0):0;long nC=lsys3(0,pfC[0],(long)bc,64);(nC>0)?(gC++,wwrite(idC,bc,(int)nC),0):0;}
int rA=bandrows(ax,ay),rB=bandrows(bx,by),rC=bandrows(cx,cy);int s1=0,s2=0,s3=0;long w1=lsys3(61,p1,(long)&s1,0),w2=lsys3(61,p2,(long)&s2,0),w3=lsys3(61,p3,(long)&s3,0);(void)w2;(void)w3;
int ok=(idA>=0)&&(idB>=0)&&(idC>=0)&&(gA>=3)&&(gB>=3)&&(gC>=3)&&(rA>=3)&&(rB>=3)&&(rC>=3)&&(w1==p1);
if(ok){char b[96];const char* m="wmtiled-17 three-concurrent-programs-tiled gABC=";int mi=0;while(m[mi]){b[mi]=m[mi];mi++;}b[mi++]='0'+gA;b[mi++]='0'+gB;b[mi++]='0'+gC;const char* m2=" rABC=";int k=0;while(m2[k])b[mi++]=m2[k++];b[mi++]='0'+rA;b[mi++]='0'+rB;b[mi++]='0'+rC;b[mi++]='\n';lsys3(1,1,(long)b,(long)mi);}else{lsys3(1,1,(long)BAD,(long)sizeof(BAD)-1);}
while(1)lsys3(35,0,0,0);}
