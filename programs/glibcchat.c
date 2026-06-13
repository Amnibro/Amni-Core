extern int open(const char*,int,...);
extern int ioctl(int,unsigned long,...);
extern long write(int,const void*,unsigned long);
extern int nanosleep(const void*,void*);
static unsigned int g_surf[320*200];
static unsigned char AR[32],TI[16],TX[32];
static unsigned int over(unsigned int d,unsigned int s,int al){int dr=(d>>16)&255,dg=(d>>8)&255,db=d&255,sr=(s>>16)&255,sg=(s>>8)&255,sb=s&255;return 0xFF000000u|(unsigned)(((sr*al+dr*(255-al))/255)<<16)|(unsigned)(((sg*al+dg*(255-al))/255)<<8)|(unsigned)((sb*al+db*(255-al))/255);}
static unsigned int lerp(unsigned int a,unsigned int b,int t){int ar=(a>>16)&255,ag=(a>>8)&255,ab=a&255,br=(b>>16)&255,bg=(b>>8)&255,bb=b&255;return 0xFF000000u|(unsigned)((ar+(br-ar)*t/255)<<16)|(unsigned)((ag+(bg-ag)*t/255)<<8)|(unsigned)(ab+(bb-ab)*t/255);}
static void rrect(int x0,int y0,int x1,int y1,int r,unsigned int c,int al){for(int y=y0;y<y1;y++){if(y<0||y>=200)continue;for(int x=x0;x<x1;x++){if(x<0||x>=320)continue;int dx=(x<x0+r)?(x0+r-x):((x>x1-1-r)?(x-(x1-1-r)):0);int dy=(y<y0+r)?(y0+r-y):((y>y1-1-r)?(y-(y1-1-r)):0);if(dx*dx+dy*dy>r*r)continue;g_surf[y*320+x]=over(g_surf[y*320+x],c,al);}}}
static void disc(int cx,int cy,int r,unsigned int c){for(int y=cy-r;y<=cy+r;y++){if(y<0||y>=200)continue;for(int x=cx-r;x<=cx+r;x++){if(x<0||x>=320)continue;int dx=x-cx,dy=y-cy;if(dx*dx+dy*dy<=r*r)g_surf[y*320+x]=c;}}}
static void txt(int fd,int id,int rx,int ry,unsigned int col,const char* s){for(int i=0;i<32;i++)TX[i]=0;*(int*)(void*)(TX+0)=id;*(int*)(void*)(TX+4)=rx;*(int*)(void*)(TX+8)=ry;*(unsigned int*)(void*)(TX+12)=col;*(unsigned long*)(void*)(TX+16)=(unsigned long)(void*)s;ioctl(fd,0x41570007,TX);}
int main(void){int fd=open("/dev/fb0",2);if(fd<0){write(1,"glibcchat-BAD\n",14);return 1;}
for(int y=0;y<200;y++)for(int x=0;x<320;x++)g_surf[y*320+x]=0xFFF6F3EEu;
for(int y=0;y<32;y++)for(int x=0;x<320;x++)g_surf[y*320+x]=lerp(0xFFD97757u,0xFFC0613Du,y*255/31);
disc(20,16,10,0xFFFFFFFFu);disc(20,16,6,0xFFD97757u);
rrect(14,44,210,84,10,0xFFEAE6DEu,255);
rrect(120,92,308,130,10,0xFFD97757u,255);
rrect(14,138,234,176,10,0xFFEAE6DEu,255);
rrect(10,182,310,198,8,0xFFFFFFFFu,255);
for(int i=0;i<32;i++)AR[i]=0;*(unsigned long*)(void*)(AR+0)=(unsigned long)(void*)g_surf;*(unsigned int*)(void*)(AR+8)=320;*(unsigned int*)(void*)(AR+12)=200;ioctl(fd,0x41570001,AR);int id=*(int*)(void*)(AR+24);
for(int i=0;i<16;i++)TI[i]=0;*(int*)(void*)(TI+0)=id;*(unsigned long*)(void*)(TI+8)=(unsigned long)(void*)"Claude";ioctl(fd,0x4157000D,TI);
txt(fd,id,40,10,0xFFFFFFFFu,"Claude");txt(fd,id,22,54,0xFF2A2620u,"Hi! I am Claude.");txt(fd,id,150,102,0xFFFFFFFFu,"Hello!");txt(fd,id,22,148,0xFF2A2620u,"How can I help?");txt(fd,id,18,186,0xFF9A958Cu,"Message Claude...");
write(1,"glibcchat-17 glibc-renders-claude-desktop-shaped-ui ok\n",55);
long ts[2];ts[0]=0;ts[1]=200000000;for(;;)nanosleep(ts,0);return 0;}
