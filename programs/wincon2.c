typedef void FILE;
__declspec(dllimport) int printf(const char*, ...);
__declspec(dllimport) int snprintf(char*, unsigned long long, const char*, ...);
__declspec(dllimport) char* strstr(const char*, const char*);
__declspec(dllimport) long atol(const char*);
__declspec(dllimport) FILE* __acrt_iob_func(unsigned);
__declspec(dllimport) int fputs(const char*, FILE*);
__declspec(dllimport) unsigned long long fwrite(const void*, unsigned long long, unsigned long long, FILE*);
__declspec(dllimport) void* VirtualAlloc(void*, unsigned long long, unsigned long, unsigned long);
__declspec(dllimport) int VirtualFree(void*, unsigned long long, unsigned long);
__declspec(dllimport) unsigned long GetCurrentProcessId(void);
__declspec(dllimport) int QueryPerformanceFrequency(unsigned long long*);
__declspec(dllimport) void ExitProcess(unsigned int);
#define stdout __acrt_iob_func(1)
int main(void) {
    char buf[128];
    snprintf(buf, sizeof(buf), "snprintf: 17*17=%d hex=0x%x", 17 * 17, 289);
    printf("%s\n", buf);
    const char* hay = "Amni-Core runs real Windows console apps";
    char* hit = strstr(hay, "Windows");
    printf("strstr found 'Windows' at offset %d\n", (int)(hit ? hit - hay : -1));
    printf("atol parsed %ld\n", atol("  -1707xyz"));
    unsigned char* mem = (unsigned char*)VirtualAlloc(0, 4096, 0x1000, 0x40);
    mem[0] = 0x17;
    mem[100] = 0x42;
    printf("VirtualAlloc buf[0]=%d buf[100]=%d\n", mem[0], mem[100]);
    VirtualFree(mem, 0, 0x8000);
    unsigned long long freq = 0;
    QueryPerformanceFrequency(&freq);
    printf("QueryPerformanceFrequency=%llu  pid=0x%x\n", freq, (unsigned)GetCurrentProcessId());
    fputs("fputs -> stdout: real CRT file streams work\n", stdout);
    const char* w = "fwrite -> stdout works too\n";
    unsigned ln = 0;
    while (w[ln]) ln++;
    fwrite(w, 1, ln, stdout);
    ExitProcess(0);
}
void mainCRTStartup(void) { ExitProcess((unsigned)main()); }
