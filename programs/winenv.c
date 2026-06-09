typedef unsigned short wchar16;
__declspec(dllimport) char* GetCommandLineA(void);
__declspec(dllimport) unsigned long GetEnvironmentVariableA(const char*, char*, unsigned long);
__declspec(dllimport) int MultiByteToWideChar(unsigned, unsigned long, const char*, int, wchar16*, int);
__declspec(dllimport) int WideCharToMultiByte(unsigned, unsigned long, const wchar16*, int, char*, int, const char*, int*);
__declspec(dllimport) void* GetStdHandle(unsigned long);
__declspec(dllimport) int WriteConsoleW(void*, const wchar16*, unsigned long, unsigned long*, void*);
__declspec(dllimport) char* lstrcpyA(char*, const char*);
__declspec(dllimport) char* lstrcatA(char*, const char*);
__declspec(dllimport) int printf(const char*, ...);
__declspec(dllimport) void ExitProcess(unsigned int);
int main(void) {
    printf("cmdline (A): \"%s\"\n", GetCommandLineA());
    char osv[64], base[64];
    unsigned long n = GetEnvironmentVariableA("OS", osv, sizeof(osv));
    unsigned long m = GetEnvironmentVariableA("AMNI_BASE", base, sizeof(base));
    printf("env OS=%s (len %lu)  AMNI_BASE=%s (len %lu)\n", osv, n, base, m);
    char built[96];
    lstrcpyA(built, "Amni");
    lstrcatA(built, "-Core wide round-trip");
    wchar16 wbuf[96];
    int wn = MultiByteToWideChar(0, 0, built, -1, wbuf, 96);
    char back[96];
    int bn = WideCharToMultiByte(0, 0, wbuf, -1, back, 96, 0, 0);
    printf("wide round-trip: \"%s\" (mb->wide %d, wide->mb %d)\n", back, wn, bn);
    unsigned long w = 0;
    void* con = GetStdHandle((unsigned long)-11);
    WriteConsoleW(con, wbuf, (unsigned long)(wn > 0 ? wn - 1 : 0), &w, 0);
    printf("  <- WriteConsoleW emitted %lu wide chars\n", w);
    ExitProcess(0);
}
void mainCRTStartup(void) { ExitProcess((unsigned)main()); }
