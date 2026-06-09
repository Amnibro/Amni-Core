__declspec(dllimport) void* GetStdHandle(unsigned long n);
__declspec(dllimport) int WriteFile(void*h,const void*b,unsigned long n,unsigned long*w,void*o);
__declspec(dllimport) int ReadFile(void*h,void*b,unsigned long n,unsigned long*r,void*o);
__declspec(dllimport) void* CreateFileA(const char*name,unsigned long acc,unsigned long share,void*sec,unsigned long disp,unsigned long flags,void*tmpl);
__declspec(dllimport) unsigned long GetFileSize(void*h,unsigned long*hi);
__declspec(dllimport) int CloseHandle(void*h);
__declspec(dllimport) void ExitProcess(unsigned int c);
static unsigned slen(const char*s){unsigned n=0;while(s[n])n++;return n;}
void mainCRTStartup(void){
unsigned long w=0;
void*con=GetStdHandle((unsigned long)-11);
static const char secret[]="42 17 7 -- the message survived a round trip through a real OS.";
void*fw=CreateFileA("roundtrip.txt",0x40000000u,0,0,2u,0,0);
WriteFile(fw,secret,slen(secret),&w,0);
CloseHandle(fw);
char rb[256];unsigned long got=0;
void*fr=CreateFileA("roundtrip.txt",0x80000000u,1u,0,3u,0,0);
unsigned long sz=GetFileSize(fr,0);
ReadFile(fr,rb,sz<255u?sz:255u,&got,0);
CloseHandle(fr);
rb[got]=0;
static const char a[]="winio2.exe: wrote roundtrip.txt, reopened it, read back ";
WriteFile(con,a,slen(a),&w,0);
{char nb[12];int ni=0;unsigned long v=got;if(!v)nb[ni++]='0';else{char t[12];int ti=0;while(v){t[ti++]=(char)('0'+v%10);v/=10;}while(ti)nb[ni++]=t[--ti];}nb[ni]=0;WriteFile(con,nb,slen(nb),&w,0);}
static const char b[]=" bytes:\r\n  \"";WriteFile(con,b,slen(b),&w,0);
WriteFile(con,rb,got,&w,0);
static const char e[]="\"\r\n";WriteFile(con,e,slen(e),&w,0);
ExitProcess(0);
}
