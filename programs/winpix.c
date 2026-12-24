// programs/winpix.c - Guest PE test for Phase 14: TLS/FLS, FILETIME, GDI bitmaps.

typedef unsigned int DWORD;
typedef unsigned short WORD;
typedef int BOOL;
typedef int LONG;
typedef void* HANDLE;
typedef unsigned long long ULONG_PTR;

typedef struct {
    WORD wYear;
    WORD wMonth;
    WORD wDayOfWeek;
    WORD wDay;
    WORD wHour;
    WORD wMinute;
    WORD wSecond;
    WORD wMilliseconds;
} SYSTEMTIME;

typedef struct {
    DWORD dwLowDateTime;
    DWORD dwHighDateTime;
} FILETIME;

__declspec(dllimport) int printf(const char*, ...);
__declspec(dllimport) void ExitProcess(unsigned int);
__declspec(dllimport) DWORD GetLastError(void);
__declspec(dllimport) void SetLastError(DWORD);

__declspec(dllimport) DWORD TlsAlloc(void);
__declspec(dllimport) BOOL TlsFree(DWORD);
__declspec(dllimport) void* TlsGetValue(DWORD);
__declspec(dllimport) BOOL TlsSetValue(DWORD, void*);
__declspec(dllimport) DWORD FlsAlloc(void (*)(void*));
__declspec(dllimport) BOOL FlsFree(DWORD);
__declspec(dllimport) void* FlsGetValue(DWORD);
__declspec(dllimport) BOOL FlsSetValue(DWORD, void*);
__declspec(dllimport) HANDLE CreateThread(void*, ULONG_PTR, void*, void*, DWORD, DWORD*);
__declspec(dllimport) DWORD WaitForSingleObject(HANDLE, DWORD);

__declspec(dllimport) void GetSystemTime(SYSTEMTIME*);
__declspec(dllimport) BOOL SystemTimeToFileTime(const SYSTEMTIME*, FILETIME*);
__declspec(dllimport) BOOL FileTimeToSystemTime(const FILETIME*, SYSTEMTIME*);
__declspec(dllimport) LONG CompareFileTime(const FILETIME*, const FILETIME*);
__declspec(dllimport) BOOL FileTimeToLocalFileTime(const FILETIME*, FILETIME*);
__declspec(dllimport) BOOL LocalFileTimeToFileTime(const FILETIME*, FILETIME*);

__declspec(dllimport) HANDLE GetDC(HANDLE);
__declspec(dllimport) HANDLE CreateCompatibleDC(HANDLE);
__declspec(dllimport) BOOL DeleteDC(HANDLE);
__declspec(dllimport) HANDLE CreateCompatibleBitmap(HANDLE, int, int);
__declspec(dllimport) HANDLE CreateBitmap(int, int, DWORD, DWORD, const void*);
__declspec(dllimport) HANDLE SelectObject(HANDLE, HANDLE);
__declspec(dllimport) BOOL DeleteObject(HANDLE);
__declspec(dllimport) HANDLE CreatePen(int, int, DWORD);
__declspec(dllimport) DWORD SetPixel(HANDLE, int, int, DWORD);
__declspec(dllimport) DWORD GetPixel(HANDLE, int, int);
__declspec(dllimport) BOOL BitBlt(HANDLE, int, int, int, int, HANDLE, int, int, DWORD);

static DWORD g_tls_idx;
static int g_child_null;
static int g_child_own;
static void* g_fls_seen;
static int g_fls_hits;

static unsigned long long ft_ticks(const FILETIME* ft) {
    return ((unsigned long long)ft->dwHighDateTime << 32) | ft->dwLowDateTime;
}

static void ft_set(FILETIME* ft, unsigned long long ticks) {
    ft->dwLowDateTime = (DWORD)ticks;
    ft->dwHighDateTime = (DWORD)(ticks >> 32);
}

static int fail(int code, const char* msg) {
    printf("[winpix] FAIL: %s\n", msg);
    return code;
}

static void fls_cb(void* p) {
    g_fls_seen = p;
    g_fls_hits++;
}

static unsigned long child(void* arg) {
    (void)arg;
    void* cur = TlsGetValue(g_tls_idx);
    g_child_null = (cur == 0 && GetLastError() == 0);
    if (!TlsSetValue(g_tls_idx, (void*)(ULONG_PTR)0x1111)) return 1;
    g_child_own = (TlsGetValue(g_tls_idx) == (void*)(ULONG_PTR)0x1111);
    DWORD fi = FlsAlloc(fls_cb);
    if (fi == 0xFFFFFFFFu) return 2;
    if (!FlsSetValue(fi, (void*)(ULONG_PTR)0x2222)) return 3;
    return 0;
}

static int st_eq(const SYSTEMTIME* a, const SYSTEMTIME* b) {
    return a->wYear == b->wYear && a->wMonth == b->wMonth && a->wDay == b->wDay
        && a->wHour == b->wHour && a->wMinute == b->wMinute
        && a->wSecond == b->wSecond && a->wMilliseconds == b->wMilliseconds
        && a->wDayOfWeek == b->wDayOfWeek;
}

static int test_tls(void) {
    g_tls_idx = TlsAlloc();
    if (g_tls_idx == 0xFFFFFFFFu) return fail(1, "TlsAlloc");
    if (!TlsSetValue(g_tls_idx, (void*)(ULONG_PTR)0x1717)) return fail(1, "TlsSetValue parent");

    SetLastError(1);
    if (TlsGetValue(0xFFFFFFFFu) != 0 || GetLastError() != 87) return fail(1, "TlsGetValue invalid index");
    if (!TlsSetValue(g_tls_idx, 0)) return fail(1, "TlsSetValue NULL");
    SetLastError(1);
    if (TlsGetValue(g_tls_idx) != 0 || GetLastError() != 0) return fail(1, "TlsGetValue NULL keeps success");
    if (!TlsSetValue(g_tls_idx, (void*)(ULONG_PTR)0x1717)) return fail(1, "TlsSetValue restore");

    DWORD tid = 0;
    HANDLE th = CreateThread(0, 0, (void*)child, 0, 0, &tid);
    if (!th || !tid || WaitForSingleObject(th, 7000)) return fail(1, "CreateThread");
    if (!g_child_null || !g_child_own) return fail(1, "per-thread TLS isolation");
    if (TlsGetValue(g_tls_idx) != (void*)(ULONG_PTR)0x1717) return fail(1, "parent TLS clobbered");
    if (g_fls_hits != 1 || g_fls_seen != (void*)(ULONG_PTR)0x2222) return fail(1, "FLS callback on thread exit");

    DWORD fi = FlsAlloc(fls_cb);
    if (fi == 0xFFFFFFFFu) return fail(1, "FlsAlloc");
    if (!FlsSetValue(fi, (void*)(ULONG_PTR)0x3333)) return fail(1, "FlsSetValue");
    if (FlsGetValue(fi) != (void*)(ULONG_PTR)0x3333) return fail(1, "FlsGetValue");
    if (!FlsFree(fi)) return fail(1, "FlsFree");
    if (g_fls_hits != 2 || g_fls_seen != (void*)(ULONG_PTR)0x3333) return fail(1, "FLS callback on FlsFree");
    if (FlsGetValue(fi) != 0 || GetLastError() != 87) return fail(1, "FlsGetValue after free");

    DWORD extra[85];
    int n = 0;
    for (;;) {
        DWORD id = TlsAlloc();
        if (id == 0xFFFFFFFFu) break;
        if (n >= 85) return fail(1, "TlsAlloc exceeded slot cap");
        extra[n++] = id;
    }
    if (n != 84 || GetLastError() != 8) return fail(1, "TLS slot exhaustion");
    for (int i = 0; i < n; i++) {
        if (!TlsFree(extra[i])) return fail(1, "TlsFree extra");
    }
    if (!TlsFree(g_tls_idx)) return fail(1, "TlsFree parent");
    if (TlsFree(g_tls_idx)) return fail(1, "TlsFree twice");
    printf("[winpix] Test 1: TLS/FLS per-thread storage PASS\n");
    return 0;
}

static int test_time(void) {
    SYSTEMTIME st;
    SYSTEMTIME back;
    FILETIME ft;
    FILETIME local;

    st.wYear = 1970; st.wMonth = 1; st.wDayOfWeek = 0; st.wDay = 1;
    st.wHour = 0; st.wMinute = 0; st.wSecond = 0; st.wMilliseconds = 0;
    if (!SystemTimeToFileTime(&st, &ft)) return fail(2, "SystemTimeToFileTime 1970");
    if (ft_ticks(&ft) != 116444736000000000ull) return fail(2, "1970 epoch ticks");
    if (!FileTimeToSystemTime(&ft, &back)) return fail(2, "FileTimeToSystemTime 1970");
    st.wDayOfWeek = 4;
    if (!st_eq(&st, &back)) return fail(2, "1970 round trip");

    st.wYear = 1601; st.wMonth = 1; st.wDay = 1; st.wDayOfWeek = 9;
    st.wHour = 0; st.wMinute = 0; st.wSecond = 0; st.wMilliseconds = 0;
    if (!SystemTimeToFileTime(&st, &ft) || ft_ticks(&ft) != 0) return fail(2, "1601 epoch");
    if (!FileTimeToSystemTime(&ft, &back) || back.wDayOfWeek != 1 || back.wYear != 1601) return fail(2, "1601 Monday");

    st.wYear = 2026; st.wMonth = 10; st.wDay = 4; st.wDayOfWeek = 0;
    st.wHour = 12; st.wMinute = 30; st.wSecond = 45; st.wMilliseconds = 500;
    if (!SystemTimeToFileTime(&st, &ft)) return fail(2, "SystemTimeToFileTime 2026");
    if (ft_ticks(&ft) != 134355906455000000ull) return fail(2, "2026-10-04 ticks");
    if (!FileTimeToSystemTime(&ft, &back) || back.wDayOfWeek != 0) return fail(2, "2026-10-04 Sunday");
    st.wDayOfWeek = 0;
    if (!st_eq(&st, &back)) return fail(2, "2026 round trip");

    st.wYear = 2000; st.wMonth = 2; st.wDay = 29; st.wHour = 0; st.wMinute = 0; st.wSecond = 0; st.wMilliseconds = 0;
    if (!SystemTimeToFileTime(&st, &ft)) return fail(2, "2000-02-29 leap");
    st.wYear = 1900; st.wDay = 29;
    if (SystemTimeToFileTime(&st, &ft)) return fail(2, "1900-02-29 accepted");
    st.wMonth = 3; st.wDay = 1;
    if (!SystemTimeToFileTime(&st, &ft) || ft_ticks(&ft) != 94405824000000000ull) return fail(2, "1900-03-01");

    st.wMonth = 0;
    if (SystemTimeToFileTime(&st, &ft)) return fail(2, "month 0 accepted");

    FILETIME a, b;
    ft_set(&a, 1000);
    ft_set(&b, 2000);
    if (CompareFileTime(&a, &b) != -1 || CompareFileTime(&b, &a) != 1 || CompareFileTime(&a, &a) != 0)
        return fail(2, "CompareFileTime");
    if (!FileTimeToLocalFileTime(&a, &local) || ft_ticks(&local) != 1000) return fail(2, "FileTimeToLocalFileTime");
    if (!LocalFileTimeToFileTime(&local, &b) || ft_ticks(&b) != 1000) return fail(2, "LocalFileTimeToFileTime");

    GetSystemTime(&st);
    if (!SystemTimeToFileTime(&st, &ft) || !FileTimeToSystemTime(&ft, &back) || !st_eq(&st, &back))
        return fail(2, "GetSystemTime round trip");

    printf("[winpix] Test 2: FILETIME conversion PASS\n");
    return 0;
}

static int test_gdi(void) {
    HANDLE dc = CreateCompatibleDC(0);
    HANDLE bmp = CreateCompatibleBitmap(dc, 8, 4);
    if (!dc || !bmp) return fail(3, "CreateCompatibleDC/Bitmap");
    HANDLE prev = SelectObject(dc, bmp);
    if (!prev) return fail(3, "SelectObject bitmap");
    if (SetPixel(dc, 1, 2, 0x0000FF00u) != 0) return fail(3, "SetPixel initial");
    if (GetPixel(dc, 1, 2) != 0x0000FF00u) return fail(3, "GetPixel");
    if (GetPixel(dc, -1, 0) != 0xFFFFFFFFu) return fail(3, "GetPixel outside");
    if (SetPixel(dc, 1, 2, 0x000000FFu) != 0x0000FF00u) return fail(3, "SetPixel returns previous");

    HANDLE pen = CreatePen(0, 1, 0x000000FFu);
    HANDLE old_pen = SelectObject(dc, pen);
    if (!old_pen || SelectObject(dc, old_pen) != pen) return fail(3, "SelectObject pen");
    SelectObject(dc, bmp);

    HANDLE dc2 = CreateCompatibleDC(0);
    HANDLE bmp2 = CreateCompatibleBitmap(dc2, 8, 4);
    if (!SelectObject(dc2, bmp2)) return fail(3, "SelectObject dest");
    if (!BitBlt(dc2, 0, 0, 8, 4, dc, 0, 0, 0x00CC0020u)) return fail(3, "BitBlt SRCCOPY");
    if (GetPixel(dc2, 1, 2) != 0x000000FFu) return fail(3, "SRCCOPY pixel");
    if (!BitBlt(dc2, 0, 0, 1, 1, 0, 0, 0, 0x00000042u)) return fail(3, "BitBlt BLACKNESS");
    if (GetPixel(dc2, 0, 0) != 0) return fail(3, "BLACKNESS pixel");
    if (!BitBlt(dc2, 3, 0, 1, 1, 0, 0, 0, 0x00FF0062u)) return fail(3, "BitBlt WHITENESS");
    if (GetPixel(dc2, 3, 0) != 0x00FFFFFFu) return fail(3, "WHITENESS pixel");

    SetPixel(dc, 0, 0, 0x0000F0F0u);
    SetPixel(dc2, 0, 0, 0x0000FF00u);
    if (!BitBlt(dc2, 0, 0, 1, 1, dc, 0, 0, 0x008800C6u)) return fail(3, "BitBlt SRCAND");
    if (GetPixel(dc2, 0, 0) != 0x0000F000u) return fail(3, "SRCAND pixel");

    DWORD px[4] = {0x10u, 0x20u, 0x30u, 0x40u};
    HANDLE raw = CreateBitmap(2, 2, 1, 32, px);
    HANDLE dc3 = CreateCompatibleDC(0);
    if (!raw || !SelectObject(dc3, raw)) return fail(3, "CreateBitmap 32");
    if (GetPixel(dc3, 1, 0) != 0x20u || GetPixel(dc3, 0, 1) != 0x30u || GetPixel(dc3, 1, 1) != 0x40u)
        return fail(3, "CreateBitmap pixels");

    unsigned char bgr[8] = {0x10, 0x20, 0x30, 0x01, 0x02, 0x03, 0, 0};
    HANDLE raw24 = CreateBitmap(2, 1, 1, 24, bgr);
    if (!raw24 || !SelectObject(dc3, raw24)) return fail(3, "CreateBitmap 24");
    if (GetPixel(dc3, 0, 0) != 0x00102030u || GetPixel(dc3, 1, 0) != 0x00010203u)
        return fail(3, "24-bit pixels");

    if (!DeleteDC(dc3)) return fail(3, "DeleteDC");
    HANDLE dc4 = CreateCompatibleDC(0);
    if (!SelectObject(dc4, raw)) return fail(3, "bitmap survived DeleteDC");
    if (GetPixel(dc4, 0, 0) != 0x10u) return fail(3, "pixel survived DeleteDC");
    if (!DeleteObject(raw)) return fail(3, "DeleteObject");
    if (GetPixel(dc4, 0, 0) != 0x00FFFFFFu) return fail(3, "deselect back to stock");

    HANDLE screen = GetDC(0);
    if (DeleteDC(screen)) return fail(3, "DeleteDC screen");
    if (SetPixel(screen, 3, 5, 0x00008080u) != 0) return fail(3, "screen SetPixel");
    if (GetPixel(screen, 3, 5) != 0x00008080u) return fail(3, "screen GetPixel");

    if (!DeleteObject(bmp) || !DeleteObject(bmp2) || !DeleteObject(raw24)) return fail(3, "DeleteObject bitmaps");
    if (!DeleteDC(dc) || !DeleteDC(dc2) || !DeleteDC(dc4)) return fail(3, "DeleteDC memory");
    printf("[winpix] Test 3: GDI memory bitmap and BitBlt PASS\n");
    return 0;
}

int main(void) {
    printf("[winpix] === Starting Phase 14 TLS, FILETIME, and GDI Tests ===\n");
    int rc = test_tls();
    if (rc) return rc;
    rc = test_time();
    if (rc) return rc;
    rc = test_gdi();
    if (rc) return rc;
    printf("[winpix] ALL 3 TESTS COMPLETED SUCCESSFULLY. 100%% GREEN.\n");
    return 0;
}

void mainCRTStartup(void) {
    ExitProcess((unsigned)main());
}
