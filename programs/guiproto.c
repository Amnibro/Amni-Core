static long lsys0(long n){long r;__asm__ volatile("syscall":"=a"(r):"a"(n):"rcx","r11","memory");return r;}
static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static long lsys6(long n,long a,long b,long c,long d,long e,long f){long r;register long r10 __asm__("r10")=d;register long r8 __asm__("r8")=e;register long r9 __asm__("r9")=f;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c),"r"(r10),"r"(r8),"r"(r9):"rcx","r11","memory");return r;}
static const char DEV[]="/dev/fb0";
static const char OKC[]="guiproto-17 wire-protocol client->server->framebuffer ok\n";
static const char BAD[]="guiproto-BAD\n";
#define MAGIC 0x414D4E49u
#define OP_HELLO 0x17u
#define OP_CREATE 1u
#define OP_FILL 2u
#define OP_TEXT 3u
#define OP_COMMIT 4u
#define OP_BYE 5u
#define REC 40
#define WW 280
#define WH 170
static unsigned int g_surf[WW*WH];
static unsigned char g_msg[2048];
static unsigned char g_rx[2048];
static unsigned int lerp(unsigned int a,unsigned int b,int t){int ar=(a>>16)&255,ag=(a>>8)&255,ab=a&255,br=(b>>16)&255,bg=(b>>8)&255,bb=b&255;return 0xFF000000u|(unsigned)((ar+(br-ar)*t/255)<<16)|(unsigned)((ag+(bg-ag)*t/255)<<8)|(unsigned)(ab+(bb-ab)*t/255);}
static void rec(unsigned char* p,unsigned int op,int a,int b,int c,int d,unsigned int col,const char* s){*(unsigned int*)(void*)(p+0)=op;*(int*)(void*)(p+4)=a;*(int*)(void*)(p+8)=b;*(int*)(void*)(p+12)=c;*(int*)(void*)(p+16)=d;*(unsigned int*)(void*)(p+20)=col;for(int i=0;i<16;i++)p[24+i]=0;if(s){int i=0;while(s[i]&&i<15){p[24+i]=(unsigned char)s[i];i++;}}}
static int client(int wfd){int n=0;rec(g_msg+REC*n++,OP_HELLO,1,(int)MAGIC,0,0,0,0);rec(g_msg+REC*n++,OP_CREATE,WW,WH,0,0,0xFF1E2A3Au,0);rec(g_msg+REC*n++,OP_FILL,0,0,WW-4,28,0xFFE08828u,0);rec(g_msg+REC*n++,OP_FILL,16,40,WW-36,112,0xFFF2F6FFu,0);rec(g_msg+REC*n++,OP_TEXT,12,8,0,0,0xFFFFFFFFu,"Claude");rec(g_msg+REC*n++,OP_TEXT,30,52,0,0,0xFF102038u,"guiproto-17");rec(g_msg+REC*n++,OP_TEXT,30,74,0,0,0xFF2A4060u,"client -> wire");rec(g_msg+REC*n++,OP_TEXT,30,96,0,0,0xFF2A4060u,"-> server -> fb");rec(g_msg+REC*n++,OP_COMMIT,0,0,0,0,0,0);rec(g_msg+REC*n++,OP_BYE,0,0,0,0,0,0);long w=lsys3(1,wfd,(long)g_msg,(long)(REC*n));return (w==(long)(REC*n))?n:-1;}
void _start(void){int sv[2];if(lsys6(53,1,1,0,(long)sv,0,0)!=0){lsys3(1,1,(long)BAD,(long)sizeof(BAD)-1);lsys3(60,1,0,0);__builtin_unreachable();}long pid=lsys0(57);if(pid==0){int sent=client(sv[1]);lsys3(60,sent>0?7:8,0,0);__builtin_unreachable();}
long fd=lsys3(2,(long)DEV,2,0);unsigned char fix[80]={0};lsys3(16,fd,0x4602,(long)fix);unsigned int ll=*(unsigned int*)(void*)(fix+48),smem=*(unsigned int*)(void*)(fix+24);unsigned char* fb=(unsigned char*)lsys6(9,0,smem,3,1,fd,0);
int total=0,rd;while(total<(int)sizeof(g_rx)){rd=(int)lsys3(0,sv[0],(long)(g_rx+total),(long)(sizeof(g_rx)-total));if(rd<=0)break;total+=rd;if(total>=REC&&*(unsigned int*)(void*)(g_rx+total-REC)==OP_BYE)break;}
int id=-1,ox=0,oy=0,hello=0,applied=0,bye=0;unsigned char tarr[16];
for(int off=0;off+REC<=total;off+=REC){unsigned char* p=g_rx+off;unsigned int op=*(unsigned int*)(void*)(p+0);int a=*(int*)(void*)(p+4),b=*(int*)(void*)(p+8),c=*(int*)(void*)(p+12),d=*(int*)(void*)(p+16);unsigned int col=*(unsigned int*)(void*)(p+20);for(int i=0;i<16;i++)tarr[i]=p[24+i];
op==OP_HELLO?(hello=(a==1&&(unsigned int)b==MAGIC)?1:0):0;
op==OP_CREATE?({for(int y=0;y<WH;y++){unsigned int g=lerp(0xFF1E2A3Au,0xFF0A0E18u,y*255/(WH-1));for(int x=0;x<WW;x++)g_surf[y*WW+x]=g;}unsigned char ar[32]={0};*(unsigned long*)(void*)(ar+0)=(unsigned long)(void*)g_surf;*(unsigned int*)(void*)(ar+8)=WW;*(unsigned int*)(void*)(ar+12)=WH;lsys3(16,fd,0x41570001,(long)ar);ox=*(int*)(void*)(ar+16);oy=*(int*)(void*)(ar+20);id=*(int*)(void*)(ar+24);applied++;0;}):0;
(op==OP_FILL&&id>=0)?({unsigned char ar[24]={0};*(int*)(void*)(ar+0)=id;*(int*)(void*)(ar+4)=a;*(int*)(void*)(ar+8)=b;*(int*)(void*)(ar+12)=c;*(int*)(void*)(ar+16)=d;*(unsigned int*)(void*)(ar+20)=col;lsys3(16,fd,0x41570008,(long)ar);applied++;0;}):0;
(op==OP_TEXT&&id>=0)?({unsigned char ar[24]={0};*(int*)(void*)(ar+0)=id;*(int*)(void*)(ar+4)=a;*(int*)(void*)(ar+8)=b;*(unsigned int*)(void*)(ar+12)=col;*(unsigned long*)(void*)(ar+16)=(unsigned long)(void*)tarr;lsys3(16,fd,0x41570007,(long)ar);applied++;0;}):0;
op==OP_BYE?(bye=1):0;}
unsigned int px=*(unsigned int*)(void*)(fb+(unsigned long)(oy+26+10)*ll+(unsigned long)(ox+2+140)*4);int pr=(px>>16)&255,pg=(px>>8)&255,pb=px&255;int fillok=(pr>pg)&&(pg>pb)&&(pr>150);
int st=0;long w=lsys3(61,pid,(long)&st,0);int cok=(w==pid)&&(((st>>8)&0xff)==7);
int ok=hello&&(id>=0)&&(applied>=7)&&bye&&fillok&&cok;
lsys3(1,1,(long)(ok?OKC:BAD),ok?(long)sizeof(OKC)-1:(long)sizeof(BAD)-1);
unsigned char ti[16]={0};*(int*)(void*)(ti+0)=id;*(unsigned long*)(void*)(ti+8)=(unsigned long)(void*)"Claude (guiproto)";lsys3(16,fd,0x4157000D,(long)ti);
while(1)lsys3(35,0,0,0);}
