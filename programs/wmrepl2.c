static long lsys0(long n){long r;__asm__ volatile("syscall":"=a"(r):"a"(n):"rcx","r11","memory");return r;}
static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static long lsys6(long n,long a,long b,long c,long d,long e,long f){long r;register long r10 __asm__("r10")=d;register long r8 __asm__("r8")=e;register long r9 __asm__("r9")=f;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c),"r"(r10),"r"(r8),"r"(r9):"rcx","r11","memory");return r;}
static const char DEV[]="/dev/fb0";
static const char INP[]="/dev/input/event0";
static const char BBX[]="/bin/busybox";
static const char A0[]="busybox";
static const char A1[]="sh";
static const char A2[]="-c";
static const char C1[]="echo aa11";
static const char C2[]="echo $((6 + 11))";
static const char C3[]="echo bye77";
static const char BAD[]="wmrepl2-BAD\n";
static unsigned int g_surf[160*120];
static unsigned char AR[32],WR[32],KE[12];
static char linebuf[80],rb[256],ebuf[768];
static int g_li;
static long g_fd,g_ifd;static int g_id;static unsigned char* g_fb;static unsigned int g_ll;
static unsigned int px(unsigned int col,unsigned int row){return *(unsigned int*)(void*)(g_fb+(unsigned long)row*g_ll+(unsigned long)col*4);}
static int bandcount(unsigned int ox,unsigned int oy,unsigned int rowi){int n=0;unsigned int y0=oy+30+rowi*10;for(unsigned int y=y0;y<y0+8;y++)for(unsigned int x=ox+6;x<ox+150;x++){(px(x,y)==0xFFFFFFFFu)?n++:0;}return n;}
static int contains(const char* hay,int hl,const char* nee){for(int i=0;i+4<hl;i++){int m=1;for(int j=0;j<4;j++)if(hay[i+j]!=nee[j])m=0;if(m)return 1;}return 0;}
static void conwrite(char* buf,int n){for(int q=0;q<32;q++)WR[q]=0;*(int*)(void*)(WR)=g_id;*(unsigned int*)(void*)(WR+4)=0xFFFFFFFFu;*(unsigned int*)(void*)(WR+8)=0xFF101820u;*(unsigned long*)(void*)(WR+16)=(unsigned long)(void*)buf;*(int*)(void*)(WR+24)=n;lsys3(16,g_fd,0x4157000B,(long)WR);}
static void key(int c){for(int i=0;i<12;i++)KE[i]=0;*(int*)(void*)(KE+0)=1;*(int*)(void*)(KE+4)=c;*(int*)(void*)(KE+8)=1;lsys3(16,g_fd,0x4157000F,(long)KE);}
static long runline(void){char nl[1];nl[0]='\n';conwrite(nl,1);int pf[2]={-1,-1};lsys3(22,(long)pf,0,0);long pid=lsys0(57);if(pid==0){lsys3(33,pf[1],1,0);char* av[5];av[0]=(char*)A0;av[1]=(char*)A1;av[2]=(char*)A2;av[3]=linebuf;av[4]=0;lsys3(59,(long)BBX,(long)av,0);lsys3(60,127,0,0);__builtin_unreachable();}int st=0;lsys3(61,pid,(long)&st,0);long n=lsys3(0,pf[0],(long)rb,256);(n>0)?conwrite(rb,(int)n):(void)0;return n;}
static long sescmd(const char* cmd){g_li=0;char pr[2];pr[0]='$';pr[1]=' ';conwrite(pr,2);for(int i=0;cmd[i];i++)key((int)cmd[i]);key((int)'\n');long out=-1;int done=0,guard=0;while(!done&&guard++<40){long n=lsys3(0,g_ifd,(long)ebuf,768);if(n<=0)continue;for(long p=0;p+24<=n;p+=24){unsigned char* e=(unsigned char*)(ebuf+p);unsigned short ty=*(unsigned short*)(void*)(e+16),co=*(unsigned short*)(void*)(e+18);int va=*(int*)(void*)(e+20);if(ty!=1||va!=1)continue;int c=(int)co;if(c=='\n'){linebuf[g_li]=0;out=runline();done=1;break;}((c>=32&&c<=126)&&g_li<70)?({linebuf[g_li++]=(char)c;char one=(char)c;conwrite(&one,1);0;}):0;}}return done?out:-1;}
void _start(void){g_fd=lsys3(2,(long)DEV,2,0);if(g_fd<0){lsys3(1,2,(long)BAD,(long)sizeof(BAD)-1);lsys3(60,1,0,0);__builtin_unreachable();}unsigned char fix[80]={0};lsys3(16,g_fd,0x4602,(long)fix);unsigned int smem=*(unsigned int*)(void*)(fix+24);g_ll=*(unsigned int*)(void*)(fix+48);g_fb=(unsigned char*)lsys6(9,0,smem,3,1,g_fd,0);for(int i=0;i<160*120;i++)g_surf[i]=0xFF101820u;for(int i=0;i<32;i++)AR[i]=0;*(unsigned long*)(void*)(AR+0)=(unsigned long)(void*)g_surf;*(unsigned int*)(void*)(AR+8)=160;*(unsigned int*)(void*)(AR+12)=120;lsys3(16,g_fd,0x41570001,(long)AR);unsigned int ox=*(unsigned int*)(void*)(AR+16),oy=*(unsigned int*)(void*)(AR+20);g_id=*(int*)(void*)(AR+24);g_ifd=lsys3(2,(long)INP,0,0);int ran=0;ran+=(sescmd(C1)>0)?1:0;ran+=(sescmd(C2)>0)?1:0;long o3=sescmd(C3);ran+=(o3>0)?1:0;int last=contains(rb,(int)o3,"bye7");int rows=0;for(unsigned int k=0;k<6;k++)rows+=(bandcount(ox,oy,k)>0)?1:0;int ok=(g_id>=0)&&(g_ifd>=0)&&(ran==3)&&(rows>=5)&&last;{const char* m=ok?"wmrepl2-17 three-typed-commands-repl ran=":"wmrepl2-DBG ran=";int mi=0;char b[80];while(m[mi]){b[mi]=m[mi];mi++;}b[mi++]='0'+ran;const char* m2=" rows=";int k=0;while(m2[k])b[mi++]=m2[k++];b[mi++]='0'+rows;const char* m3=" last=";k=0;while(m3[k])b[mi++]=m3[k++];b[mi++]='0'+last;b[mi++]='\n';lsys3(1,2,(long)b,(long)mi);}lsys3(60,ok?0:1,0,0);__builtin_unreachable();}
