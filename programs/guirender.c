static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static long lsys6(long n,long a,long b,long c,long d,long e,long f){long r;register long r10 __asm__("r10")=d;register long r8 __asm__("r8")=e;register long r9 __asm__("r9")=f;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c),"r"(r10),"r"(r8),"r"(r9):"rcx","r11","memory");return r;}
static const char DEV[]="/dev/fb0";
static const char BAD[]="guirender-BAD\n";
static unsigned int g_surf[300*200];
static unsigned char AR[32],TI[16],TX[32];
static long g_fd;
static unsigned int lerp(unsigned int a,unsigned int b,int t){int ar=(a>>16)&255,ag=(a>>8)&255,ab=a&255,br=(b>>16)&255,bg=(b>>8)&255,bb=b&255;int rr=ar+(br-ar)*t/255,rg=ag+(bg-ag)*t/255,rb=ab+(bb-ab)*t/255;return 0xFF000000u|(unsigned)(rr<<16)|(unsigned)(rg<<8)|(unsigned)rb;}
static unsigned int over(unsigned int d,unsigned int s,int al){int dr=(d>>16)&255,dg=(d>>8)&255,db=d&255,sr=(s>>16)&255,sg=(s>>8)&255,sb=s&255;int rr=(sr*al+dr*(255-al))/255,rg=(sg*al+dg*(255-al))/255,rb=(sb*al+db*(255-al))/255;return 0xFF000000u|(unsigned)(rr<<16)|(unsigned)(rg<<8)|(unsigned)rb;}
static void rectover(int x0,int y0,int x1,int y1,unsigned int c,int al){for(int y=y0;y<y1;y++){if(y<0||y>=200)continue;for(int x=x0;x<x1;x++){if(x<0||x>=300)continue;g_surf[y*300+x]=over(g_surf[y*300+x],c,al);}}}
static void disc(int cx,int cy,int r,unsigned int c){for(int y=cy-r;y<=cy+r;y++){if(y<0||y>=200)continue;for(int x=cx-r;x<=cx+r;x++){if(x<0||x>=300)continue;int dx=x-cx,dy=y-cy;if(dx*dx+dy*dy<=r*r)g_surf[y*300+x]=c;}}}
static int present(void){for(int i=0;i<32;i++)AR[i]=0;*(unsigned long*)(void*)(AR+0)=(unsigned long)(void*)g_surf;*(unsigned int*)(void*)(AR+8)=300;*(unsigned int*)(void*)(AR+12)=200;lsys3(16,g_fd,0x41570001,(long)AR);return *(int*)(void*)(AR+24);}
static void wtext(int id,int rx,int ry,unsigned int col,const char* s){for(int i=0;i<32;i++)TX[i]=0;*(int*)(void*)(TX+0)=id;*(int*)(void*)(TX+4)=rx;*(int*)(void*)(TX+8)=ry;*(unsigned int*)(void*)(TX+12)=col;*(unsigned long*)(void*)(TX+16)=(unsigned long)(void*)s;lsys3(16,g_fd,0x41570007,(long)TX);}
void _start(void){g_fd=lsys3(2,(long)DEV,2,0);if(g_fd<0){lsys3(1,1,(long)BAD,(long)sizeof(BAD)-1);lsys3(60,1,0,0);__builtin_unreachable();}unsigned char fix[80]={0};lsys3(16,g_fd,0x4602,(long)fix);unsigned int smem=*(unsigned int*)(void*)(fix+24);(void)smem;
for(int y=0;y<200;y++){unsigned int g=lerp(0xFF1E2A3Au,0xFF0A0E18u,y*255/199);for(int x=0;x<300;x++)g_surf[y*300+x]=g;}
for(int y=0;y<30;y++)for(int x=0;x<300;x++)g_surf[y*300+x]=lerp(0xFFE08828u,0xFFB85018u,x*255/299);
rectover(36,52,264,168,0xFFF2F6FFu,92);
rectover(36,52,264,54,0xFF4090E0u,200);
disc(70,108,22,0xFFE89030u);disc(70,108,22-3,0xFFF6C060u);
for(int x=110;x<250;x++){g_surf[96*300+x]=0xFF20304Au;g_surf[120*300+x]=0xFF20304Au;g_surf[140*300+x]=0xFF20304Au;}
unsigned int htop=g_surf[10*300+150],bgt=g_surf[40*300+285],bgb=g_surf[185*300+285],pan=g_surf[110*300+150],cir=g_surf[108*300+70];
int gradok=(bgt!=bgb);int psum=((pan>>16)&255)+((pan>>8)&255)+(pan&255),bsum=((bgb>>16)&255)+((bgb>>8)&255)+(bgb&255);int panok=(psum>bsum)&&(pan!=0xFFFFFFFFu);int cr=(cir>>16)&255,cg=(cir>>8)&255,cb=cir&255;int cirok=(cr>cg)&&(cg>cb)&&(cr>180);int hdrok=(htop!=bgt);
int ok=gradok&&panok&&cirok&&hdrok;
int id=present();
if(ok){const char* m="guirender-17 software-2d-render gradient+alpha-composite+shapes ok\n";int mi=0;while(m[mi])mi++;lsys3(1,1,(long)m,(long)mi);}else{lsys3(1,1,(long)BAD,(long)sizeof(BAD)-1);}
for(int i=0;i<16;i++)TI[i]=0;*(int*)(void*)(TI+0)=id;*(unsigned long*)(void*)(TI+8)=(unsigned long)(void*)"Amni GUI";lsys3(16,g_fd,0x4157000D,(long)TI);
wtext(id,116,64,0xFF102038u,"Software Render");wtext(id,116,86,0xFF2A4060u,"gradient + alpha");wtext(id,116,108,0xFF2A4060u,"+ shapes -> GUI");
while(1)lsys3(35,0,0,0);}
