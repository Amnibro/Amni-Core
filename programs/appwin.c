static long lsys0(long n){long r;__asm__ volatile("syscall":"=a"(r):"a"(n):"rcx","r11","memory");return r;}
static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static const char DEV[]="/dev/fb0";
static unsigned int g_surf[100*60];
static unsigned char AR[32],MV[24],TI[16];
static const char TITLE[]="App";
void _start(void){long fd=lsys3(2,(long)DEV,2,0);if(fd<0){lsys3(60,1,0,0);__builtin_unreachable();}for(int i=0;i<100*60;i++)g_surf[i]=0xFF18C038u;for(int i=0;i<32;i++)AR[i]=0;*(unsigned long*)(void*)(AR+0)=(unsigned long)(void*)g_surf;*(unsigned int*)(void*)(AR+8)=100;*(unsigned int*)(void*)(AR+12)=60;lsys3(16,fd,0x41570001,(long)AR);int id=*(int*)(void*)(AR+24);for(int i=0;i<16;i++)TI[i]=0;*(int*)(void*)(TI+0)=id;*(unsigned long*)(void*)(TI+8)=(unsigned long)(void*)TITLE;lsys3(16,fd,0x4157000D,(long)TI);for(int i=0;i<24;i++)MV[i]=0;*(int*)(void*)(MV+0)=id;*(unsigned int*)(void*)(MV+4)=200;*(unsigned int*)(void*)(MV+8)=200;lsys3(16,fd,0x41570004,(long)MV);lsys0(24);lsys3(60,0,0,0);__builtin_unreachable();}
