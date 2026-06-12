static long lsys0(long n){long r;__asm__ volatile("syscall":"=a"(r):"a"(n):"rcx","r11","memory");return r;}
static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static long lsys6(long n,long a,long b,long c,long d,long e,long f){long r;register long r10 __asm__("r10")=d;register long r8 __asm__("r8")=e;register long r9 __asm__("r9")=f;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c),"r"(r10),"r"(r8),"r"(r9):"rcx","r11","memory");return r;}
static const char DEV[]="/dev/fb0";
static const char APP[]="/menuapp";
static const char A0[]="menuapp";
static const char S1[]="1";static const char S4[]="4";
static const char BAD[]="deskfocus-BAD\n";
static unsigned char CK[12];
static long g_fd;static unsigned char* g_fb;static unsigned int g_ll;
static unsigned int px(unsigned int col,unsigned int row){return *(unsigned int*)(void*)(g_fb+(unsigned long)row*g_ll+(unsigned long)col*4);}
static int patch(unsigned int cx,unsigned int cy,unsigned int want){int c=0;for(unsigned int y=cy;y<cy+8;y++)for(unsigned int x=cx;x<cx+8;x++)c+=(px(x,y)==want)?1:0;return c;}
static long launch(const char* sel){long pid=lsys0(57);if(pid==0){char* av[3];av[0]=(char*)A0;av[1]=(char*)sel;av[2]=0;lsys3(59,(long)APP,(long)av,0);lsys3(60,127,0,0);__builtin_unreachable();}return pid;}
void _start(void){g_fd=lsys3(2,(long)DEV,2,0);if(g_fd<0){lsys3(1,1,(long)BAD,(long)sizeof(BAD)-1);lsys3(60,1,0,0);__builtin_unreachable();}unsigned char fix[80]={0};lsys3(16,g_fd,0x4602,(long)fix);unsigned int smem=*(unsigned int*)(void*)(fix+24);g_ll=*(unsigned int*)(void*)(fix+48);g_fb=(unsigned char*)lsys6(9,0,smem,3,1,g_fd,0);long p1=launch(S1);long p4=launch(S4);for(int y=0;y<14;y++)lsys0(24);int before=patch(268,272,0xFFD03030u);for(int i=0;i<12;i++)CK[i]=0;*(unsigned int*)(void*)(CK+0)=330;*(unsigned int*)(void*)(CK+4)=300;*(int*)(void*)(CK+8)=1;lsys3(16,g_fd,0x41570002,(long)CK);int after=patch(268,272,0xFFD0C030u);int ok=(p1>0)&&(p4>0)&&(before>=40)&&(after>=40);{const char* m=ok?"deskfocus-17 click-raised-back-window-to-front bef=":"deskfocus-DBG bef=";int mi=0;char b[96];while(m[mi]){b[mi]=m[mi];mi++;}b[mi++]='0'+(char)(before/100%10);b[mi++]='0'+(char)(before/10%10);b[mi++]='0'+(char)(before%10);const char* m2=" aft=";int k=0;while(m2[k])b[mi++]=m2[k++];b[mi++]='0'+(char)(after/100%10);b[mi++]='0'+(char)(after/10%10);b[mi++]='0'+(char)(after%10);b[mi++]='\n';lsys3(1,1,(long)b,(long)mi);}lsys3(60,ok?0:1,0,0);__builtin_unreachable();}
