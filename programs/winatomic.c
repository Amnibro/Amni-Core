// programs/winatomic.c - Guest Windows PE test for Phase 13: Win32 Synchronization, Dynamic Modules & Timers

typedef unsigned int DWORD;
typedef unsigned short WORD;
typedef unsigned char BYTE;
typedef unsigned long long ULONG_PTR;
typedef unsigned long long SIZE_T;
typedef long long LONG_PTR;
typedef int LONG;
typedef long long LONG64;
typedef int BOOL;
typedef void* HWND;
typedef void* HANDLE;
typedef void* HMODULE;
typedef void (*FARPROC)(void);
typedef void (*TIMERPROC)(HWND, unsigned int, ULONG_PTR, DWORD);

typedef struct _RTL_CRITICAL_SECTION {
    void* DebugInfo;
    LONG LockCount;
    LONG RecursionCount;
    HANDLE OwningThread;
    HANDLE LockSemaphore;
    ULONG_PTR SpinCount;
} CRITICAL_SECTION, *LPCRITICAL_SECTION;

// CRT imports
__declspec(dllimport) int printf(const char*, ...);
__declspec(dllimport) void ExitProcess(unsigned int);

// KERNEL32 imports
__declspec(dllimport) LONG InterlockedIncrement(LONG volatile*);
__declspec(dllimport) LONG InterlockedDecrement(LONG volatile*);
__declspec(dllimport) LONG InterlockedExchange(LONG volatile*, LONG);
__declspec(dllimport) LONG InterlockedCompareExchange(LONG volatile*, LONG, LONG);
__declspec(dllimport) LONG InterlockedExchangeAdd(LONG volatile*, LONG);
__declspec(dllimport) LONG64 InterlockedIncrement64(LONG64 volatile*);
__declspec(dllimport) LONG64 InterlockedDecrement64(LONG64 volatile*);
__declspec(dllimport) LONG64 InterlockedExchange64(LONG64 volatile*, LONG64);
__declspec(dllimport) LONG64 InterlockedCompareExchange64(LONG64 volatile*, LONG64, LONG64);

__declspec(dllimport) void InitializeCriticalSection(LPCRITICAL_SECTION);
__declspec(dllimport) BOOL InitializeCriticalSectionAndSpinCount(LPCRITICAL_SECTION, DWORD);
__declspec(dllimport) void DeleteCriticalSection(LPCRITICAL_SECTION);
__declspec(dllimport) void EnterCriticalSection(LPCRITICAL_SECTION);
__declspec(dllimport) void LeaveCriticalSection(LPCRITICAL_SECTION);
__declspec(dllimport) BOOL TryEnterCriticalSection(LPCRITICAL_SECTION);

__declspec(dllimport) HMODULE LoadLibraryA(const char*);
__declspec(dllimport) BOOL FreeLibrary(HMODULE);
__declspec(dllimport) FARPROC GetProcAddress(HMODULE, const char*);

// USER32 imports
__declspec(dllimport) ULONG_PTR SetTimer(HWND, ULONG_PTR, unsigned int, TIMERPROC);
__declspec(dllimport) BOOL KillTimer(HWND, ULONG_PTR);

int main(void) {
    printf("[winatomic] === Starting Phase 13 Synchronization & Modules Tests ===\n");

    // -------------------------------------------------------------
    // Test 1: 32-bit Interlocked Atomic Operations
    // -------------------------------------------------------------
    LONG val32 = 100;
    LONG inc_res = InterlockedIncrement(&val32);
    if (inc_res != 101 || val32 != 101) {
        printf("[winatomic] FAIL: InterlockedIncrement returned %d, val32=%d\n", inc_res, val32);
        return 1;
    }
    LONG dec_res = InterlockedDecrement(&val32);
    if (dec_res != 100 || val32 != 100) {
        printf("[winatomic] FAIL: InterlockedDecrement returned %d, val32=%d\n", dec_res, val32);
        return 2;
    }
    LONG xchg_old = InterlockedExchange(&val32, 200);
    if (xchg_old != 100 || val32 != 200) {
        printf("[winatomic] FAIL: InterlockedExchange old=%d, val32=%d\n", xchg_old, val32);
        return 3;
    }
    LONG cmpx_res = InterlockedCompareExchange(&val32, 300, 200);
    if (cmpx_res != 200 || val32 != 300) {
        printf("[winatomic] FAIL: InterlockedCompareExchange matching returned %d, val32=%d\n", cmpx_res, val32);
        return 4;
    }
    LONG cmpx_fail = InterlockedCompareExchange(&val32, 999, 123);
    if (cmpx_fail != 300 || val32 != 300) {
        printf("[winatomic] FAIL: InterlockedCompareExchange mismatch returned %d, val32=%d\n", cmpx_fail, val32);
        return 5;
    }
    LONG add_old = InterlockedExchangeAdd(&val32, 50);
    if (add_old != 300 || val32 != 350) {
        printf("[winatomic] FAIL: InterlockedExchangeAdd returned %d, val32=%d\n", add_old, val32);
        return 6;
    }
    printf("[winatomic] Test 1: 32-bit Interlocked hardware atomics PASS\n");

    // -------------------------------------------------------------
    // Test 2: 64-bit Interlocked Atomic Operations
    // -------------------------------------------------------------
    LONG64 val64 = 0x100000000LL;
    LONG64 inc64 = InterlockedIncrement64(&val64);
    if (inc64 != 0x100000001LL || val64 != 0x100000001LL) {
        printf("[winatomic] FAIL: InterlockedIncrement64 returned %lld\n", inc64);
        return 7;
    }
    LONG64 dec64 = InterlockedDecrement64(&val64);
    if (dec64 != 0x100000000LL || val64 != 0x100000000LL) {
        printf("[winatomic] FAIL: InterlockedDecrement64 returned %lld\n", dec64);
        return 8;
    }
    LONG64 xchg64 = InterlockedExchange64(&val64, 0x200000000LL);
    if (xchg64 != 0x100000000LL || val64 != 0x200000000LL) {
        printf("[winatomic] FAIL: InterlockedExchange64 returned %lld\n", xchg64);
        return 9;
    }
    LONG64 cmpx64 = InterlockedCompareExchange64(&val64, 0x300000000LL, 0x200000000LL);
    if (cmpx64 != 0x200000000LL || val64 != 0x300000000LL) {
        printf("[winatomic] FAIL: InterlockedCompareExchange64 returned %lld\n", cmpx64);
        return 10;
    }
    printf("[winatomic] Test 2: 64-bit Interlocked hardware atomics PASS\n");

    // -------------------------------------------------------------
    // Test 3: Critical Section Lifecycle and Recursive Reentrancy
    // -------------------------------------------------------------
    CRITICAL_SECTION cs;
    InitializeCriticalSection(&cs);
    if (cs.LockCount != -1 || cs.RecursionCount != 0) {
        printf("[winatomic] FAIL: CriticalSection init lock=%d, rec=%d\n", cs.LockCount, cs.RecursionCount);
        return 11;
    }
    EnterCriticalSection(&cs);
    if (cs.RecursionCount != 1) {
        printf("[winatomic] FAIL: EnterCriticalSection rec=%d (expected 1)\n", cs.RecursionCount);
        return 12;
    }
    // Nested recursive entry
    EnterCriticalSection(&cs);
    if (cs.RecursionCount != 2) {
        printf("[winatomic] FAIL: Recursive EnterCriticalSection rec=%d (expected 2)\n", cs.RecursionCount);
        return 13;
    }
    LeaveCriticalSection(&cs);
    if (cs.RecursionCount != 1) {
        printf("[winatomic] FAIL: First LeaveCriticalSection rec=%d (expected 1)\n", cs.RecursionCount);
        return 14;
    }
    LeaveCriticalSection(&cs);
    if (cs.RecursionCount != 0 || cs.LockCount != -1) {
        printf("[winatomic] FAIL: Final LeaveCriticalSection rec=%d, lock=%d\n", cs.RecursionCount, cs.LockCount);
        return 15;
    }
    DeleteCriticalSection(&cs);
    printf("[winatomic] Test 3: CriticalSection reentrant locking PASS\n");

    // -------------------------------------------------------------
    // Test 4: TryEnterCriticalSection & Spin Count
    // -------------------------------------------------------------
    CRITICAL_SECTION cs_spin;
    if (!InitializeCriticalSectionAndSpinCount(&cs_spin, 4000)) {
        printf("[winatomic] FAIL: InitializeCriticalSectionAndSpinCount returned FALSE\n");
        return 16;
    }
    if (cs_spin.SpinCount != 4000) {
        printf("[winatomic] FAIL: SpinCount = %llu, expected 4000\n", (unsigned long long)cs_spin.SpinCount);
        return 17;
    }
    if (!TryEnterCriticalSection(&cs_spin)) {
        printf("[winatomic] FAIL: TryEnterCriticalSection returned FALSE on free lock\n");
        return 18;
    }
    if (cs_spin.RecursionCount != 1) {
        printf("[winatomic] FAIL: TryEnterCriticalSection rec=%d (expected 1)\n", cs_spin.RecursionCount);
        return 19;
    }
    LeaveCriticalSection(&cs_spin);
    DeleteCriticalSection(&cs_spin);
    printf("[winatomic] Test 4: TryEnterCriticalSection and spin count PASS\n");

    // -------------------------------------------------------------
    // Test 5: Dynamic Library Loading & Symbol Resolution
    // -------------------------------------------------------------
    HMODULE hK32 = LoadLibraryA("kernel32.dll");
    if (!hK32) {
        printf("[winatomic] FAIL: LoadLibraryA('kernel32.dll') returned NULL\n");
        return 20;
    }
    FARPROC pGetTick = GetProcAddress(hK32, "GetTickCount");
    if (!pGetTick) {
        printf("[winatomic] FAIL: GetProcAddress('GetTickCount') returned NULL\n");
        return 21;
    }
    DWORD (*fnGetTick)(void) = (DWORD (*)(void))pGetTick;
    DWORD tick1 = fnGetTick();
    DWORD tick2 = fnGetTick();
    if (tick2 < tick1) {
        printf("[winatomic] FAIL: GetTickCount monotonic check failed: %u -> %u\n", tick1, tick2);
        return 22;
    }

    FARPROC pWriteConsole = GetProcAddress(hK32, "WriteConsoleA");
    if (!pWriteConsole) {
        printf("[winatomic] FAIL: GetProcAddress('WriteConsoleA') returned NULL\n");
        return 23;
    }
    if (!FreeLibrary(hK32)) {
        printf("[winatomic] FAIL: FreeLibrary returned FALSE\n");
        return 24;
    }
    printf("[winatomic] Test 5: LoadLibraryA, GetProcAddress & FreeLibrary PASS\n");

    // -------------------------------------------------------------
    // Test 6: Win32 Timer Management (SetTimer & KillTimer)
    // -------------------------------------------------------------
    ULONG_PTR t1 = SetTimer(0, 0, 100, 0);
    if (!t1) {
        printf("[winatomic] FAIL: SetTimer(0, 0, 100, 0) returned 0\n");
        return 25;
    }
    ULONG_PTR t2 = SetTimer(0, 42, 250, 0);
    if (t2 != 42) {
        printf("[winatomic] FAIL: SetTimer with ID 42 returned %llu\n", (unsigned long long)t2);
        return 26;
    }
    if (!KillTimer(0, t1)) {
        printf("[winatomic] FAIL: KillTimer(t1) returned FALSE\n");
        return 27;
    }
    if (!KillTimer(0, 42)) {
        printf("[winatomic] FAIL: KillTimer(42) returned FALSE\n");
        return 28;
    }
    if (KillTimer(0, 9999)) {
        printf("[winatomic] FAIL: KillTimer(9999) returned TRUE for nonexistent timer\n");
        return 29;
    }
    printf("[winatomic] Test 6: SetTimer & KillTimer automation PASS\n");

    printf("[winatomic] ALL 6 TESTS COMPLETED SUCCESSFULLY! 100%% GREEN.\n");
    return 0;
}

void mainCRTStartup(void) {
    ExitProcess((unsigned)main());
}
