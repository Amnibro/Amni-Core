struct iov{const char*b;int n;};
static long sys3(int nr,int a,int b,int c){long r;__asm__ volatile("int $0x80":"=a"(r):"a"(nr),"b"(a),"c"(b),"d"(c):"memory");return r;}
void _start(void){char m1[7];m1[0]='h';m1[1]='i';m1[2]='3';m1[3]='2';m1[4]=':';m1[5]=' ';m1[6]=0;char m2[16];m2[0]='i';m2[1]='3';m2[2]='8';m2[3]='6';m2[4]=' ';m2[5]='s';m2[6]='y';m2[7]='s';m2[8]='c';m2[9]='a';m2[10]='l';m2[11]='l';m2[12]='s';m2[13]='\n';m2[14]=0;struct iov v[2];v[0].b=m1;v[0].n=6;v[1].b=m2;v[1].n=14;int pid=(int)sys3(20,0,0,0);(void)pid;sys3(146,1,(int)(long)v,2);sys3(1,pid?0:0,0,0);}
