static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static long lsys6(long n,long a,long b,long c,long d,long e,long f){long r;register long r10 __asm__("r10")=d;register long r8 __asm__("r8")=e;register long r9 __asm__("r9")=f;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c),"r"(r10),"r"(r8),"r"(r9):"rcx","r11","memory");return r;}
static const char DEV[]="/dev/fb0";
static const char BAD[]="wmbig-BAD\n";
static unsigned int g_surf[300*200];
static unsigned char AR[32],MV[24],TI[16],PT[32];
static unsigned char* g_fb;static unsigned int g_ll;static long g_fd;
static unsigned int px(unsigned int col,unsigned int row){return *(unsigned int*)(void*)(g_fb+(unsigned long)row*g_ll+(unsigned long)col*4);}
static int present(void){for(int i=0;i<300*200;i++)g_surf[i]=0xFF2A3550u;for(int i=0;i<32;i++)AR[i]=0;*(unsigned long*)(void*)(AR+0)=(unsigned long)(void*)g_surf;*(unsigned int*)(void*)(AR+8)=300;*(unsigned int*)(void*)(AR+12)=200;lsys3(16,g_fd,0x41570001,(long)AR);return *(int*)(void*)(AR+24);}
static void move(int id,unsigned int x,unsigned int y){for(int i=0;i<24;i++)MV[i]=0;*(int*)(void*)(MV+0)=id;*(unsigned int*)(void*)(MV+4)=x;*(unsigned int*)(void*)(MV+8)=y;lsys3(16,g_fd,0x41570004,(long)MV);}
static void title(int id,const char* s){for(int i=0;i<16;i++)TI[i]=0;*(int*)(void*)(TI+0)=id;*(unsigned long*)(void*)(TI+8)=(unsigned long)(void*)s;lsys3(16,g_fd,0x4157000D,(long)TI);}
static void puts(int id,const char* s){for(int i=0;i<32;i++)PT[i]=0;*(int*)(void*)(PT+0)=id;*(unsigned int*)(void*)(PT+4)=0xFFB8E0FFu;*(unsigned int*)(void*)(PT+8)=0xFF2A3550u;*(unsigned long*)(void*)(PT+16)=(unsigned long)(void*)s;lsys3(16,g_fd,0x4157000A,(long)PT);}
void _start(void){g_fd=lsys3(2,(long)DEV,2,0);if(g_fd<0){lsys3(1,1,(long)BAD,(long)sizeof(BAD)-1);lsys3(60,1,0,0);__builtin_unreachable();}unsigned char fix[80]={0};lsys3(16,g_fd,0x4602,(long)fix);unsigned int smem=*(unsigned int*)(void*)(fix+24);g_ll=*(unsigned int*)(void*)(fix+48);g_fb=(unsigned char*)lsys6(9,0,smem,3,1,g_fd,0);
unsigned int bg0=px(312,276);int id=present();move(id,60,80);title(id,"Big Viewport");
puts(id,"Amni-Core :: big window surface");puts(id,"WSURF_MAX raised 160x120 -> 320x240");puts(id,"a real content viewport now");puts(id,"row 4: light over evil");puts(id,"row 5: septidecimal base-17");puts(id,"row 6: guardian council convened");puts(id,"row 7: cow2 isolated processes");puts(id,"row 8: GOP fb + evdev + compositor");puts(id,"row 9: snap / drag-snap / keyboard");puts(id,"row 10: dock + tray clock");puts(id,"row 11: this text fills a BIG client");puts(id,"row 12: 300x200 surface, host-verified");
unsigned int deep=px(312,276);int ok=(id>=0)&&(deep==0xFF2A3550u)&&(deep!=bg0);
if(ok){const char* m="wmbig-17 big-window-surface 300x200-client-renders-deep-pixel ok\n";int mi=0;while(m[mi])mi++;lsys3(1,1,(long)m,(long)mi);}else{lsys3(1,1,(long)BAD,(long)sizeof(BAD)-1);}
while(1)lsys3(35,0,0,0);}
