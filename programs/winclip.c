// programs/winclip.c - Guest Windows PE test for Phase 12: Win32 Clipboard, GDI Text Metrics & Window Placement

typedef unsigned int DWORD;
typedef unsigned short WORD;
typedef unsigned char BYTE;
typedef unsigned long long ULONG_PTR;
typedef unsigned long long SIZE_T;
typedef long long LONG_PTR;
typedef int BOOL;
typedef void* HWND;
typedef void* HDC;
typedef void* HANDLE;
typedef void* HINSTANCE;
typedef void* HICON;
typedef void* HCURSOR;
typedef void* HBRUSH;
typedef LONG_PTR (*WNDPROC)(HWND, unsigned int, unsigned long long, unsigned long long);

#define CF_TEXT             1
#define CF_BITMAP           2
#define CF_UNICODETEXT      13

#define DT_CENTER           0x00000001
#define DT_RIGHT            0x00000002
#define DT_VCENTER          0x00000004
#define DT_BOTTOM           0x00000008
#define DT_WORDBREAK        0x00000010
#define DT_SINGLELINE       0x00000020
#define DT_CALCRECT         0x00000400

#define SWP_NOSIZE          0x0001
#define SWP_NOMOVE          0x0002
#define SWP_NOZORDER        0x0004
#define SWP_NOREDRAW        0x0008
#define SWP_NOACTIVATE      0x0010
#define SWP_SHOWWINDOW      0x0040
#define SWP_HIDEWINDOW      0x0080

#define WS_OVERLAPPEDWINDOW 0x00CF0000

typedef struct {
    int left;
    int top;
    int right;
    int bottom;
} RECT, *LPRECT;

typedef struct {
    int cx;
    int cy;
} SIZE, *LPSIZE;

typedef struct {
    int x;
    int y;
} POINT;

typedef struct {
    unsigned int style;
    WNDPROC lpfnWndProc;
    int cbClsExtra;
    int cbWndExtra;
    HINSTANCE hInstance;
    HICON hIcon;
    HCURSOR hCursor;
    HBRUSH hbrBackground;
    const char* lpszMenuName;
    const char* lpszClassName;
} WNDCLASSA;

typedef struct {
    int tmHeight;
    int tmAscent;
    int tmDescent;
    int tmInternalLeading;
    int tmExternalLeading;
    int tmAveCharWidth;
    int tmMaxCharWidth;
    int tmWeight;
    int tmOverhang;
    int tmDigitizedAspectX;
    int tmDigitizedAspectY;
    BYTE tmFirstChar;
    BYTE tmLastChar;
    BYTE tmDefaultChar;
    BYTE tmBreakChar;
    BYTE tmItalic;
    BYTE tmUnderlined;
    BYTE tmStruckOut;
    BYTE tmPitchAndFamily;
    BYTE tmCharSet;
} TEXTMETRICA, *LPTEXTMETRICA;

typedef struct {
    unsigned int length;
    unsigned int flags;
    unsigned int showCmd;
    POINT ptMinPosition;
    POINT ptMaxPosition;
    RECT rcNormalPosition;
} WINDOWPLACEMENT, *LPWINDOWPLACEMENT;

// CRT imports
__declspec(dllimport) int printf(const char*, ...);
__declspec(dllimport) int strcmp(const char*, const char*);
__declspec(dllimport) void ExitProcess(unsigned int);

// USER32 imports
__declspec(dllimport) WORD RegisterClassA(const WNDCLASSA*);
__declspec(dllimport) HWND CreateWindowExA(DWORD, const char*, const char*, DWORD, int, int, int, int, HWND, void*, HINSTANCE, void*);
__declspec(dllimport) BOOL OpenClipboard(HWND);
__declspec(dllimport) BOOL CloseClipboard(void);
__declspec(dllimport) BOOL EmptyClipboard(void);
__declspec(dllimport) HANDLE SetClipboardData(unsigned int, HANDLE);
__declspec(dllimport) HANDLE GetClipboardData(unsigned int);
__declspec(dllimport) BOOL IsClipboardFormatAvailable(unsigned int);
__declspec(dllimport) unsigned int EnumClipboardFormats(unsigned int);
__declspec(dllimport) unsigned int RegisterClipboardFormatA(const char*);
__declspec(dllimport) int DrawTextA(HDC, const char*, int, LPRECT, unsigned int);
__declspec(dllimport) BOOL SetWindowPos(HWND, HWND, int, int, int, int, unsigned int);
__declspec(dllimport) BOOL MoveWindow(HWND, int, int, int, int, BOOL);
__declspec(dllimport) BOOL GetWindowPlacement(HWND, LPWINDOWPLACEMENT);
__declspec(dllimport) BOOL SetWindowPlacement(HWND, const WINDOWPLACEMENT*);

// GDI32 imports
__declspec(dllimport) BOOL GetTextMetricsA(HDC, LPTEXTMETRICA);
__declspec(dllimport) BOOL GetTextExtentPoint32A(HDC, const char*, int, LPSIZE);

static LONG_PTR DummyWndProc(HWND hwnd, unsigned int msg, unsigned long long wp, unsigned long long lp) {
    (void)hwnd; (void)msg; (void)wp; (void)lp;
    return 0;
}

int main(void) {
    printf("[winclip] === Starting Phase 12 Win32 Clipboard & Placement Tests ===\n");

    // -------------------------------------------------------------
    // Test 1: OpenClipboard + EmptyClipboard + SetClipboardData + GetClipboardData
    // -------------------------------------------------------------
    if (!OpenClipboard(0)) {
        printf("[winclip] FAIL: OpenClipboard returned FALSE\n");
        return 1;
    }
    if (!EmptyClipboard()) {
        printf("[winclip] FAIL: EmptyClipboard returned FALSE\n");
        return 2;
    }

    const char* sample_text = "AmniOS Fast Clipboard Test String";
    HANDLE hSet = SetClipboardData(CF_TEXT, (HANDLE)sample_text);
    if (!hSet) {
        printf("[winclip] FAIL: SetClipboardData returned NULL\n");
        return 3;
    }

    HANDLE hGet = GetClipboardData(CF_TEXT);
    if (!hGet) {
        printf("[winclip] FAIL: GetClipboardData(CF_TEXT) returned NULL\n");
        return 4;
    }
    if (strcmp((const char*)hGet, sample_text) != 0) {
        printf("[winclip] FAIL: Clipboard content mismatch: got '%s'\n", (const char*)hGet);
        return 5;
    }
    printf("[winclip] Test 1: SetClipboardData & GetClipboardData CF_TEXT PASS\n");

    // -------------------------------------------------------------
    // Test 2: Cross-Format Automatic Synthesis (ANSI -> UTF-16)
    // -------------------------------------------------------------
    HANDLE hUni = GetClipboardData(CF_UNICODETEXT);
    if (!hUni) {
        printf("[winclip] FAIL: GetClipboardData(CF_UNICODETEXT) synthesis returned NULL\n");
        return 6;
    }
    const unsigned short* wstr = (const unsigned short*)hUni;
    // Check first 4 characters: 'A', 'm', 'n', 'i'
    if (wstr[0] != 'A' || wstr[1] != 'm' || wstr[2] != 'n' || wstr[3] != 'i') {
        printf("[winclip] FAIL: UTF-16 synthesis character mismatch: %c%c%c%c\n", (char)wstr[0], (char)wstr[1], (char)wstr[2], (char)wstr[3]);
        return 7;
    }
    printf("[winclip] Test 2: Cross-format ANSI -> UTF-16 synthesis PASS\n");

    // -------------------------------------------------------------
    // Test 3: IsClipboardFormatAvailable & EnumClipboardFormats
    // -------------------------------------------------------------
    if (!IsClipboardFormatAvailable(CF_TEXT)) {
        printf("[winclip] FAIL: IsClipboardFormatAvailable(CF_TEXT) returned FALSE\n");
        return 8;
    }
    if (!IsClipboardFormatAvailable(CF_UNICODETEXT)) {
        printf("[winclip] FAIL: IsClipboardFormatAvailable(CF_UNICODETEXT) returned FALSE\n");
        return 9;
    }
    if (IsClipboardFormatAvailable(9999)) {
        printf("[winclip] FAIL: IsClipboardFormatAvailable(9999) returned TRUE\n");
        return 10;
    }

    unsigned int fmt1 = EnumClipboardFormats(0);
    if (fmt1 != CF_TEXT) {
        printf("[winclip] FAIL: EnumClipboardFormats(0) = %u, expected %u (CF_TEXT)\n", fmt1, CF_TEXT);
        return 11;
    }
    unsigned int fmt2 = EnumClipboardFormats(fmt1);
    if (fmt2 != CF_UNICODETEXT) {
        printf("[winclip] FAIL: EnumClipboardFormats(CF_TEXT) = %u, expected %u (CF_UNICODETEXT)\n", fmt2, CF_UNICODETEXT);
        return 12;
    }

    if (!CloseClipboard()) {
        printf("[winclip] FAIL: CloseClipboard returned FALSE\n");
        return 13;
    }
    printf("[winclip] Test 3: IsClipboardFormatAvailable & EnumClipboardFormats PASS\n");

    // -------------------------------------------------------------
    // Test 4: Custom Clipboard Format Registration
    // -------------------------------------------------------------
    unsigned int custom_fmt = RegisterClipboardFormatA("AMNI_CUSTOM_CLIPBOARD_DATA");
    if (custom_fmt < 0xC000) {
        printf("[winclip] FAIL: RegisterClipboardFormatA returned 0x%X (< 0xC000)\n", custom_fmt);
        return 14;
    }
    OpenClipboard(0);
    SetClipboardData(custom_fmt, (HANDLE)"Custom Payload 12345");
    if (!IsClipboardFormatAvailable(custom_fmt)) {
        printf("[winclip] FAIL: IsClipboardFormatAvailable(custom_fmt) returned FALSE\n");
        return 15;
    }
    HANDLE hCust = GetClipboardData(custom_fmt);
    if (!hCust || strcmp((const char*)hCust, "Custom Payload 12345") != 0) {
        printf("[winclip] FAIL: Custom format payload mismatch: %s\n", hCust ? (const char*)hCust : "NULL");
        return 16;
    }
    CloseClipboard();
    printf("[winclip] Test 4: RegisterClipboardFormatA & custom payload PASS\n");

    // -------------------------------------------------------------
    // Test 5: GDI Text Metrics (GetTextMetricsA)
    // -------------------------------------------------------------
    TEXTMETRICA tm;
    if (!GetTextMetricsA((HDC)0x5000, &tm)) {
        printf("[winclip] FAIL: GetTextMetricsA returned FALSE\n");
        return 17;
    }
    if (tm.tmHeight != tm.tmAscent + tm.tmDescent || tm.tmHeight < 12 || tm.tmHeight > 32 || tm.tmAveCharWidth < 4 || tm.tmAveCharWidth > 16) {
        printf("[winclip] FAIL: Font metrics unexpected: h=%d, asc=%d, desc=%d, avgw=%d\n",
               tm.tmHeight, tm.tmAscent, tm.tmDescent, tm.tmAveCharWidth);
        return 18;
    }
    printf("[winclip] Test 5: GetTextMetricsA font metrics PASS\n");

    // -------------------------------------------------------------
    // Test 6: Text Extents (GetTextExtentPoint32A) & Layout (DrawTextA DT_CALCRECT)
    // -------------------------------------------------------------
    SIZE sz;
    if (!GetTextExtentPoint32A((HDC)0x5000, "12345678", 8, &sz)) {
        printf("[winclip] FAIL: GetTextExtentPoint32A returned FALSE\n");
        return 19;
    }
    if (sz.cx < 24 || sz.cx > 128 || sz.cy != tm.tmHeight) {
        printf("[winclip] FAIL: GetTextExtentPoint32A extent unexpected: cx=%d, cy=%d (line height %d)\n", sz.cx, sz.cy, tm.tmHeight);
        return 20;
    }

    RECT rc = { 10, 20, 0, 0 };
    int calcH = DrawTextA((HDC)0x5000, "Header Line\nSecond Line\nThird Line", -1, &rc, DT_CALCRECT);
    if (calcH != 3 * tm.tmHeight) { // 3 lines * 16
        printf("[winclip] FAIL: DrawTextA DT_CALCRECT height = %d, expected %d\n", calcH, 3 * tm.tmHeight);
        return 21;
    }
    // "Second Line" has 11 chars * 8 = 88.
    // rc.right = 10 + 88 = 98. rc.bottom = 20 + 48 = 68.
    if (rc.right <= rc.left || rc.right - rc.left > 200 || rc.bottom - rc.top != calcH) {
        printf("[winclip] FAIL: DrawTextA DT_CALCRECT rect unexpected: right=%d, bottom=%d\n", rc.right, rc.bottom);
        return 22;
    }
    printf("[winclip] Test 6: GetTextExtentPoint32A and DrawTextA DT_CALCRECT PASS\n");

    // -------------------------------------------------------------
    // Test 7: Window Geometry & Placement (SetWindowPos, MoveWindow, WindowPlacement)
    // -------------------------------------------------------------
    WNDCLASSA wc = {0};
    wc.lpfnWndProc = DummyWndProc;
    wc.lpszClassName = "AmniClipTestClass";
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowExA(0, "AmniClipTestClass", "Clip Window", WS_OVERLAPPEDWINDOW,
                                10, 10, 200, 150, 0, 0, 0, 0);
    if (!hwnd) {
        printf("[winclip] FAIL: CreateWindowExA returned NULL\n");
        return 23;
    }

    if (!SetWindowPos(hwnd, 0, 50, 60, 300, 250, SWP_SHOWWINDOW)) {
        printf("[winclip] FAIL: SetWindowPos returned FALSE\n");
        return 24;
    }

    WINDOWPLACEMENT wp = {0};
    wp.length = sizeof(wp);
    if (!GetWindowPlacement(hwnd, &wp)) {
        printf("[winclip] FAIL: GetWindowPlacement returned FALSE\n");
        return 25;
    }
    if (wp.rcNormalPosition.left != 50 || wp.rcNormalPosition.top != 60 ||
        wp.rcNormalPosition.right != 350 || wp.rcNormalPosition.bottom != 310 || wp.showCmd != 1) {
        printf("[winclip] FAIL: GetWindowPlacement mismatch after SetWindowPos: (%d,%d,%d,%d) showCmd=%d\n",
               wp.rcNormalPosition.left, wp.rcNormalPosition.top,
               wp.rcNormalPosition.right, wp.rcNormalPosition.bottom, wp.showCmd);
        return 26;
    }

    if (!MoveWindow(hwnd, 100, 120, 500, 400, 1)) {
        printf("[winclip] FAIL: MoveWindow returned FALSE\n");
        return 27;
    }
    GetWindowPlacement(hwnd, &wp);
    if (wp.rcNormalPosition.left != 100 || wp.rcNormalPosition.top != 120 ||
        wp.rcNormalPosition.right != 600 || wp.rcNormalPosition.bottom != 520) {
        printf("[winclip] FAIL: GetWindowPlacement mismatch after MoveWindow: (%d,%d,%d,%d)\n",
               wp.rcNormalPosition.left, wp.rcNormalPosition.top,
               wp.rcNormalPosition.right, wp.rcNormalPosition.bottom);
        return 28;
    }

    // Update via SetWindowPlacement
    wp.rcNormalPosition.left = 150;
    wp.rcNormalPosition.top = 180;
    wp.rcNormalPosition.right = 750;
    wp.rcNormalPosition.bottom = 680;
    wp.showCmd = 1;
    if (!SetWindowPlacement(hwnd, &wp)) {
        printf("[winclip] FAIL: SetWindowPlacement returned FALSE\n");
        return 29;
    }
    WINDOWPLACEMENT wp2 = {0};
    GetWindowPlacement(hwnd, &wp2);
    if (wp2.rcNormalPosition.left != 150 || wp2.rcNormalPosition.top != 180 ||
        wp2.rcNormalPosition.right != 750 || wp2.rcNormalPosition.bottom != 680) {
        printf("[winclip] FAIL: WindowPlacement mismatch after SetWindowPlacement: (%d,%d,%d,%d)\n",
               wp2.rcNormalPosition.left, wp2.rcNormalPosition.top,
               wp2.rcNormalPosition.right, wp2.rcNormalPosition.bottom);
        return 30;
    }
    printf("[winclip] Test 7: Window placement and geometry automation PASS\n");

    printf("[winclip] ALL 7 TESTS COMPLETED SUCCESSFULLY! 100%% GREEN.\n");
    return 0;
}

void mainCRTStartup(void) {
    ExitProcess((unsigned)main());
}
