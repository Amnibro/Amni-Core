typedef unsigned int UINT;
typedef unsigned long DWORD;
#ifdef __i386__
typedef unsigned long ULL;
typedef long LRESULT;
#else
typedef unsigned long long ULL;
typedef long long LRESULT;
#endif
__declspec(dllimport) LRESULT DefWindowProcA(void*, UINT, ULL, ULL);
__declspec(dllimport) unsigned short RegisterClassA(const void*);
__declspec(dllimport) void* CreateWindowExA(DWORD, const char*, const char*, DWORD, int, int, int, int, void*, void*, void*, void*);
__declspec(dllimport) int ShowWindow(void*, int);
__declspec(dllimport) int UpdateWindow(void*);
__declspec(dllimport) int GetMessageA(void*, void*, UINT, UINT);
__declspec(dllimport) int TranslateMessage(const void*);
__declspec(dllimport) LRESULT DispatchMessageA(const void*);
__declspec(dllimport) void PostQuitMessage(int);
__declspec(dllimport) void* BeginPaint(void*, void*);
__declspec(dllimport) int EndPaint(void*, void*);
__declspec(dllimport) void* CreateSolidBrush(DWORD);
__declspec(dllimport) int FillRect(void*, const int*, void*);
__declspec(dllimport) DWORD SetTextColor(void*, DWORD);
__declspec(dllimport) int TextOutA(void*, int, int, const char*, int);
__declspec(dllimport) int Rectangle(void*, int, int, int, int);
__declspec(dllimport) void ExitProcess(UINT);
typedef struct { void* hwnd; UINT message; ULL wParam; ULL lParam; DWORD time; int ptx, pty; } MSG;
typedef struct { void* hdc; int fErase; int rc[4]; int fRestore; int fIncUpdate; char rgb[32]; } PAINTSTRUCT;
typedef struct {
    UINT style; void* lpfnWndProc; int cbClsExtra; int cbWndExtra;
    void* hInstance; void* hIcon; void* hCursor; void* hbrBackground;
    const char* lpszMenuName; const char* lpszClassName;
} WNDCLASSA;
static LRESULT WndProc(void* h, UINT msg, ULL wp, ULL lp) {
    if (msg == 0x000F) {
        PAINTSTRUCT ps;
        void* hdc = BeginPaint(h, &ps);
        int rc[4] = {12, 10, 320, 50};
        FillRect(hdc, rc, CreateSolidBrush(0x00E0C080u));
        SetTextColor(hdc, 0x00701810u);
        TextOutA(hdc, 24, 22, "Painted from WndProc on WM_PAINT", 32);
        SetTextColor(hdc, 0x00207018u);
        TextOutA(hdc, 16, 72, "Standard Win32 message loop on Amni-Core!", 41);
        Rectangle(hdc, 12, 100, 380, 152);
        SetTextColor(hdc, 0x00303030u);
        TextOutA(hdc, 26, 120, "GetMessage -> DispatchMessage -> WndProc", 40);
        EndPaint(h, &ps);
        return 0;
    }
    if (msg == 0x0002) { PostQuitMessage(0); return 0; }
    return DefWindowProcA(h, msg, wp, lp);
}
void __cdecl mainCRTStartup(void) {
    WNDCLASSA wc;
    for (unsigned i = 0; i < sizeof(wc); i++) ((char*)&wc)[i] = 0;
    wc.lpfnWndProc = (void*)WndProc;
    wc.lpszClassName = "AmniMsgClass";
    RegisterClassA(&wc);
    void* h = CreateWindowExA(0, "AmniMsgClass", "Win32 Message Loop on Amni-Core", 0x00CF0000u, 150, 110, 470, 330, 0, 0, 0, 0);
    ShowWindow(h, 5);
    UpdateWindow(h);
    MSG msg;
    while (GetMessageA(&msg, 0, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    ExitProcess(0);
}
