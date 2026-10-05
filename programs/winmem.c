// programs/winmem.c - Guest Windows PE test for Phase 11: VirtualQuery, VirtualProtect & Process Environment

typedef unsigned int DWORD;
typedef unsigned short WORD;
typedef unsigned char BYTE;
typedef unsigned long long ULONG_PTR;
typedef unsigned long long SIZE_T;
typedef long long LONG_PTR;
typedef int BOOL;

#define MEM_COMMIT   0x1000
#define MEM_RESERVE  0x2000
#define MEM_DECOMMIT 0x4000
#define MEM_RELEASE  0x8000
#define MEM_FREE     0x10000
#define MEM_PRIVATE  0x20000

#define PAGE_NOACCESS  0x01
#define PAGE_READONLY  0x02
#define PAGE_READWRITE 0x04

#define STARTF_USESTDHANDLES 0x00000100

typedef struct _MEMORY_BASIC_INFORMATION {
    void*     BaseAddress;
    void*     AllocationBase;
    DWORD     AllocationProtect;
    DWORD     __alignment1;
    SIZE_T    RegionSize;
    DWORD     State;
    DWORD     Protect;
    DWORD     Type;
    DWORD     __alignment2;
} MEMORY_BASIC_INFORMATION, *PMEMORY_BASIC_INFORMATION;

typedef struct _STARTUPINFOA {
    DWORD   cb;
    DWORD   _pad1;
    char*   lpReserved;
    char*   lpDesktop;
    char*   lpTitle;
    DWORD   dwX;
    DWORD   dwY;
    DWORD   dwXSize;
    DWORD   dwYSize;
    DWORD   dwXCountChars;
    DWORD   dwYCountChars;
    DWORD   dwFillAttribute;
    DWORD   dwFlags;
    WORD    wShowWindow;
    WORD    cbReserved2;
    DWORD   _pad2;
    BYTE*   lpReserved2;
    void*   hStdInput;
    void*   hStdOutput;
    void*   hStdError;
} STARTUPINFOA, *LPSTARTUPINFOA;

// CRT imports
__declspec(dllimport) int printf(const char*, ...);
__declspec(dllimport) int strcmp(const char*, const char*);
__declspec(dllimport) void ExitProcess(unsigned int);

// KERNEL32 imports
__declspec(dllimport) void* VirtualAlloc(void*, SIZE_T, DWORD, DWORD);
__declspec(dllimport) BOOL  VirtualFree(void*, SIZE_T, DWORD);
__declspec(dllimport) SIZE_T VirtualQuery(const void*, PMEMORY_BASIC_INFORMATION, SIZE_T);
__declspec(dllimport) BOOL  VirtualProtect(void*, SIZE_T, DWORD, DWORD*);
__declspec(dllimport) void  GetStartupInfoA(LPSTARTUPINFOA);
__declspec(dllimport) DWORD ExpandEnvironmentStringsA(const char*, char*, DWORD);

int main(void) {
    printf("[winmem] === Starting Phase 11 Win32 Memory & Environment Tests ===\n");

    // -------------------------------------------------------------
    // Test 1: VirtualAlloc + VirtualQuery
    // -------------------------------------------------------------
    SIZE_T alloc_size = 0x10000; // 64 KB
    void* pMem = VirtualAlloc(0, alloc_size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!pMem) {
        printf("[winmem] FAIL: VirtualAlloc returned NULL\n");
        return 1;
    }
    printf("[winmem] VirtualAlloc succeeded at address %p (size=0x%llX)\n", pMem, (unsigned long long)alloc_size);

    MEMORY_BASIC_INFORMATION mbi;
    SIZE_T qRet = VirtualQuery(pMem, &mbi, sizeof(mbi));
    if (qRet < sizeof(mbi)) {
        printf("[winmem] FAIL: VirtualQuery returned %llu, expected %llu\n", (unsigned long long)qRet, (unsigned long long)sizeof(mbi));
        return 2;
    }
    if (mbi.BaseAddress != pMem) {
        printf("[winmem] FAIL: mbi.BaseAddress (%p) != pMem (%p)\n", mbi.BaseAddress, pMem);
        return 3;
    }
    if (mbi.AllocationProtect != PAGE_READWRITE) {
        printf("[winmem] FAIL: mbi.AllocationProtect (0x%X) != PAGE_READWRITE (0x%X)\n", mbi.AllocationProtect, PAGE_READWRITE);
        return 4;
    }
    if (mbi.RegionSize != alloc_size) {
        printf("[winmem] FAIL: mbi.RegionSize (0x%llX) != alloc_size (0x%llX)\n", (unsigned long long)mbi.RegionSize, (unsigned long long)alloc_size);
        return 5;
    }
    if (mbi.State != MEM_COMMIT) {
        printf("[winmem] FAIL: mbi.State (0x%X) != MEM_COMMIT (0x%X)\n", mbi.State, MEM_COMMIT);
        return 6;
    }
    if (mbi.Protect != PAGE_READWRITE) {
        printf("[winmem] FAIL: mbi.Protect (0x%X) != PAGE_READWRITE (0x%X)\n", mbi.Protect, PAGE_READWRITE);
        return 7;
    }
    if (mbi.Type != MEM_PRIVATE) {
        printf("[winmem] FAIL: mbi.Type (0x%X) != MEM_PRIVATE (0x%X)\n", mbi.Type, MEM_PRIVATE);
        return 8;
    }

    // Verify memory writeability
    ((unsigned char*)pMem)[0] = 0xAA;
    ((unsigned char*)pMem)[4095] = 0xBB;
    if (((unsigned char*)pMem)[0] != 0xAA || ((unsigned char*)pMem)[4095] != 0xBB) {
        printf("[winmem] FAIL: memory write verification failed\n");
        return 9;
    }
    printf("[winmem] Test 1: VirtualAlloc + VirtualQuery layout verified PASS\n");

    // -------------------------------------------------------------
    // Test 2: VirtualProtect Transition to PAGE_READONLY
    // -------------------------------------------------------------
    DWORD dwOldProtect = 0;
    if (!VirtualProtect(pMem, 0x1000, PAGE_READONLY, &dwOldProtect)) {
        printf("[winmem] FAIL: VirtualProtect PAGE_READONLY failed\n");
        return 10;
    }
    if (dwOldProtect != PAGE_READWRITE) {
        printf("[winmem] FAIL: dwOldProtect (0x%X) != PAGE_READWRITE (0x%X)\n", dwOldProtect, PAGE_READWRITE);
        return 11;
    }
    qRet = VirtualQuery(pMem, &mbi, sizeof(mbi));
    if (qRet < sizeof(mbi) || mbi.Protect != PAGE_READONLY) {
        printf("[winmem] FAIL: VirtualQuery after Protect returned protect 0x%X, expected 0x%X\n", mbi.Protect, PAGE_READONLY);
        return 12;
    }
    printf("[winmem] Test 2: VirtualProtect -> PAGE_READONLY transition verified PASS\n");

    // -------------------------------------------------------------
    // Test 3: VirtualProtect Restoration to PAGE_READWRITE
    // -------------------------------------------------------------
    dwOldProtect = 0;
    if (!VirtualProtect(pMem, 0x1000, PAGE_READWRITE, &dwOldProtect)) {
        printf("[winmem] FAIL: VirtualProtect restoration failed\n");
        return 13;
    }
    if (dwOldProtect != PAGE_READONLY) {
        printf("[winmem] FAIL: dwOldProtect (0x%X) != PAGE_READONLY (0x%X)\n", dwOldProtect, PAGE_READONLY);
        return 14;
    }
    ((unsigned char*)pMem)[0] = 0x55;
    if (((unsigned char*)pMem)[0] != 0x55) {
        printf("[winmem] FAIL: memory write after restore failed\n");
        return 15;
    }
    printf("[winmem] Test 3: VirtualProtect -> PAGE_READWRITE restored and verified PASS\n");

    // -------------------------------------------------------------
    // Test 4: GetStartupInfoA
    // -------------------------------------------------------------
    STARTUPINFOA si;
    for (unsigned int i = 0; i < sizeof(si); i++) ((char*)&si)[i] = (char)0xCC;
    GetStartupInfoA(&si);
    if (si.cb != sizeof(STARTUPINFOA)) {
        printf("[winmem] FAIL: si.cb (%u) != sizeof(STARTUPINFOA) (%u)\n", si.cb, (unsigned int)sizeof(STARTUPINFOA));
        return 16;
    }
    if (!(si.dwFlags & STARTF_USESTDHANDLES)) {
        printf("[winmem] FAIL: si.dwFlags (0x%X) missing STARTF_USESTDHANDLES\n", si.dwFlags);
        return 17;
    }
    if (!si.hStdOutput || si.hStdOutput == (void*)(LONG_PTR)-1) {
        printf("[winmem] FAIL: invalid si.hStdOutput (%p)\n", si.hStdOutput);
        return 18;
    }
    printf("[winmem] Test 4: GetStartupInfoA cb=%u flags=0x%X hStdOut=%p PASS\n", si.cb, si.dwFlags, si.hStdOutput);

    // -------------------------------------------------------------
    // Test 5: ExpandEnvironmentStringsA
    // -------------------------------------------------------------
    char envBuf[256];
    DWORD expLen = ExpandEnvironmentStringsA("%SystemRoot%\\System32", envBuf, sizeof(envBuf));
    if (strcmp(envBuf, "C:\\Windows\\System32") != 0) {
        printf("[winmem] FAIL: ExpandEnvironmentStringsA %%SystemRoot%% got '%s'\n", envBuf);
        return 19;
    }
    if (expLen != 20) {
        printf("[winmem] FAIL: ExpandEnvironmentStringsA returned len %u, expected 20\n", expLen);
        return 20;
    }

    ExpandEnvironmentStringsA("%TEMP%", envBuf, sizeof(envBuf));
    if (strcmp(envBuf, "C:\\Windows\\Temp") != 0) {
        printf("[winmem] FAIL: ExpandEnvironmentStringsA %%TEMP%% got '%s'\n", envBuf);
        return 21;
    }

    ExpandEnvironmentStringsA("%USERPROFILE%\\Documents", envBuf, sizeof(envBuf));
    if (strcmp(envBuf, "C:\\Users\\user\\Documents") != 0) {
        printf("[winmem] FAIL: ExpandEnvironmentStringsA %%USERPROFILE%% got '%s'\n", envBuf);
        return 22;
    }

    DWORD probeLen = ExpandEnvironmentStringsA("%SystemDrive%", 0, 0);
    if (probeLen != 3) { // "C:" + null = 3
        printf("[winmem] FAIL: ExpandEnvironmentStringsA probe returned %u, expected 3\n", probeLen);
        return 23;
    }
    printf("[winmem] Test 5: ExpandEnvironmentStringsA expansions verified PASS\n");

    // -------------------------------------------------------------
    // Test 6: VirtualFree + VirtualQuery
    // -------------------------------------------------------------
    if (!VirtualFree(pMem, 0, MEM_RELEASE)) {
        printf("[winmem] FAIL: VirtualFree MEM_RELEASE failed\n");
        return 24;
    }
    qRet = VirtualQuery(pMem, &mbi, sizeof(mbi));
    if (qRet < sizeof(mbi)) {
        printf("[winmem] FAIL: VirtualQuery after free returned %llu\n", (unsigned long long)qRet);
        return 25;
    }
    if (mbi.State != MEM_FREE) {
        printf("[winmem] FAIL: mbi.State after free (0x%X) != MEM_FREE (0x%X)\n", mbi.State, MEM_FREE);
        return 26;
    }
    if (mbi.Protect != PAGE_NOACCESS) {
        printf("[winmem] FAIL: mbi.Protect after free (0x%X) != PAGE_NOACCESS (0x%X)\n", mbi.Protect, PAGE_NOACCESS);
        return 27;
    }
    printf("[winmem] Test 6: VirtualFree and MEM_FREE state verified PASS\n");

    printf("[winmem] ALL 6 TESTS COMPLETED SUCCESSFULLY! 100%% GREEN.\n");
    return 0;
}

void mainCRTStartup(void) {
    ExitProcess((unsigned)main());
}
