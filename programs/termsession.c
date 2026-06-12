static long lsys0(long n){long r;__asm__ volatile("syscall":"=a"(r):"a"(n):"rcx","r11","memory");return r;}
static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static long lsys6(long n,long a,long b,long c,long d,long e,long f){long r;register long r10 __asm__("r10")=d;register long r8 __asm__("r8")=e;register long r9 __asm__("r9")=f;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c),"r"(r10),"r"(r8),"r"(r9):"rcx","r11","memory");return r;}
static const char DEV[]="/dev/fb0";
static const char BBX[]="/bin/busybox";
static const char A0[]="busybox";
static const char A1[]="sh";
static const char A2[]="-c";
static const char C1[]="echo hello-amni";
static const char C2[]="echo $((6 + 11))";
static const char C3[]="echo bye-zz77";
static const char BAD[]="termsession-BAD\n";
static unsigned int g_surf[160*120];
static unsigned char AR[32],WR[32];
static char rb[256],pb[80];
static long g_fd;static int g_id;static unsigned char* g_fb;static unsigned int g_ll;
static unsigned int px(unsigned int col,unsigned int row){return *(unsigned int*)(void*)(g_fb+(unsigned long)row*g_ll+(unsigned long)col*4);}
static int bandcount(unsigned int ox,unsigned int oy,unsigned int rowi){int n=0;unsigned int y0=oy+30+rowi*10;for(unsigned int y=y0;y<y0+8;y++)for(unsigned int x=ox+6;x<ox+150;x++){(px(x,y)==0xFFFFFFFFu)?n++:0;}return n;}
static int contains(const char* hay,int hl,const char* nee){for(int i=0;i+4<hl;i++){int m=1;for(int j=0;j<4;j++)if(hay[i+j]!=nee[j])m=0;if(m)return 1;}return 0;}
static void conwrite(char* buf,int n){for(int q=0;q<32;q++)WR[q]=0;*(int*)(void*)(WR)=g_id;*(unsigned int*)(void*)(WR+4)=0xFFFFFFFFu;*(unsigned int*)(void*)(WR+8)=0xFF101820u;*(unsigned long*)(void*)(WR+16)=(unsigned long)(void*)buf;*(int*)(void*)(WR+24)=n;lsys3(16,g_fd,0x4157000B,(long)WR);}
static long runcmd(const char* cmd){int pi=0;pb[pi++]='$';pb[pi++]=' ';for(int k=0;cmd[k];k++)pb[pi++]=cmd[k];pb[pi++]='\n';conwrite(pb,pi);int pf[2]={-1,-1};lsys3(22,(long)pf,0,0);long pid=lsys0(57);if(pid==0){lsys3(33,pf[1],1,0);char* av[5];av[0]=(char*)A0;av[1]=(char*)A1;av[2]=(char*)A2;av[3]=(char*)cmd;av[4]=0;lsys3(59,(long)BBX,(long)av,0);lsys3(60,127,0,0);__builtin_unreachable();}int st=0;lsys3(61,pid,(long)&st,0);long n=lsys3(0,pf[0],(long)rb,256);(n>0)?conwrite(rb,(int)n):(void)0;return n;}
void _start(void){g_fd=lsys3(2,(long)DEV,2,0);if(g_fd<0){lsys3(1,2,(long)BAD,(long)sizeof(BAD)-1);lsys3(60,1,0,0);__builtin_unreachable();}unsigned char fix[80]={0};lsys3(16,g_fd,0x4602,(long)fix);unsigned int smem=*(unsigned int*)(void*)(fix+24);g_ll=*(unsigned int*)(void*)(fix+48);g_fb=(unsigned char*)lsys6(9,0,smem,3,1,g_fd,0);for(int i=0;i<160*120;i++)g_surf[i]=0xFF101820u;for(int i=0;i<32;i++)AR[i]=0;*(unsigned long*)(void*)(AR+0)=(unsigned long)(void*)g_surf;*(unsigned int*)(void*)(AR+8)=160;*(unsigned int*)(void*)(AR+12)=120;lsys3(16,g_fd,0x41570001,(long)AR);unsigned int ox=*(unsigned int*)(void*)(AR+16),oy=*(unsigned int*)(void*)(AR+20);g_id=*(int*)(void*)(AR+24);runcmd(C1);runcmd(C2);long n3=runcmd(C3);int last=contains(rb,(int)n3,"zz77");int rows=0;for(unsigned int k=0;k<6;k++)rows+=(bandcount(ox,oy,k)>0)?1:0;int ok=(g_id>=0)&&(rows>=5)&&last;{const char* m=ok?"termsession-17 three-shell-commands-transcript rows=":"termsession-DBG rows=";int mi=0;char b[80];while(m[mi]){b[mi]=m[mi];mi++;}b[mi++]='0'+rows;const char* m2=" last=";int k=0;while(m2[k])b[mi++]=m2[k++];b[mi++]='0'+last;b[mi++]='\n';lsys3(1,2,(long)b,(long)mi);}lsys3(60,ok?0:1,0,0);__builtin_unreachable();}
