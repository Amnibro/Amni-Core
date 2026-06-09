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
__declspec(dllimport) void* CreatePen(int, int, DWORD);
__declspec(dllimport) void* SelectObject(void*, void*);
__declspec(dllimport) int MoveToEx(void*, int, int, void*);
__declspec(dllimport) int LineTo(void*, int, int);
__declspec(dllimport) int Ellipse(void*, int, int, int, int);
__declspec(dllimport) DWORD SetPixel(void*, int, int, DWORD);
__declspec(dllimport) DWORD SetTextColor(void*, DWORD);
__declspec(dllimport) int TextOutA(void*, int, int, const char*, int);
__declspec(dllimport) int SetDIBitsToDevice(void*, int, int, int, int, int, int, int, int, const void*, const void*, UINT);
__declspec(dllimport) void ExitProcess(UINT);
typedef struct { void* hwnd; UINT message; ULL wParam; ULL lParam; DWORD time; int ptx, pty; } MSG;
typedef struct { void* hdc; int fErase; int rc[4]; int fRestore; int fIncUpdate; char rgb[32]; } PAINTSTRUCT;
typedef struct { UINT s; void* wp; int a, b; void* i; void* ic; void* cu; void* bg; const char* m; const char* c; } WNDCLASSA;
typedef struct { DWORD sz; int w, h; unsigned short pl, bc; DWORD comp, si, xp, yp, cu, ci; } BMIH;
static unsigned char g_dib[120 * 80 * 4];
static LRESULT WndProc(void* h, UINT msg, ULL wp, ULL lp) {
    if (msg == 0x000F) {
        PAINTSTRUCT ps;
        void* hdc = BeginPaint(h, &ps);
        SetTextColor(hdc, 0x00404040u);
        TextOutA(hdc, 12, 8, "GDI: lines, ellipse, SetPixel + a DIB blit (browser primitive)", 60);
        void* pen = CreatePen(0, 2, 0x000000FFu);
        SelectObject(hdc, pen);
        MoveToEx(hdc, 24, 96, 0);
        LineTo(hdc, 210, 96);
        LineTo(hdc, 117, 40);
        LineTo(hdc, 24, 96);
        void* pen2 = CreatePen(0, 1, 0x00FF0000u);
        SelectObject(hdc, pen2);
        Ellipse(hdc, 250, 38, 380, 110);
        for (int i = 0; i < 40; i++) SetPixel(hdc, 250 + i * 3, 130, 0x00008000u);
        for (int y = 0; y < 80; y++) for (int x = 0; x < 120; x++) {
            unsigned char* p = g_dib + (y * 120 + x) * 4;
            p[0] = (unsigned char)(x * 2);
            p[1] = (unsigned char)(y * 3);
            p[2] = 110;
            p[3] = 0;
        }
        BMIH bmi;
        for (unsigned i = 0; i < sizeof(bmi); i++) ((char*)&bmi)[i] = 0;
        bmi.sz = 40; bmi.w = 120; bmi.h = -80; bmi.pl = 1; bmi.bc = 32;
        SetDIBitsToDevice(hdc, 24, 150, 120, 80, 0, 0, 0, 80, g_dib, &bmi, 0);
        TextOutA(hdc, 152, 188, "<- a DIB (in-memory pixel buffer) blitted into the window", 56);
        EndPaint(h, &ps);
        return 0;
    }
    if (msg == 0x0002) { PostQuitMessage(0); return 0; }
    return DefWindowProcA(h, msg, wp, lp);
}
void mainCRTStartup(void) {
    WNDCLASSA wc;
    for (unsigned i = 0; i < sizeof(wc); i++) ((char*)&wc)[i] = 0;
    wc.wp = (void*)WndProc;
    wc.c = "AmniPaintCls";
    RegisterClassA(&wc);
    void* h = CreateWindowExA(0, "AmniPaintCls", "GDI Drawing on Amni-Core", 0x00CF0000u, 150, 90, 540, 380, 0, 0, 0, 0);
    ShowWindow(h, 5);
    UpdateWindow(h);
    MSG msg;
    while (GetMessageA(&msg, 0, 0, 0)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
    ExitProcess(0);
}
