// programs/win32more.c - 32-bit (i386/PE32) Windows guest program verifying extended 32-bit APIs & MMap
typedef unsigned int UINT;
typedef unsigned long DWORD;

#define PAGE_READWRITE        0x04
#define FILE_MAP_ALL_ACCESS   0x001F
#define INVALID_HANDLE_VALUE  ((void*)(unsigned long)~0u)

__declspec(dllimport) void* __stdcall GetStdHandle(unsigned long);
__declspec(dllimport) int __stdcall WriteFile(void*, const void*, unsigned long, unsigned long*, void*);
__declspec(dllimport) void __stdcall ExitProcess(unsigned int);
__declspec(dllimport) void* __stdcall CreateFileMappingA(void*, void*, DWORD, DWORD, DWORD, const char*);
__declspec(dllimport) void* __stdcall MapViewOfFile(void*, DWORD, DWORD, DWORD, unsigned long);
__declspec(dllimport) int __stdcall UnmapViewOfFile(const void*);
__declspec(dllimport) int __stdcall CloseHandle(void*);

static unsigned slen(const char* s) { unsigned n = 0; while (s[n]) n++; return n; }

void mainCRTStartup(void) {
    void* hStdOut = GetStdHandle((unsigned long)-11);
    unsigned long written = 0;

    static const char m1[] = "[win32more] 32-bit (i386/PE32) extended execution starting...\r\n";
    WriteFile(hStdOut, m1, slen(m1), &written, 0);

    // Test 32-bit stdcall CreateFileMappingA & MapViewOfFile
    void* hMap = CreateFileMappingA(INVALID_HANDLE_VALUE, 0, PAGE_READWRITE, 0, 4096, "Amni32Map");
    if (!hMap) {
        static const char fail1[] = "[win32more] FAIL: CreateFileMappingA\r\n";
        WriteFile(hStdOut, fail1, slen(fail1), &written, 0);
        ExitProcess(1);
    }

    unsigned char* pView = (unsigned char*)MapViewOfFile(hMap, FILE_MAP_ALL_ACCESS, 0, 0, 4096);
    if (!pView) {
        static const char fail2[] = "[win32more] FAIL: MapViewOfFile\r\n";
        WriteFile(hStdOut, fail2, slen(fail2), &written, 0);
        ExitProcess(2);
    }

    // Write Base-17 stamped values
    pView[0] = 17;
    pView[1] = 0x17;
    pView[2] = 0x17;

    UnmapViewOfFile(pView);
    CloseHandle(hMap);

    static const char m2[] = "[win32more] 32-bit MMap + stdcall marshalling PASSED!\r\n";
    WriteFile(hStdOut, m2, slen(m2), &written, 0);

    ExitProcess(0);
}
