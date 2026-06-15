static int sys_fork(void){int r;__asm__ volatile("int $0x80":"=a"(r):"a"(2):"memory");return r;}
static void sys_write(int fd,const char*b,int n){__asm__ volatile("int $0x80"::"a"(4),"b"(fd),"c"(b),"d"(n):"memory");}
static void sys_exit(int c){__asm__ volatile("int $0x80"::"a"(1),"b"(c):"memory");}
static int sys_waitpid(int pid,int*st,int o){int r;__asm__ volatile("int $0x80":"=a"(r):"a"(7),"b"(pid),"c"(st),"d"(o):"memory");return r;}
void _start(void){char c[12];c[0]='c';c[1]='h';c[2]='i';c[3]='l';c[4]='d';c[5]='-';c[6]='r';c[7]='a';c[8]='n';c[9]='\n';c[10]=0;char p2[13];p2[0]='p';p2[1]='a';p2[2]='r';p2[3]='e';p2[4]='n';p2[5]='t';p2[6]='-';p2[7]='r';p2[8]='a';p2[9]='n';p2[10]='\n';p2[11]=0;int p=sys_fork();if(p==0){sys_write(1,c,10);sys_exit(0);}sys_waitpid(p,0,0);sys_write(1,p2,11);sys_exit(0);}
