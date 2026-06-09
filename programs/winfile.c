__declspec(dllimport) void* GetStdHandle(unsigned long n);
__declspec(dllimport) int WriteFile(void*h,const void*b,unsigned long n,unsigned long*w,void*o);
__declspec(dllimport) void* CreateFileA(const char*name,unsigned long acc,unsigned long share,void*sec,unsigned long disp,unsigned long flags,void*tmpl);
__declspec(dllimport) int CloseHandle(void*h);
__declspec(dllimport) void ExitProcess(unsigned int c);
static unsigned slen(const char*s){unsigned n=0;while(s[n])n++;return n;}
void mainCRTStartup(void){
unsigned long w=0;
void*con=GetStdHandle((unsigned long)-11);
static const char content[]="Written by a REAL Windows .exe via CreateFileA + WriteFile!\r\nAmni-Core's wine runs genuine PE programs doing real file I/O.\r\n";
void*f=CreateFileA("winio.txt",0x40000000u,0,0,2u,0,0);
WriteFile(f,content,slen(content),&w,0);
CloseHandle(f);
static const char msg[]="winfile.exe: wrote winio.txt to Amni-Core's filesystem via Win32 CreateFileA/WriteFile/CloseHandle.\r\n";
WriteFile(con,msg,slen(msg),&w,0);
ExitProcess(0);
}
