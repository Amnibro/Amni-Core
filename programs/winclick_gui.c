typedef unsigned int UINT;
typedef unsigned long DWORD;
typedef unsigned long long ULL;
typedef long long LRESULT;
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
static int g_clicks = 0;
static int utoa(unsigned v, char* b) { char t[16]; int n = 0; if (!v) { b[0] = '0'; return 1; } while (v) { t[n++] = (char)('0' + v % 10); v /= 10; } for (int i = 0; i < n; i++) b[i] = t[n - 1 - i]; return n; }
static void paint(void* h) {
    PAINTSTRUCT ps;
    void* hdc = BeginPaint(h, &ps);
    int rc[4] = {12, 10, 320, 50};
    FillRect(hdc, rc, CreateSolidBrush(g_clicks & 1 ? 0x00C08040u : 0x0040A0C0u));
    SetTextColor(hdc, 0x00101010u);
    TextOutA(hdc, 24, 22, "Click anywhere in this window", 30);
    Rectangle(hdc, 12, 100, 380, 152);
    SetTextColor(hdc, 0x00303030u);
    char buf[32]; const char* lbl = "Clicks so far: "; int p = 0;
    while (lbl[p]) { buf[p] = lbl[p]; p++; }
    p += utoa((unsigned)g_clicks, buf + p);
    buf[p] = 0;
    TextOutA(hdc, 26, 120, buf, p);
    EndPaint(h, &ps);
}
static LRESULT WndProc(void* h, UINT msg, ULL wp, ULL lp) {
    if (msg == 0x000F) { paint(h); return 0; }
    if (msg == 0x0201) { g_clicks++; paint(h); return 0; }
    if (msg == 0x0002) { PostQuitMessage(0); return 0; }
    return DefWindowProcA(h, msg, wp, lp);
}
void mainCRTStartup(void) {
    WNDCLASSA wc;
    for (unsigned i = 0; i < sizeof(wc); i++) ((char*)&wc)[i] = 0;
    wc.lpfnWndProc = (void*)WndProc;
    wc.lpszClassName = "AmniClickClass";
    RegisterClassA(&wc);
    void* h = CreateWindowExA(0, "AmniClickClass", "Click Counter on Amni-Core", 0x00CF0000u, 160, 120, 470, 330, 0, 0, 0, 0);
    ShowWindow(h, 5);
    UpdateWindow(h);
    MSG msg;
    while (GetMessageA(&msg, 0, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    ExitProcess(0);
}
