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
#define BOX_X 24
#define BOX_Y 70
#define BOX_W 360
#define BOX_H 36
static char g_text[128] = { 0 };
static int g_text_len = 0;
static int g_focused = 0;
static char g_submitted[128] = { 0 };
static int g_submitted_len = 0;
static void paint(void* h) {
    PAINTSTRUCT ps;
    void* hdc = BeginPaint(h, &ps);
    int hdr[4] = { 12, 10, 380, 50 };
    FillRect(hdc, hdr, CreateSolidBrush(0x0080C040u));
    SetTextColor(hdc, 0x00101010u);
    TextOutA(hdc, 24, 22, "Click the box below, then type", 31);
    FillRect(hdc, (int[4]){ BOX_X, BOX_Y, BOX_X + BOX_W, BOX_Y + BOX_H }, CreateSolidBrush(g_focused ? 0x00FFFFFFu : 0x00D8D8D8u));
    Rectangle(hdc, BOX_X, BOX_Y, BOX_X + BOX_W, BOX_Y + BOX_H);
    if (g_focused) Rectangle(hdc, BOX_X - 2, BOX_Y - 2, BOX_X + BOX_W + 2, BOX_Y + BOX_H + 2);
    SetTextColor(hdc, 0x00202020u);
    char shown[130];
    int p = 0;
    for (int i = 0; i < g_text_len; i++) shown[p++] = g_text[i];
    if (g_focused) shown[p++] = '_';
    TextOutA(hdc, BOX_X + 8, BOX_Y + 10, shown, p);
    Rectangle(hdc, 12, 130, 380, 182);
    SetTextColor(hdc, 0x00303030u);
    char buf[160];
    const char* lbl = "Last submitted (Enter): ";
    int q = 0;
    while (lbl[q]) { buf[q] = lbl[q]; q++; }
    for (int i = 0; i < g_submitted_len; i++) buf[q++] = g_submitted[i];
    buf[q] = 0;
    TextOutA(hdc, 24, 150, buf, q);
    EndPaint(h, &ps);
}
static LRESULT WndProc(void* h, UINT msg, ULL wp, ULL lp) {
    if (msg == 0x000F) { paint(h); return 0; }
    if (msg == 0x0201) {
        int cx = (int)(short)(lp & 0xFFFF);
        int cy = (int)(short)((lp >> 16) & 0xFFFF);
        int was = g_focused;
        g_focused = (cx >= BOX_X && cx < BOX_X + BOX_W && cy >= BOX_Y && cy < BOX_Y + BOX_H) ? 1 : 0;
        if (g_focused != was) paint(h);
        return 0;
    }
    if (msg == 0x0102) {
        if (!g_focused) return 0;
        char c = (char)wp;
        if (c >= 32 && c < 127 && g_text_len < 127) { g_text[g_text_len++] = c; paint(h); return 0; }
        if (c == 8 && g_text_len > 0) { g_text_len--; paint(h); return 0; }
        if (c == 13) {
            g_submitted_len = g_text_len;
            for (int i = 0; i < g_text_len; i++) g_submitted[i] = g_text[i];
            g_text_len = 0;
            paint(h);
            return 0;
        }
        return 0;
    }
    if (msg == 0x0002) { PostQuitMessage(0); return 0; }
    return DefWindowProcA(h, msg, wp, lp);
}
void mainCRTStartup(void) {
    WNDCLASSA wc;
    for (unsigned i = 0; i < sizeof(wc); i++) ((char*)&wc)[i] = 0;
    wc.lpfnWndProc = (void*)WndProc;
    wc.lpszClassName = "AmniTextClass";
    RegisterClassA(&wc);
    void* h = CreateWindowExA(0, "AmniTextClass", "Text Entry on Amni-Core", 0x00CF0000u, 180, 140, 430, 250, 0, 0, 0, 0);
    ShowWindow(h, 5);
    UpdateWindow(h);
    MSG msg;
    while (GetMessageA(&msg, 0, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    ExitProcess(0);
}
