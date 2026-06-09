__declspec(dllimport) void* __stdcall GetStdHandle(unsigned long n);
__declspec(dllimport) int __stdcall WriteFile(void* h, const void* b, unsigned long n, unsigned long* w, void* o);
__declspec(dllimport) void __stdcall ExitProcess(unsigned int c);
static unsigned slen(const char* s) { unsigned n = 0; while (s[n]) n++; return n; }
void mainCRTStartup(void) {
    static const char m[] = "Hello from a real 32-bit (i386/PE32) Windows .exe on Amni-Core!\r\n";
    void* h = GetStdHandle((unsigned long)-11);
    unsigned long w = 0;
    WriteFile(h, m, slen(m), &w, 0);
    ExitProcess(0);
}
