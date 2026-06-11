static long lsys0(long n){long r;__asm__ volatile("syscall":"=a"(r):"a"(n):"rcx","r11","memory");return r;}
static long lsys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static const char P[]="/usr/bin/node";
static const char A0[]="node";
static const char A1[]="/thello_tls2.js";
static const char E0[]="NODE_EXTRA_CA_CERTS=/untrusted.crt";
static const char OK[]="forkexec9-prog-17 launched\n";
static const char BAD[]="forkexec9-prog-BAD\n";
void _start(void){long pid=lsys0(57);if(pid==0){char* av[3];av[0]=(char*)A0;av[1]=(char*)A1;av[2]=0;char* ev[2];ev[0]=(char*)E0;ev[1]=0;lsys3(59,(long)P,(long)av,(long)ev);lsys3(60,127,0,0);__builtin_unreachable();}int st=0;long w=lsys3(61,pid,(long)&st,0);int ok=(w==pid)&&(((st>>8)&0xff)==0);lsys3(1,1,(long)(ok?OK:BAD),ok?(long)sizeof(OK)-1:(long)sizeof(BAD)-1);lsys3(60,ok?0:1,0,0);__builtin_unreachable();}
