extern int open(const char*,int,...);
extern int ioctl(int,unsigned long,...);
extern long write(int,const void*,unsigned long);
extern int printf(const char*,...);
extern int nanosleep(const void*,void*);
static unsigned int g_surf[320*200];
static unsigned char AR[32],TI[16];
static unsigned int lerp(unsigned int a,unsigned int b,int t){int ar=(a>>16)&255,ag=(a>>8)&255,ab=a&255,br=(b>>16)&255,bg=(b>>8)&255,bb=b&255;return 0xFF000000u|(unsigned)((ar+(br-ar)*t/255)<<16)|(unsigned)((ag+(bg-ag)*t/255)<<8)|(unsigned)(ab+(bb-ab)*t/255);}
static unsigned int over(unsigned int d,unsigned int s,int al){int dr=(d>>16)&255,dg=(d>>8)&255,db=d&255,sr=(s>>16)&255,sg=(s>>8)&255,sb=s&255;return 0xFF000000u|(unsigned)(((sr*al+dr*(255-al))/255)<<16)|(unsigned)(((sg*al+dg*(255-al))/255)<<8)|(unsigned)((sb*al+db*(255-al))/255);}
static void disc(int cx,int cy,int r,unsigned int c){for(int y=cy-r;y<=cy+r;y++){if(y<0||y>=200)continue;for(int x=cx-r;x<=cx+r;x++){if(x<0||x>=320)continue;int dx=x-cx,dy=y-cy;if(dx*dx+dy*dy<=r*r)g_surf[y*320+x]=c;}}}
int main(void){int fd=open("/dev/fb0",2);if(fd<0){printf("glibcgui-BAD open=%d\n",fd);return 1;}
for(int y=0;y<200;y++){unsigned int g=lerp(0xFF243248u,0xFF0C1018u,y*255/199);for(int x=0;x<320;x++)g_surf[y*320+x]=g;}
for(int y=0;y<30;y++)for(int x=0;x<320;x++)g_surf[y*320+x]=lerp(0xFF30C060u,0xFF1080A0u,x*255/319);
for(int y=54;y<170;y++)for(int x=40;x<280;x++)g_surf[y*320+x]=over(g_surf[y*320+x],0xFFF4F8FFu,90);
disc(78,112,24,0xFF40B0F0u);disc(78,112,24-4,0xFFA0E0FFu);
for(int x=120;x<264;x++){g_surf[100*320+x]=0xFF1A2840u;g_surf[124*320+x]=0xFF1A2840u;g_surf[148*320+x]=0xFF1A2840u;}
for(int i=0;i<32;i++)AR[i]=0;*(unsigned long*)(void*)(AR+0)=(unsigned long)(void*)g_surf;*(unsigned int*)(void*)(AR+8)=320;*(unsigned int*)(void*)(AR+12)=200;ioctl(fd,0x41570001,AR);int id=*(int*)(void*)(AR+24);
for(int i=0;i<16;i++)TI[i]=0;*(int*)(void*)(TI+0)=id;*(unsigned long*)(void*)(TI+8)=(unsigned long)(void*)"glibc GUI";ioctl(fd,0x4157000D,TI);
unsigned char TX[32];for(int i=0;i<32;i++)TX[i]=0;*(int*)(void*)(TX+0)=id;*(int*)(void*)(TX+4)=126;*(int*)(void*)(TX+8)=64;*(unsigned int*)(void*)(TX+12)=0xFF0C1828u;*(unsigned long*)(void*)(TX+16)=(unsigned long)(void*)"glibc renders";ioctl(fd,0x41570007,TX);
(void)printf;{const char* m="glibcgui-17 glibc-dynamic-binary-renders-a-window ok\n";int n=0;while(m[n])n++;write(1,m,(unsigned long)n);}
long ts[2];ts[0]=0;ts[1]=200000000;for(;;)nanosleep(ts,0);return 0;}
