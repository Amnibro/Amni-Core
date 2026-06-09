typedef unsigned long u64;
static long sc1(long n,long a){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a):"rcx","r11","memory");return r;}
static long sc3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
static long sc6(long n,long a,long b,long c,long d,long e,long f){long r;register long r10 __asm__("r10")=d;register long r8 __asm__("r8")=e;register long r9 __asm__("r9")=f;__asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b),"d"(c),"r"(r10),"r"(r8),"r"(r9):"rcx","r11","memory");return r;}
static u64 slen(const char*s){u64 n=0;while(s[n])n++;return n;}
static void out(const char*s){sc3(1,1,(long)s,(long)slen(s));}
static void outd(long v){char b[24];int i=22;b[23]=0;int neg=v<0;unsigned long u=neg?(unsigned long)(-v):(unsigned long)v;if(!u)b[i--]='0';while(u){b[i--]=(char)('0'+(u%10));u/=10;}if(neg)b[i--]='-';out(b+i+1);}
void _start(void){
out("linuxudp: SOCK_DGRAM UDP socket + real DNS over the in-kernel UDP\n");
long fd=sc3(41,2,2,0);
out("linuxudp: socket(AF_INET, SOCK_DGRAM) -> ");outd(fd);out("\n");
if(fd<0){out("linuxudp: socket FAILED\n");sc1(60,1);}
unsigned char q[80];int o=0;
q[o++]=0xAB;q[o++]=0xCD;q[o++]=0x01;q[o++]=0x00;q[o++]=0;q[o++]=1;q[o++]=0;q[o++]=0;q[o++]=0;q[o++]=0;q[o++]=0;q[o++]=0;
const char*name="api.anthropic.com";int i=0;while(name[i]){int s=i;while(name[i]&&name[i]!='.')i++;int l=i-s;q[o++]=(unsigned char)l;for(int j=0;j<l;j++)q[o++]=(unsigned char)name[s+j];if(name[i]=='.')i++;}
q[o++]=0;q[o++]=0;q[o++]=1;q[o++]=0;q[o++]=1;
unsigned char sa[16];for(int k=0;k<16;k++)sa[k]=0;sa[0]=2;sa[2]=0;sa[3]=53;sa[4]=10;sa[5]=0;sa[6]=2;sa[7]=3;
out("linuxudp: sendto DNS query for api.anthropic.com to 10.0.2.3:53...\n");
long s=sc6(44,fd,(long)q,o,0,(long)sa,16);
out("linuxudp: sendto() -> ");outd(s);out(" bytes; recvfrom()...\n");
unsigned char buf[512];long n=sc6(45,fd,(long)buf,512,0,0,0);
out("linuxudp: recvfrom() -> ");outd(n);out(" bytes from DNS\n");
int gotA=0;
if(n>12){int an=(buf[6]<<8)|buf[7];int off=12;
while(off<n&&buf[off]!=0){if((buf[off]&0xC0)==0xC0){off+=2;goto qdone;}off+=1+buf[off];}off++;qdone:off+=4;
for(int a=0;a<an&&off+12<=(int)n;a++){if((buf[off]&0xC0)==0xC0)off+=2;else{while(off<(int)n&&buf[off]!=0)off+=1+buf[off];off++;}int type=(buf[off]<<8)|buf[off+1];int rdlen=(buf[off+8]<<8)|buf[off+9];int rd=off+10;if(type==1&&rdlen==4){out("linuxudp: A record -> ");outd(buf[rd]);out(".");outd(buf[rd+1]);out(".");outd(buf[rd+2]);out(".");outd(buf[rd+3]);out("\n");gotA=1;break;}off=rd+rdlen;}}
if(gotA)out("linuxudp: REAL DNS ANSWER PARSED -- UDP datagram socket works!\n");else out("linuxudp: got a UDP response but no A record parsed (still: UDP round-trip)\n");
sc1(3,fd);
out("linuxudp: now reading /etc/resolv.conf (guest subdir path resolves?)...\n");
long rf=sc3(2,(long)"/etc/resolv.conf",0,0);
out("linuxudp: open(/etc/resolv.conf) -> ");outd(rf);out("\n");
if(rf>=0){char rc[256];long rn=sc3(0,rf,(long)rc,255);if(rn>0){rc[rn]=0;out("linuxudp: resolv.conf = ");out(rc);if(rc[rn-1]!='\n')out("\n");}sc1(3,rf);}
else out("linuxudp: resolv.conf NOT found (path map / staging gap)\n");
int ok=(s>0&&n>0);
sc1(60,ok?0:2);
}
