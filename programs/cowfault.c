static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static const char DEV[]="/dev/fb0";
static const char BAD[]="cowfault-BAD\n";
static unsigned char AB[24];
void _start(void){long fd=lsys3(2,(long)DEV,2,0);if(fd<0){lsys3(1,2,(long)BAD,(long)sizeof(BAD)-1);lsys3(60,1,0,0);__builtin_unreachable();}for(int i=0;i<24;i++)AB[i]=0;lsys3(16,fd,0x41570011,(long)AB);int r=*(int*)(void*)(AB+0);unsigned int tv=*(unsigned int*)(void*)(AB+4);int ok=(r==1)&&(tv==14);{const char* m=ok?"cowfault-17 pf-driven-copy-on-write-page vec=":"cowfault-DBG r=";int mi=0;char b[80];while(m[mi]){b[mi]=m[mi];mi++;}if(ok){b[mi++]='0'+(char)(tv/10%10);b[mi++]='0'+(char)(tv%10);}else{b[mi++]=(r<0)?'-':('0'+(char)(r%10));const char* m2=" vec=";int k=0;while(m2[k])b[mi++]=m2[k++];b[mi++]='0'+(char)(tv/10%10);b[mi++]='0'+(char)(tv%10);}b[mi++]='\n';lsys3(1,2,(long)b,(long)mi);}lsys3(60,ok?0:1,0,0);__builtin_unreachable();}
