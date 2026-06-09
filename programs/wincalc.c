__declspec(dllimport) void* GetStdHandle(unsigned long n);
__declspec(dllimport) int WriteFile(void*h,const void*b,unsigned long n,unsigned long*w,void*o);
__declspec(dllimport) void ExitProcess(unsigned int c);
__declspec(dllimport) void* GetProcessHeap(void);
__declspec(dllimport) void* HeapAlloc(void*heap,unsigned long flags,unsigned long long size);
__declspec(dllimport) int HeapFree(void*heap,unsigned long flags,void*mem);
static unsigned slen(const char*s){unsigned n=0;while(s[n])n++;return n;}
static int utoa(unsigned v,char*b){char t[16];int n=0;if(!v){b[0]='0';return 1;}while(v){t[n++]=(char)('0'+v%10);v/=10;}for(int i=0;i<n;i++)b[i]=t[n-1-i];return n;}
static void puts_w(void*h,const char*s){unsigned long w=0;WriteFile(h,s,slen(s),&w,0);}
void mainCRTStartup(void){
void*h=GetStdHandle((unsigned long)-11);
void*heap=GetProcessHeap();
char*buf=(char*)HeapAlloc(heap,8,256);
puts_w(h,"Computing sum 1..100 on a heap allocation...\r\n");
unsigned sum=0;for(unsigned i=1;i<=100;i++)sum+=i;
int p=0;const char*lbl="Sum = ";
while(*lbl)buf[p++]=*lbl++;
p+=utoa(sum,buf+p);
buf[p++]='\r';buf[p++]='\n';
unsigned long w=0;WriteFile(h,buf,(unsigned long)p,&w,0);
HeapFree(heap,0,buf);
ExitProcess(0);
}
