// programs/winmore.c - Guest Windows PE test for Phase 5 WinRT Strings, ETW, COM/UUID, SRW Locks, and Path APIs

typedef unsigned short wchar16;
typedef unsigned int DWORD;
typedef unsigned short WORD;
typedef unsigned char BYTE;
typedef unsigned long long ULONG_PTR;
typedef unsigned long long ULONGLONG;

typedef struct _GUID {
    DWORD Data1;
    WORD  Data2;
    WORD  Data3;
    BYTE  Data4[8];
} GUID;

// CRT
__declspec(dllimport) int printf(const char*, ...);
__declspec(dllimport) int strcmp(const char*, const char*);
__declspec(dllimport) void ExitProcess(unsigned int);

// KERNEL32
__declspec(dllimport) void InitializeSRWLock(void* SRWLock);
__declspec(dllimport) void AcquireSRWLockExclusive(void* SRWLock);
__declspec(dllimport) void ReleaseSRWLockExclusive(void* SRWLock);
__declspec(dllimport) void AcquireSRWLockShared(void* SRWLock);
__declspec(dllimport) void ReleaseSRWLockShared(void* SRWLock);
__declspec(dllimport) unsigned char TryAcquireSRWLockExclusive(void* SRWLock);
__declspec(dllimport) unsigned char TryAcquireSRWLockShared(void* SRWLock);
__declspec(dllimport) void InitializeConditionVariable(void* cv);
__declspec(dllimport) void WakeConditionVariable(void* cv);
__declspec(dllimport) void WakeAllConditionVariable(void* cv);
__declspec(dllimport) int lstrcmpiW(const wchar16* s1, const wchar16* s2);
__declspec(dllimport) int lstrcmpW(const wchar16* s1, const wchar16* s2);
__declspec(dllimport) int lstrlenW(const wchar16* s);
__declspec(dllimport) wchar16* lstrcpyW(wchar16* dst, const wchar16* src);
__declspec(dllimport) wchar16* lstrcatW(wchar16* dst, const wchar16* src);
__declspec(dllimport) int CompareStringOrdinal(const wchar16* s1, int c1, const wchar16* s2, int c2, int bIgnoreCase);
__declspec(dllimport) int IsProcessorFeaturePresent(DWORD ProcessorFeature);

// ADVAPI32
__declspec(dllimport) long EventRegister(const void* ProviderId, void* EnableCallback, void* CallbackContext, unsigned long long* RegHandle);
__declspec(dllimport) long EventUnregister(unsigned long long RegHandle);
__declspec(dllimport) long EventWrite(unsigned long long RegHandle, const void* EventDescriptor, DWORD UserDataCount, void* UserData);

// OLE32
__declspec(dllimport) long CoCreateGuid(GUID* pguid);
__declspec(dllimport) long CoInitializeEx(void* pvReserved, DWORD dwCoInit);
__declspec(dllimport) void CoUninitialize(void);

// SHLWAPI
__declspec(dllimport) int PathFileExistsA(const char* pszPath);
__declspec(dllimport) const char* PathFindExtensionA(const char* pszPath);
__declspec(dllimport) const char* PathFindFileNameA(const char* pszPath);
__declspec(dllimport) int PathIsRelativeA(const char* pszPath);
__declspec(dllimport) char* PathCombineA(char* pszDest, const char* pszDir, const char* pszFile);

// WINRT (combase)
__declspec(dllimport) long WindowsCreateString(const wchar16* sourceString, DWORD length, void** string);
__declspec(dllimport) long WindowsDeleteString(void* string);
__declspec(dllimport) const wchar16* WindowsGetStringRawBuffer(void* string, DWORD* length);
__declspec(dllimport) long WindowsDuplicateString(void* string, void** newString);
__declspec(dllimport) DWORD WindowsGetStringLen(void* string);
__declspec(dllimport) int WindowsIsStringEmpty(void* string);

static void check(int condition, const char* msg) {
    if (!condition) {
        printf("[FAIL] %s\n", msg);
        ExitProcess(1);
    }
}

int main(void) {
    printf("[winmore] Starting Phase 5 Subsystem verification...\n");

    // 1. WinRT String Subsystem
    static const wchar16 kSample[] = { 'A','m','n','i','-','W','i','n','R','T','-','1','7', 0 };
    void* hstr = 0;
    long hr = WindowsCreateString(kSample, 13, &hstr);
    check(hr == 0 && hstr != 0, "WindowsCreateString failed");
    check(WindowsGetStringLen(hstr) == 13, "WindowsGetStringLen != 13");
    check(WindowsIsStringEmpty(hstr) == 0, "WindowsIsStringEmpty should be false");

    DWORD rawLen = 0;
    const wchar16* rawBuf = WindowsGetStringRawBuffer(hstr, &rawLen);
    check(rawLen == 13 && rawBuf != 0, "WindowsGetStringRawBuffer failed");
    check(rawBuf[0] == 'A' && rawBuf[5] == 'W' && rawBuf[12] == '7', "WinRT raw buffer content mismatch");

    void* hdup = 0;
    hr = WindowsDuplicateString(hstr, &hdup);
    check(hr == 0 && hdup != 0, "WindowsDuplicateString failed");
    check(WindowsGetStringLen(hdup) == 13, "Duplicate string len mismatch");

    WindowsDeleteString(hstr);
    WindowsDeleteString(hdup);
    printf("[winmore] WinRT HSTRING lifecycle: Create/Buffer/Duplicate/Delete PASSED!\n");

    // 2. COM & RFC 4122 GUID Generation with Base 17 Stamp
    GUID guid;
    hr = CoCreateGuid(&guid);
    check(hr == 0, "CoCreateGuid failed");
    check(guid.Data1 == 0x00000017u, "CoCreateGuid Data1 expected 0x17");
    check(guid.Data2 == 0x0151u, "CoCreateGuid Data2 expected 337");
    check((guid.Data3 & 0xF000) == 0x4000, "CoCreateGuid expected v4 UUID");
    check((guid.Data4[0] & 0xC0) == 0x80, "CoCreateGuid expected RFC 4122 variant");
    printf("[winmore] COM GUID: {%08x-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x} PASSED!\n",
           guid.Data1, guid.Data2, guid.Data3,
           guid.Data4[0], guid.Data4[1], guid.Data4[2], guid.Data4[3],
           guid.Data4[4], guid.Data4[5], guid.Data4[6], guid.Data4[7]);

    CoInitializeEx(0, 0);
    CoUninitialize();

    // 3. ETW (Event Tracing for Windows)
    unsigned long long regHandle = 0;
    long rc = EventRegister(0, 0, 0, &regHandle);
    check(rc == 0 && regHandle == 0x17000001ull, "EventRegister failed");
    rc = EventWrite(regHandle, 0, 0, 0);
    check(rc == 0, "EventWrite failed");
    rc = EventUnregister(regHandle);
    check(rc == 0, "EventUnregister failed");
    printf("[winmore] ETW Subsystem: Register=0x%llx/Write/Unregister PASSED!\n", regHandle);

    // 4. SRW Locks & Condition Variables
    void* srwLock = 0;
    InitializeSRWLock(&srwLock);
    AcquireSRWLockExclusive(&srwLock);
    check(TryAcquireSRWLockExclusive(&srwLock) == 0, "TryAcquireSRWLockExclusive should fail while locked");
    ReleaseSRWLockExclusive(&srwLock);
    check(TryAcquireSRWLockExclusive(&srwLock) != 0, "TryAcquireSRWLockExclusive should succeed when free");
    ReleaseSRWLockExclusive(&srwLock);

    AcquireSRWLockShared(&srwLock);
    check(TryAcquireSRWLockShared(&srwLock) != 0, "TryAcquireSRWLockShared should succeed for shared lock");
    ReleaseSRWLockShared(&srwLock);
    ReleaseSRWLockShared(&srwLock);

    void* cv = 0;
    InitializeConditionVariable(&cv);
    WakeConditionVariable(&cv);
    WakeAllConditionVariable(&cv);
    printf("[winmore] Synchronization: SRW Exclusive/Shared/TryAcquire & CV PASSED!\n");

    // 5. String & Path APIs
    static const wchar16 sUpper[] = { 'A','M','N','I', 0 };
    static const wchar16 sLower[] = { 'a','m','n','i', 0 };
    check(lstrcmpiW(sUpper, sLower) == 0, "lstrcmpiW case-insensitive match failed");
    check(lstrcmpW(sUpper, sLower) != 0, "lstrcmpW case-sensitive mismatch expected");
    check(CompareStringOrdinal(sUpper, -1, sLower, -1, 1) == 2, "CompareStringOrdinal expected 2 (CSTR_EQUAL)");

    const char* ext = PathFindExtensionA("program.exe");
    check(strcmp(ext, ".exe") == 0, "PathFindExtensionA mismatch");

    const char* fn = PathFindFileNameA("C:\\Amni\\SubDir\\kernel.bin");
    check(strcmp(fn, "kernel.bin") == 0, "PathFindFileNameA mismatch");

    check(PathIsRelativeA("docs\\file.txt") == 1, "PathIsRelativeA relative check failed");
    check(PathIsRelativeA("C:\\Windows") == 0, "PathIsRelativeA absolute check failed");

    char combined[260];
    PathCombineA(combined, "C:\\Amni", "core.dll");
    check(strcmp(combined, "C:\\Amni\\core.dll") == 0, "PathCombineA mismatch");
    check(PathFileExistsA(combined) == 1, "PathFileExistsA failed");
    printf("[winmore] String & Path APIs: lstrcmpiW/CompareOrdinal/PathFind/PathCombine PASSED!\n");

    // 6. Processor Features
    check(IsProcessorFeaturePresent(10) == 1, "SSE (feature 10) not reported present");
    check(IsProcessorFeaturePresent(12) == 1, "SSE2 (feature 12) not reported present");
    printf("[winmore] Processor Features: AMD64 SSE/SSE2 PASSED!\n");

    printf("[winmore] All Phase 5 Subsystems PASSED!\n");
    ExitProcess(0);
}

void mainCRTStartup(void) {
    ExitProcess((unsigned)main());
}
