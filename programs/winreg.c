// programs/winreg.c - Guest Windows PE test for Phase 4 Registry Hive, System Telemetry, and Synchronization

typedef unsigned short wchar16;
typedef unsigned int DWORD;
typedef unsigned short WORD;
typedef unsigned long long ULONG_PTR;
typedef unsigned long long DWORDLONG;

#define HKEY_LOCAL_MACHINE ((void*)(unsigned long long)0x80000002ULL)
#define HKEY_CURRENT_USER  ((void*)(unsigned long long)0x80000001ULL)
#define KEY_READ           0x20019
#define KEY_ALL_ACCESS     0xF003F
#define REG_SZ             1
#define REG_DWORD          4
#define WAIT_OBJECT_0      0
#define WAIT_TIMEOUT       258

typedef struct _SYSTEM_INFO {
    union {
        DWORD dwOemId;
        struct {
            WORD wProcessorArchitecture;
            WORD wReserved;
        } s;
    } u;
    DWORD dwPageSize;
    void* lpMinimumApplicationAddress;
    void* lpMaximumApplicationAddress;
    ULONG_PTR dwActiveProcessorMask;
    DWORD dwNumberOfProcessors;
    DWORD dwProcessorType;
    DWORD dwAllocationGranularity;
    WORD wProcessorLevel;
    WORD wProcessorRevision;
} SYSTEM_INFO;

typedef struct _MEMORYSTATUSEX {
    DWORD dwLength;
    DWORD dwMemoryLoad;
    DWORDLONG ullTotalPhys;
    DWORDLONG ullAvailPhys;
    DWORDLONG ullTotalPageFile;
    DWORDLONG ullAvailPageFile;
    DWORDLONG ullTotalVirtual;
    DWORDLONG ullAvailVirtual;
    DWORDLONG ullAvailExtendedVirtual;
} MEMORYSTATUSEX;

typedef struct _OSVERSIONINFOEXW {
    DWORD dwOSVersionInfoSize;
    DWORD dwMajorVersion;
    DWORD dwMinorVersion;
    DWORD dwBuildNumber;
    DWORD dwPlatformId;
    wchar16 szCSDVersion[128];
    WORD wServicePackMajor;
    WORD wServicePackMinor;
    WORD wSuiteMask;
    unsigned char wProductType;
    unsigned char wReserved;
} OSVERSIONINFOEXW;

typedef struct _SYSTEMTIME {
    WORD wYear;
    WORD wMonth;
    WORD wDayOfWeek;
    WORD wDay;
    WORD wHour;
    WORD wMinute;
    WORD wSecond;
    WORD wMilliseconds;
} SYSTEMTIME;

// CRT
__declspec(dllimport) int printf(const char*, ...);
__declspec(dllimport) int strcmp(const char*, const char*);
__declspec(dllimport) void ExitProcess(unsigned int);

// ADVAPI32
__declspec(dllimport) long RegOpenKeyExA(void* hKey, const char* lpSubKey, DWORD ulOptions, DWORD samDesired, void** phkResult);
__declspec(dllimport) long RegCreateKeyExA(void* hKey, const char* lpSubKey, DWORD Reserved, char* lpClass, DWORD dwOptions, DWORD samDesired, void* lpSecurityAttributes, void** phkResult, DWORD* lpdwDisposition);
__declspec(dllimport) long RegQueryValueExA(void* hKey, const char* lpValueName, DWORD* lpReserved, DWORD* lpType, void* lpData, DWORD* lpcbData);
__declspec(dllimport) long RegSetValueExA(void* hKey, const char* lpValueName, DWORD Reserved, DWORD dwType, const void* lpData, DWORD cbData);
__declspec(dllimport) long RegCloseKey(void* hKey);
__declspec(dllimport) long RegQueryInfoKeyA(void* hKey, char* lpClass, DWORD* lpcchClass, DWORD* lpReserved, DWORD* lpcSubKeys, DWORD* lpcbMaxSubKeyLen, DWORD* lpcbMaxClassLen, DWORD* lpcValues, DWORD* lpcbMaxValueNameLen, DWORD* lpcbMaxValueLen, DWORD* lpcbSecurityDescriptor, void* lpftLastWriteTime);
__declspec(dllimport) long RegEnumValueA(void* hKey, DWORD dwIndex, char* lpValueName, DWORD* lpcchValueName, DWORD* lpReserved, DWORD* lpType, void* lpData, DWORD* lpcbData);
__declspec(dllimport) long RegDeleteValueA(void* hKey, const char* lpValueName);

// KERNEL32
__declspec(dllimport) void GetSystemInfo(SYSTEM_INFO* lpSystemInfo);
__declspec(dllimport) int GlobalMemoryStatusEx(MEMORYSTATUSEX* lpBuffer);
__declspec(dllimport) int GetVersionExW(OSVERSIONINFOEXW* lpVersionInformation);
__declspec(dllimport) void GetLocalTime(SYSTEMTIME* lpSystemTime);
__declspec(dllimport) void* CreateEventA(void* lpEventAttributes, int bManualReset, int bInitialState, const char* lpName);
__declspec(dllimport) int SetEvent(void* hEvent);
__declspec(dllimport) int ResetEvent(void* hEvent);
__declspec(dllimport) DWORD WaitForSingleObject(void* hHandle, DWORD dwMilliseconds);
__declspec(dllimport) int CloseHandle(void* hObject);

static void check(int condition, const char* msg) {
    if (!condition) {
        printf("[FAIL] %s\n", msg);
        ExitProcess(1);
    }
}

int main(void) {
    printf("[winreg] Starting Phase 4 Subsystem verification...\n");

    // 1. Registry HKLM Pre-seed Check
    void* hKey = 0;
    long rc = RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", 0, KEY_READ, &hKey);
    check(rc == 0 && hKey != 0, "RegOpenKeyExA HKLM CurrentVersion failed");

    char prodName[128];
    DWORD valType = 0;
    DWORD valSize = sizeof(prodName);
    rc = RegQueryValueExA(hKey, "ProductName", 0, &valType, prodName, &valSize);
    check(rc == 0 && valType == REG_SZ, "Query ProductName failed");
    printf("[winreg] HKLM ProductName: \"%s\"\n", prodName);

    char buildNum[32];
    valSize = sizeof(buildNum);
    rc = RegQueryValueExA(hKey, "CurrentBuild", 0, &valType, buildNum, &valSize);
    check(rc == 0 && strcmp(buildNum, "19045") == 0, "Query CurrentBuild expected 19045");
    printf("[winreg] HKLM CurrentBuild: %s\n", buildNum);
    RegCloseKey(hKey);

    // 2. Registry HKCU Amni Base 17 Identity Check
    rc = RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\Amni", 0, KEY_READ, &hKey);
    check(rc == 0 && hKey != 0, "RegOpenKeyExA HKCU Amni failed");

    DWORD baseVal = 0;
    valSize = sizeof(baseVal);
    rc = RegQueryValueExA(hKey, "Base", 0, &valType, &baseVal, &valSize);
    check(rc == 0 && valType == REG_DWORD && baseVal == 17, "HKCU Base expected 17");

    DWORD primeVal = 0;
    valSize = sizeof(primeVal);
    rc = RegQueryValueExA(hKey, "Prime", 0, &valType, &primeVal, &valSize);
    check(rc == 0 && valType == REG_DWORD && primeVal == 337, "HKCU Prime expected 337");

    char identity[64];
    valSize = sizeof(identity);
    rc = RegQueryValueExA(hKey, "Identity", 0, &valType, identity, &valSize);
    check(rc == 0 && strcmp(identity, "Septidecimal") == 0, "HKCU Identity expected Septidecimal");
    printf("[winreg] HKCU Amni Base=%u Prime=%u Identity=%s\n", baseVal, primeVal, identity);
    RegCloseKey(hKey);

    // 3. Registry Write & Read Roundtrip Check
    DWORD disp = 0;
    rc = RegCreateKeyExA(HKEY_CURRENT_USER, "Software\\Amni\\TestSuite", 0, 0, 0, KEY_ALL_ACCESS, 0, &hKey, &disp);
    check(rc == 0 && hKey != 0, "RegCreateKeyExA TestSuite failed");

    DWORD setDword = 0x1117;
    rc = RegSetValueExA(hKey, "TestDword", 0, REG_DWORD, &setDword, sizeof(setDword));
    check(rc == 0, "RegSetValueExA TestDword failed");

    const char* setString = "OmniKernel-17";
    rc = RegSetValueExA(hKey, "TestString", 0, REG_SZ, setString, 14);
    check(rc == 0, "RegSetValueExA TestString failed");
    RegCloseKey(hKey);

    // Reopen and assert persistence
    rc = RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\Amni\\TestSuite", 0, KEY_READ, &hKey);
    check(rc == 0 && hKey != 0, "Reopen TestSuite failed");

    DWORD readDword = 0;
    valSize = sizeof(readDword);
    rc = RegQueryValueExA(hKey, "TestDword", 0, &valType, &readDword, &valSize);
    check(rc == 0 && readDword == 0x1117, "Query TestDword roundtrip mismatch");

    char readString[32];
    valSize = sizeof(readString);
    rc = RegQueryValueExA(hKey, "TestString", 0, &valType, readString, &valSize);
    check(rc == 0 && strcmp(readString, "OmniKernel-17") == 0, "Query TestString roundtrip mismatch");

    DWORD numVals = 0;
    rc = RegQueryInfoKeyA(hKey, 0, 0, 0, 0, 0, 0, &numVals, 0, 0, 0, 0);
    check(rc == 0 && numVals >= 2, "RegQueryInfoKeyA numVals expected >= 2");
    printf("[winreg] Registry Roundtrip: Dword=0x%x String=\"%s\" (Total Values: %u)\n", readDword, readString, numVals);
    RegCloseKey(hKey);

    // 4. System & Memory Telemetry
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    check(si.dwPageSize == 4096, "GetSystemInfo dwPageSize != 4096");
    check(si.dwAllocationGranularity == 65536, "GetSystemInfo dwAllocationGranularity != 65536");
    check(si.u.s.wProcessorArchitecture == 9, "GetSystemInfo wProcessorArchitecture != 9 (AMD64)");
    printf("[winreg] SystemInfo: PageSize=%u AllocGran=%u Arch=%u\n", si.dwPageSize, si.dwAllocationGranularity, si.u.s.wProcessorArchitecture);

    MEMORYSTATUSEX ms;
    ms.dwLength = sizeof(ms);
    int ok = GlobalMemoryStatusEx(&ms);
    check(ok != 0, "GlobalMemoryStatusEx failed");
    check(ms.dwMemoryLoad == 17, "GlobalMemoryStatusEx dwMemoryLoad != 17");
    printf("[winreg] MemoryStatus: Load=%u%% TotalPhys=%llu MB\n", ms.dwMemoryLoad, ms.ullTotalPhys / (1024 * 1024));

    OSVERSIONINFOEXW vi;
    vi.dwOSVersionInfoSize = sizeof(vi);
    ok = GetVersionExW(&vi);
    check(ok != 0, "GetVersionExW failed");
    check(vi.dwMajorVersion == 10 && vi.dwMinorVersion == 0 && vi.dwBuildNumber == 19045, "GetVersionExW version mismatch");
    printf("[winreg] OSVersion: %u.%u.%u\n", vi.dwMajorVersion, vi.dwMinorVersion, vi.dwBuildNumber);

    SYSTEMTIME st;
    GetLocalTime(&st);
    check(st.wHour == 17 && st.wMinute == 17 && st.wSecond == 17 && st.wMilliseconds == 337, "GetLocalTime mismatch");
    printf("[winreg] SystemTime: %04u-%02u-%02u %02u:%02u:%02u.%03u\n", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);

    // 5. Synchronization Primitives
    void* ev = CreateEventA(0, 0, 0, "TestSyncEvent");
    check(ev != 0, "CreateEventA failed");

    DWORD waitRes = WaitForSingleObject(ev, 0);
    check(waitRes == WAIT_TIMEOUT, "Initial WaitForSingleObject should timeout");

    SetEvent(ev);
    waitRes = WaitForSingleObject(ev, 0);
    check(waitRes == WAIT_OBJECT_0, "WaitForSingleObject after SetEvent should succeed");

    ResetEvent(ev);
    waitRes = WaitForSingleObject(ev, 0);
    check(waitRes == WAIT_TIMEOUT, "WaitForSingleObject after ResetEvent should timeout");
    CloseHandle(ev);
    printf("[winreg] Synchronization: Event Set/Reset/Wait verified!\n");

    printf("[winreg] All 5 Phase 4 Subsystems PASSED!\n");
    ExitProcess(0);
}

void mainCRTStartup(void) {
    ExitProcess((unsigned)main());
}
