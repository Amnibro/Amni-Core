static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static long lsys0(long n){long r;__asm__ volatile("syscall":"=a"(r):"a"(n):"rcx","r11","memory");return r;}
static const char DEV[]="/dev/fb0";
static unsigned int g_surf[100*60];
static unsigned char AR[32],MV[24],TI[16];
static const char T1[]="Red";static const char T2[]="Green";static const char T3[]="Blue";
void appmain(long* sp){long argc=sp[0];char* a1=(argc>1)?(char*)(void*)sp[2]:0;int sel=(a1&&a1[0]>='1'&&a1[0]<='3')?(a1[0]-'0'):1;unsigned int col=(sel==1)?0xFFD03030u:(sel==2)?0xFF30C040u:0xFF3060D0u;unsigned int wx=(sel==2)?320u:200u;unsigned int wy=(sel==3)?310u:200u;const char* ti=(sel==1)?T1:(sel==2)?T2:T3;long fd=lsys3(2,(long)DEV,2,0);if(fd<0){lsys3(60,1,0,0);__builtin_unreachable();}for(int i=0;i<100*60;i++)g_surf[i]=col;for(int i=0;i<32;i++)AR[i]=0;*(unsigned long*)(void*)(AR+0)=(unsigned long)(void*)g_surf;*(unsigned int*)(void*)(AR+8)=100;*(unsigned int*)(void*)(AR+12)=60;lsys3(16,fd,0x41570001,(long)AR);int id=*(int*)(void*)(AR+24);for(int i=0;i<16;i++)TI[i]=0;*(int*)(void*)(TI+0)=id;*(unsigned long*)(void*)(TI+8)=(unsigned long)(void*)ti;lsys3(16,fd,0x4157000D,(long)TI);for(int i=0;i<24;i++)MV[i]=0;*(int*)(void*)(MV+0)=id;*(unsigned int*)(void*)(MV+4)=wx;*(unsigned int*)(void*)(MV+8)=wy;lsys3(16,fd,0x41570004,(long)MV);for(;;)lsys0(24);}
__asm__(".global _start\n_start:\n movq %rsp,%rdi\n andq $-16,%rsp\n call appmain\n");
