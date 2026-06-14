static void sys_write(int fd,const char*b,int n){__asm__ volatile("int $0x80"::"a"(4),"b"(fd),"c"(b),"d"(n):"memory");}
static void sys_exit(int c){__asm__ volatile("int $0x80"::"a"(1),"b"(c):"memory");}
void _start(void){char m[18];m[0]='h';m[1]='i';m[2]='3';m[3]='2';m[4]=':';m[5]=' ';m[6]='i';m[7]='3';m[8]='8';m[9]='6';m[10]=' ';m[11]='L';m[12]='i';m[13]='n';m[14]='u';m[15]='x';m[16]='\n';m[17]=0;sys_write(1,m,17);sys_exit(42);}
