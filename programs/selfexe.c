static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static const char SELF[]="/proc/self/exe";
static const char OK[]="selfexe-ok-17\n";
static const char BAD[]="selfexe-BAD\n";
void _start(void){char path[64];long pl=lsys3(89,(long)SELF,(long)path,63);if(pl>0){path[pl]='\n';lsys3(1,1,(long)path,pl+1);}char buf[8];long fd=lsys3(2,(long)SELF,0,0);long rd=fd>=0?lsys3(0,fd,(long)buf,4):-1;int ok=(pl>0)&&(fd>=0)&&(rd==4)&&buf[0]==0x7f&&buf[1]=='E'&&buf[2]=='L'&&buf[3]=='F';lsys3(1,1,(long)(ok?OK:BAD),(long)(ok?sizeof(OK)-1:sizeof(BAD)-1));lsys3(60,ok?0:1,0,0);__builtin_unreachable();}
