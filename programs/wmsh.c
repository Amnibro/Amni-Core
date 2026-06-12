static long lsys0(long n){long r;__asm__ volatile("syscall":"=a"(r):"a"(n):"rcx","r11","memory");return r;}
static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static long lsys6(long n,long a,long b,long c,long d,long e,long f){long r;register long r10 __asm__("r10")=d;register long r8 __asm__("r8")=e;register long r9 __asm__("r9")=f;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c),"r"(r10),"r"(r8),"r"(r9):"rcx","r11","memory");return r;}
static const char DEV[]="/dev/fb0";
static const char BBX[]="/bin/busybox";
static const char A0[]="busybox";
static const char A1[]="sh";
static const char A2[]="-c";
static const char CMD[]="echo START17; for i in a b c; do echo row-$i; done; echo end99";
static const char BAD[]="wmsh-BAD\n";
static unsigned int g_surf[160*120];
static unsigned char AR[32],WR[32];
static char rb[512];
static unsigned char* g_fb;static unsigned int g_ll;
static unsigned int px(unsigned int col,unsigned int row){return *(unsigned int*)(void*)(g_fb+(unsigned long)row*g_ll+(unsigned long)col*4);}
static int bandcount(unsigned int ox,unsigned int oy,unsigned int rowi){int n=0;unsigned int y0=oy+30+rowi*10;for(unsigned int y=y0;y<y0+8;y++)for(unsigned int x=ox+6;x<ox+150;x++){unsigned int p=px(x,y);(p==0xFFFFFFFFu)?n++:0;}return n;}
static int contains(const char* hay,int hl,const char* nee){for(int i=0;i+5<hl;i++){int m=1;for(int j=0;j<5;j++)if(hay[i+j]!=nee[j])m=0;if(m)return 1;}return 0;}
void _start(void){long fd=lsys3(2,(long)DEV,2,0);if(fd<0){lsys3(1,2,(long)BAD,(long)sizeof(BAD)-1);lsys3(60,1,0,0);__builtin_unreachable();}unsigned char fix[80]={0};lsys3(16,fd,0x4602,(long)fix);unsigned int smem=*(unsigned int*)(void*)(fix+24);g_ll=*(unsigned int*)(void*)(fix+48);g_fb=(unsigned char*)lsys6(9,0,smem,3,1,fd,0);for(int i=0;i<160*120;i++)g_surf[i]=0xFF101820u;for(int i=0;i<32;i++)AR[i]=0;*(unsigned long*)(void*)(AR+0)=(unsigned long)(void*)g_surf;*(unsigned int*)(void*)(AR+8)=160;*(unsigned int*)(void*)(AR+12)=120;lsys3(16,fd,0x41570001,(long)AR);unsigned int ox=*(unsigned int*)(void*)(AR+16),oy=*(unsigned int*)(void*)(AR+20);int id=*(int*)(void*)(AR+24);int pout[2]={-1,-1};lsys3(22,(long)pout,0,0);long pid=lsys0(57);if(pid==0){lsys3(33,pout[1],1,0);char* av[5];av[0]=(char*)A0;av[1]=(char*)A1;av[2]=(char*)A2;av[3]=(char*)CMD;av[4]=0;lsys3(59,(long)BBX,(long)av,0);lsys3(60,127,0,0);__builtin_unreachable();}int st=0;long w=lsys3(61,pid,(long)&st,0);long n=lsys3(0,pout[0],(long)rb,512);if(n>0){for(int q=0;q<32;q++)WR[q]=0;*(int*)(void*)(WR)=id;*(unsigned int*)(void*)(WR+4)=0xFFFFFFFFu;*(unsigned int*)(void*)(WR+8)=0xFF101820u;*(unsigned long*)(void*)(WR+16)=(unsigned long)(void*)rb;*(int*)(void*)(WR+24)=(int)n;lsys3(16,fd,0x4157000B,(long)WR);}int rows=0;for(unsigned int k=0;k<6;k++)rows+=(bandcount(ox,oy,k)>0)?1:0;int hasend=contains(rb,(int)n,"end99");int ok=(id>=0)&&(w==pid)&&(n>0)&&(rows>=4)&&hasend;{const char* m=ok?"wmsh-17 busybox-sh-ran-script-in-window n=":"wmsh-DBG n=";int mi=0;char b[80];while(m[mi]){b[mi]=m[mi];mi++;}b[mi++]='0'+(int)(n/100%10);b[mi++]='0'+(int)(n/10%10);b[mi++]='0'+(int)(n%10);const char* m2=" rows=";int k=0;while(m2[k])b[mi++]=m2[k++];b[mi++]='0'+rows;const char* m3=" end=";k=0;while(m3[k])b[mi++]=m3[k++];b[mi++]='0'+hasend;b[mi++]='\n';lsys3(1,2,(long)b,(long)mi);}lsys3(60,ok?0:1,0,0);__builtin_unreachable();}
