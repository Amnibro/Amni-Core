static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static const char DEV[]="/dev/input/event0";
static const char OK[]="inputtest-ok-17\n";
static const char BAD[]="inputtest-BAD\n";
void _start(void){long fd=lsys3(2,(long)DEV,0,0);int ver=0;long iv=(fd>=0)?lsys3(16,fd,0x80044501,(long)&ver):-1;unsigned char ev[24]={0};long rd=(fd>=0)?lsys3(0,fd,(long)ev,24):-1;unsigned short type=*(unsigned short*)(void*)(ev+16),code=*(unsigned short*)(void*)(ev+18);int val=*(int*)(void*)(ev+20);int ok=(fd>=0)&&(iv==0)&&(ver==0x010001)&&(rd==24)&&(type==1)&&(code==30)&&(val==1);lsys3(1,1,(long)(ok?OK:BAD),(long)(ok?sizeof(OK)-1:sizeof(BAD)-1));lsys3(60,ok?0:1,0,0);__builtin_unreachable();}
