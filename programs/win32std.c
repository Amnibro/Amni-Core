__declspec(dllimport) void* __stdcall GetStdHandle(unsigned long n);
__declspec(dllimport) int __stdcall WriteFile(void* h, const void* b, unsigned long n, unsigned long* w, void* o);
__declspec(dllimport) void __stdcall ExitProcess(unsigned int c);
__declspec(dllimport) char* __stdcall lstrcpyA(char* d, const char* s);
__declspec(dllimport) char* __stdcall lstrcatA(char* d, const char* s);
__declspec(dllimport) int __stdcall lstrlenA(const char* s);
__declspec(dllimport) int __stdcall MulDiv(int a, int b, int c);
void mainCRTStartup(void) {
    char b[96]; volatile int sum = 0; unsigned long w = 0;
    for (int i = 1; i <= 1700; i++) sum += MulDiv(i, 7, 7);
    lstrcpyA(b, sum == 1445850 ? "32-bit stdcall table OK: " : "32-bit stdcall table BAD: "); lstrcatA(b, "1700 calls, stack balanced\r\n");
    WriteFile(GetStdHandle((unsigned long)-11), b, (unsigned long)lstrlenA(b), &w, 0);
    ExitProcess(sum == 1445850 ? 0 : 3);
}
