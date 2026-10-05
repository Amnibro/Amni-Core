// programs/winmmap.c - Guest Windows PE test for Phase 6 Memory-Mapped Files, Windowing & Telemetry

typedef unsigned int DWORD;
typedef unsigned short WORD;
typedef unsigned char BYTE;
typedef unsigned long long ULONG_PTR;
typedef unsigned long long ULONGLONG;
typedef long long LONG_PTR;

#define PAGE_READWRITE        0x04
#define FILE_MAP_ALL_ACCESS   0x001F
#define GENERIC_READ          0x80000000
#define GENERIC_WRITE         0x40000000
#define CREATE_ALWAYS         2
#define OPEN_EXISTING         3
#define INVALID_HANDLE_VALUE  ((void*)(ULONG_PTR)~0ull)
#define GWLP_USERDATA         (-21)
#define WM_USER               0x0400

// CRT
__declspec(dllimport) int printf(const char*, ...);
__declspec(dllimport) int strcmp(const char*, const char*);
__declspec(dllimport) void ExitProcess(unsigned int);

// KERNEL32
__declspec(dllimport) void* CreateFileA(const char*, DWORD, DWORD, void*, DWORD, DWORD, void*);
__declspec(dllimport) int WriteFile(void*, const void*, DWORD, DWORD*, void*);
__declspec(dllimport) int ReadFile(void*, void*, DWORD, DWORD*, void*);
__declspec(dllimport) int CloseHandle(void*);
__declspec(dllimport) void* CreateFileMappingA(void*, void*, DWORD, DWORD, DWORD, const char*);
__declspec(dllimport) void* OpenFileMappingA(DWORD, int, const char*);
__declspec(dllimport) void* MapViewOfFile(void*, DWORD, DWORD, DWORD, ULONGLONG);
__declspec(dllimport) int UnmapViewOfFile(const void*);
__declspec(dllimport) int FlushViewOfFile(const void*, ULONGLONG);
__declspec(dllimport) int QueryPerformanceCounter(ULONGLONG*);
__declspec(dllimport) int QueryPerformanceFrequency(ULONGLONG*);
__declspec(dllimport) int GetProcessTimes(void*, ULONGLONG*, ULONGLONG*, ULONGLONG*, ULONGLONG*);
__declspec(dllimport) DWORD GetCurrentProcessorNumber(void);
__declspec(dllimport) DWORD GetLastError(void);

// USER32
typedef struct {
    DWORD style;
    LONG_PTR (__stdcall *lpfnWndProc)(void*, unsigned int, ULONG_PTR, LONG_PTR);
    int cbClsExtra;
    int cbWndExtra;
    void* hInstance;
    void* hIcon;
    void* hCursor;
    void* hbrBackground;
    const char* lpszMenuName;
    const char* lpszClassName;
} WNDCLASSA;

typedef struct {
    void* hwnd;
    unsigned int message;
    ULONG_PTR wParam;
    LONG_PTR lParam;
    DWORD time;
    int pt[2];
} MSG;

__declspec(dllimport) WORD RegisterClassA(const WNDCLASSA*);
__declspec(dllimport) void* CreateWindowExA(DWORD, const char*, const char*, DWORD, int, int, int, int, void*, void*, void*, void*);
__declspec(dllimport) int IsWindow(void*);
__declspec(dllimport) int IsWindowVisible(void*);
__declspec(dllimport) int SetWindowTextA(void*, const char*);
__declspec(dllimport) int GetWindowTextA(void*, char*, int);
__declspec(dllimport) int GetWindowTextLengthA(void*);
__declspec(dllimport) ULONG_PTR SetWindowLongPtrA(void*, int, ULONG_PTR);
__declspec(dllimport) ULONG_PTR GetWindowLongPtrA(void*, int);
__declspec(dllimport) int GetWindowRect(void*, int*);
__declspec(dllimport) LONG_PTR SendMessageA(void*, unsigned int, ULONG_PTR, LONG_PTR);
__declspec(dllimport) int PostMessageA(void*, unsigned int, ULONG_PTR, LONG_PTR);
__declspec(dllimport) int PeekMessageA(MSG*, void*, unsigned int, unsigned int, unsigned int);
__declspec(dllimport) LONG_PTR DefWindowProcA(void*, unsigned int, ULONG_PTR, LONG_PTR);

static void check(int cond, const char* msg) {
    if (!cond) {
        printf("[FAIL] %s (err=%u)\n", msg, GetLastError());
        ExitProcess(1);
    }
}

static int g_msg_received = 0;
static LONG_PTR __stdcall TestWndProc(void* hwnd, unsigned int msg, ULONG_PTR wp, LONG_PTR lp) {
    if (msg == WM_USER + 17) {
        if (wp == 0x17 && lp == 337) {
            g_msg_received = 1;
            return 0x7170;
        }
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

int main(void) {
    printf("[winmmap] Starting Phase 6 Subsystem verification...\n");

    // 1. Anonymous Memory Mapped Files & Named Sharing
    printf("[winmmap] Testing Anonymous File Mapping & Named Sharing...\n");
    void* hMap = CreateFileMappingA(INVALID_HANDLE_VALUE, 0, PAGE_READWRITE, 0, 4096, "AmniAnonMMap");
    check(hMap != 0, "CreateFileMappingA anonymous failed");

    BYTE* pView1 = (BYTE*)MapViewOfFile(hMap, FILE_MAP_ALL_ACCESS, 0, 0, 4096);
    check(pView1 != 0, "MapViewOfFile view1 failed");

    // Write Base-17 stamped data
    pView1[0] = 17;
    *(DWORD*)&pView1[4] = 0x1717;
    *(DWORD*)&pView1[8] = 337;

    // Open existing mapping by name
    void* hMap2 = OpenFileMappingA(FILE_MAP_ALL_ACCESS, 0, "AmniAnonMMap");
    check(hMap2 != 0, "OpenFileMappingA by name failed");

    BYTE* pView2 = (BYTE*)MapViewOfFile(hMap2, FILE_MAP_ALL_ACCESS, 0, 0, 4096);
    check(pView2 != 0, "MapViewOfFile view2 failed");
    check(pView2[0] == 17, "view2 byte 0 mismatch");
    check(*(DWORD*)&pView2[4] == 0x1717, "view2 DWORD 4 mismatch");
    check(*(DWORD*)&pView2[8] == 337, "view2 DWORD 8 mismatch");

    UnmapViewOfFile(pView2);
    CloseHandle(hMap2);
    UnmapViewOfFile(pView1);
    CloseHandle(hMap);
    printf("[winmmap] Anonymous MMap & Named Sharing PASSED!\n");

    // 2. File-Backed Memory Mapped Files
    printf("[winmmap] Testing File-Backed Memory Mapping...\n");
    void* hFile = CreateFileA("mmap_test.dat", GENERIC_READ | GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0);
    check(hFile != INVALID_HANDLE_VALUE, "CreateFileA for mmap failed");

    static const char kInitialText[] = "Amni-Core Base17 File-Backed MMap Test Payload\n";
    DWORD written = 0;
    WriteFile(hFile, kInitialText, (DWORD)sizeof(kInitialText), &written, 0);
    check(written == sizeof(kInitialText), "WriteFile initial text failed");

    void* hFileMap = CreateFileMappingA(hFile, 0, PAGE_READWRITE, 0, 0, 0);
    check(hFileMap != 0, "CreateFileMappingA file-backed failed");

    char* pFileView = (char*)MapViewOfFile(hFileMap, FILE_MAP_ALL_ACCESS, 0, 0, 0);
    check(pFileView != 0, "MapViewOfFile file-backed failed");
    check(pFileView[0] == 'A' && pFileView[1] == 'm' && pFileView[2] == 'n' && pFileView[3] == 'i', "File view content check failed");

    // Mutate file directly through mapped memory: replace "Base17" with "Sept17"
    pFileView[10] = 'S';
    pFileView[11] = 'e';
    pFileView[12] = 'p';
    pFileView[13] = 't';

    FlushViewOfFile(pFileView, 0);
    UnmapViewOfFile(pFileView);
    CloseHandle(hFileMap);
    CloseHandle(hFile);

    // Reopen file and verify that the file on disk was modified in place
    void* hReopen = CreateFileA("mmap_test.dat", GENERIC_READ, 0, 0, OPEN_EXISTING, 0, 0);
    check(hReopen != INVALID_HANDLE_VALUE, "Reopen file failed");
    char readBuf[64];
    for (int i = 0; i < 64; i++) readBuf[i] = 0;
    DWORD bytesRead = 0;
    ReadFile(hReopen, readBuf, sizeof(readBuf) - 1, &bytesRead, 0);
    check(bytesRead > 0, "ReadFile after mmap flush failed");
    check(readBuf[10] == 'S' && readBuf[11] == 'e' && readBuf[12] == 'p' && readBuf[13] == 't', "MMap mutation did not persist to file!");
    CloseHandle(hReopen);
    printf("[winmmap] File-backed MMap in-place mutation & flush PASSED!\n");

    // 3. Extended Window Properties & Synchronous/Asynchronous Messaging
    printf("[winmmap] Testing Window Properties & Messaging...\n");
    WNDCLASSA wc;
    for (unsigned int i = 0; i < sizeof(wc); i++) ((char*)&wc)[i] = 0;
    wc.lpfnWndProc = TestWndProc;
    wc.lpszClassName = "AmniMMapWndClass";
    WORD atom = RegisterClassA(&wc);
    check(atom != 0, "RegisterClassA failed");

    void* hwnd = CreateWindowExA(0, "AmniMMapWndClass", "Initial MMap Title", 0, 10, 20, 300, 200, 0, 0, 0, 0);
    check(hwnd != 0, "CreateWindowExA failed");
    check(IsWindow(hwnd) == 1, "IsWindow returned false");
    check(IsWindowVisible(hwnd) == 1, "IsWindowVisible returned false");

    // Window Text
    char titleBuf[64];
    for (int i = 0; i < 64; i++) titleBuf[i] = 0;
    int tlen = GetWindowTextA(hwnd, titleBuf, sizeof(titleBuf));
    check(tlen == 18, "Initial GetWindowTextA length mismatch");
    check(strcmp(titleBuf, "Initial MMap Title") == 0, "Initial GetWindowTextA string mismatch");
    check(GetWindowTextLengthA(hwnd) == 18, "GetWindowTextLengthA mismatch");

    SetWindowTextA(hwnd, "Updated Base-17 Title");
    for (int i = 0; i < 64; i++) titleBuf[i] = 0;
    GetWindowTextA(hwnd, titleBuf, sizeof(titleBuf));
    check(strcmp(titleBuf, "Updated Base-17 Title") == 0, "Updated GetWindowTextA mismatch");

    // Window Long Pointers (GWLP_USERDATA)
    SetWindowLongPtrA(hwnd, GWLP_USERDATA, 0x17170337ull);
    ULONG_PTR udata = GetWindowLongPtrA(hwnd, GWLP_USERDATA);
    check(udata == 0x17170337ull, "GWLP_USERDATA mismatch");

    // Window Rect
    int rect[4] = {0};
    int rres = GetWindowRect(hwnd, rect);
    check(rres == 1, "GetWindowRect failed");
    check(rect[0] == 10 && rect[1] == 20 && rect[2] == 310 && rect[3] == 220, "Window rect coordinates mismatch");

    // Synchronous SendMessage
    LONG_PTR ret = SendMessageA(hwnd, WM_USER + 17, 0x17, 337);
    check(g_msg_received == 1, "WndProc did not receive WM_USER + 17");
    check(ret == 0x7170, "SendMessageA return code != 0x7170");

    // Asynchronous PostMessage
    int pres = PostMessageA(hwnd, WM_USER + 18, 0x42, 0x99);
    check(pres == 1, "PostMessageA failed");
    MSG msg;
    for (unsigned int i = 0; i < sizeof(msg); i++) ((char*)&msg)[i] = 0;
    int qres = PeekMessageA(&msg, hwnd, 0, 0, 1);
    check(qres == 1 && msg.message == WM_USER + 18, "PeekMessageA did not retrieve posted message");
    printf("[winmmap] Window Properties, Rect, and Synchronous/Asynchronous Messaging PASSED!\n");

    // 4. High-Precision Timing & Processor Telemetry
    printf("[winmmap] Testing High-Precision Timing & Telemetry...\n");
    ULONGLONG freq = 0;
    QueryPerformanceFrequency(&freq);
    check(freq > 0, "QueryPerformanceFrequency returned 0");

    ULONGLONG qpc1 = 0, qpc2 = 0;
    QueryPerformanceCounter(&qpc1);
    QueryPerformanceCounter(&qpc2);
    check(qpc2 >= qpc1, "QPC counter decreased");

    ULONGLONG cr = 0, ex = 0, kern = 0, usr = 0;
    GetProcessTimes((void*)~0ull, &cr, &ex, &kern, &usr);
    check(kern == 170000ull && usr == 337000ull, "GetProcessTimes Base-17/337 stamps mismatch");

    DWORD core = GetCurrentProcessorNumber();
    check(core == 0, "GetCurrentProcessorNumber != 0");
    printf("[winmmap] QPC, Process Times (170000/337000), and Processor Telemetry PASSED!\n");

    printf("[winmmap] ALL PHASE 6 SUBSYSTEM VERIFICATIONS PASSED!\n");
    ExitProcess(0);
    return 0;
}

void mainCRTStartup(void) {
    ExitProcess((unsigned)main());
}

