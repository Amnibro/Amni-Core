// programs/winstorage.c - Guest Windows PE test for Phase 10 Directory Search, File Ops, VEH & Version Info

typedef unsigned int DWORD;
typedef unsigned short WORD;
typedef unsigned char BYTE;
typedef unsigned long long ULONG_PTR;
typedef unsigned long long ULONGLONG;
typedef long long LONG_PTR;
typedef int BOOL;

#define GENERIC_READ    0x80000000
#define GENERIC_WRITE   0x40000000
#define CREATE_NEW        1
#define CREATE_ALWAYS     2
#define OPEN_EXISTING     3
#define OPEN_ALWAYS       4
#define TRUNCATE_EXISTING 5

#define FILE_BEGIN   0
#define FILE_CURRENT 1
#define FILE_END     2

#define INVALID_HANDLE_VALUE ((void*)(LONG_PTR)-1)

#define FORMAT_MESSAGE_ALLOCATE_BUFFER 0x00000100
#define FORMAT_MESSAGE_FROM_SYSTEM     0x00001000

#define EXCEPTION_CONTINUE_EXECUTION  (-1)
#define EXCEPTION_CONTINUE_SEARCH     (0)

typedef struct {
    DWORD dwFileAttributes;
    DWORD ftCreationTime_dwLowDateTime;
    DWORD ftCreationTime_dwHighDateTime;
    DWORD ftLastAccessTime_dwLowDateTime;
    DWORD ftLastAccessTime_dwHighDateTime;
    DWORD ftLastWriteTime_dwLowDateTime;
    DWORD ftLastWriteTime_dwHighDateTime;
    DWORD nFileSizeHigh;
    DWORD nFileSizeLow;
    DWORD dwReserved0;
    DWORD dwReserved1;
    char  cFileName[260];
    char  cAlternateFileName[14];
} WIN32_FIND_DATAA;

typedef struct {
    DWORD dwSignature;
    DWORD dwStrucVersion;
    DWORD dwFileVersionMS;
    DWORD dwFileVersionLS;
    DWORD dwProductVersionMS;
    DWORD dwProductVersionLS;
    DWORD dwFileFlagsMask;
    DWORD dwFileFlags;
    DWORD dwFileOS;
    DWORD dwFileType;
    DWORD dwFileSubtype;
    DWORD dwFileDateMS;
    DWORD dwFileDateLS;
} VS_FIXEDFILEINFO;

typedef struct {
    DWORD ExceptionCode;
    DWORD ExceptionFlags;
    void* ExceptionRecord;
    void* ExceptionAddress;
    DWORD NumberParameters;
    ULONG_PTR ExceptionInformation[15];
} EXCEPTION_RECORD;

typedef struct {
    EXCEPTION_RECORD* ExceptionRecord;
    void* ContextRecord;
} EXCEPTION_POINTERS;

// CRT imports
__declspec(dllimport) int printf(const char*, ...);
__declspec(dllimport) int strcmp(const char*, const char*);
__declspec(dllimport) int strncmp(const char*, const char*, unsigned long long);
__declspec(dllimport) void* malloc(unsigned long long);
__declspec(dllimport) void free(void*);
__declspec(dllimport) void ExitProcess(unsigned int);

// KERNEL32 imports
__declspec(dllimport) void* CreateFileA(const char*, DWORD, DWORD, void*, DWORD, DWORD, void*);
__declspec(dllimport) BOOL ReadFile(void*, void*, DWORD, DWORD*, void*);
__declspec(dllimport) BOOL WriteFile(void*, const void*, DWORD, DWORD*, void*);
__declspec(dllimport) BOOL CloseHandle(void*);
__declspec(dllimport) DWORD GetLastError(void);
__declspec(dllimport) void SetLastError(DWORD);

__declspec(dllimport) DWORD SetFilePointer(void*, int, int*, DWORD);
__declspec(dllimport) BOOL SetFilePointerEx(void*, long long, long long*, DWORD);
__declspec(dllimport) BOOL DeleteFileA(const char*);
__declspec(dllimport) BOOL CopyFileA(const char*, const char*, BOOL);
__declspec(dllimport) BOOL MoveFileA(const char*, const char*);

__declspec(dllimport) void* FindFirstFileA(const char*, WIN32_FIND_DATAA*);
__declspec(dllimport) BOOL FindNextFileA(void*, WIN32_FIND_DATAA*);
__declspec(dllimport) BOOL FindClose(void*);

__declspec(dllimport) void* AddVectoredExceptionHandler(DWORD, void*);
__declspec(dllimport) DWORD RemoveVectoredExceptionHandler(void*);
__declspec(dllimport) void RaiseException(DWORD, DWORD, DWORD, const ULONG_PTR*);

__declspec(dllimport) DWORD FormatMessageA(DWORD, const void*, DWORD, DWORD, void*, DWORD, void*);

// VERSION.DLL imports
__declspec(dllimport) DWORD GetFileVersionInfoSizeA(const char*, DWORD*);
__declspec(dllimport) BOOL GetFileVersionInfoA(const char*, DWORD, DWORD, void*);
__declspec(dllimport) BOOL VerQueryValueA(const void*, const char*, void**, unsigned int*);

static volatile int g_veh_hits = 0;
static long __stdcall test_veh_handler(EXCEPTION_POINTERS* ep) {
    if (ep && ep->ExceptionRecord && ep->ExceptionRecord->ExceptionCode == 0xE0000001) {
        g_veh_hits++;
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

int main(void) {
    printf("[winstorage] Testing Win32 Directory Search, Random-Access File I/O, VEH & Version Info...\n");

    // -------------------------------------------------------------
    // Test 1: Random-Access File I/O and Seeking
    // -------------------------------------------------------------
    void* hFile = CreateFileA("test_seek.bin", GENERIC_WRITE | GENERIC_READ, 0, 0, CREATE_ALWAYS, 0, 0);
    if (hFile == INVALID_HANDLE_VALUE || !hFile) {
        printf("[winstorage] FAIL: CreateFileA test_seek.bin failed\n");
        return 1;
    }

    DWORD written = 0;
    const char* init_data = "0123456789"; // 10 bytes
    if (!WriteFile(hFile, init_data, 10, &written, 0) || written != 10) {
        printf("[winstorage] FAIL: WriteFile initial data failed\n");
        return 2;
    }

    // Seek to offset 4 (FILE_BEGIN) and overwrite 4 bytes with "ABCD" -> "0123ABCD89"
    DWORD new_off = SetFilePointer(hFile, 4, 0, FILE_BEGIN);
    if (new_off != 4) {
        printf("[winstorage] FAIL: SetFilePointer to 4 failed, got %u\n", new_off);
        return 3;
    }
    const char* mid_data = "ABCD";
    if (!WriteFile(hFile, mid_data, 4, &written, 0) || written != 4) {
        printf("[winstorage] FAIL: WriteFile mid_data failed\n");
        return 4;
    }

    // Seek relative to end: FILE_END with -2 -> offset 8, and write "EF" -> "0123ABCDEF"
    long long np = 0;
    if (!SetFilePointerEx(hFile, -2, &np, FILE_END) || np != 8) {
        printf("[winstorage] FAIL: SetFilePointerEx relative to FILE_END failed, np=%lld\n", np);
        return 5;
    }
    const char* end_data = "EF";
    if (!WriteFile(hFile, end_data, 2, &written, 0) || written != 2) {
        printf("[winstorage] FAIL: WriteFile end_data failed\n");
        return 6;
    }
    CloseHandle(hFile);

    // Reopen and read back to verify contents
    hFile = CreateFileA("test_seek.bin", GENERIC_READ, 0, 0, OPEN_EXISTING, 0, 0);
    if (hFile == INVALID_HANDLE_VALUE || !hFile) {
        printf("[winstorage] FAIL: Reopen test_seek.bin failed\n");
        return 7;
    }
    char read_buf[16];
    for (int i = 0; i < 16; i++) read_buf[i] = 0;
    DWORD nread = 0;
    if (!ReadFile(hFile, read_buf, 10, &nread, 0) || nread != 10) {
        printf("[winstorage] FAIL: ReadFile test_seek.bin failed\n");
        return 8;
    }
    CloseHandle(hFile);
    if (strncmp(read_buf, "0123ABCDEF", 10) != 0) {
        printf("[winstorage] FAIL: Unexpected file contents '%s'\n", read_buf);
        return 9;
    }
    printf("[winstorage] Random-access seeking & overwriting verified ('%s') PASS\n", read_buf);

    // -------------------------------------------------------------
    // Test 2: File Copy & Move
    // -------------------------------------------------------------
    if (!CopyFileA("test_seek.bin", "test_copy.bin", 1)) {
        printf("[winstorage] FAIL: CopyFileA failed\n");
        return 10;
    }
    // Verify copied file has identical content
    void* hCopy = CreateFileA("test_copy.bin", GENERIC_READ, 0, 0, OPEN_EXISTING, 0, 0);
    if (hCopy == INVALID_HANDLE_VALUE) {
        printf("[winstorage] FAIL: Open test_copy.bin failed\n");
        return 11;
    }
    for (int i = 0; i < 16; i++) read_buf[i] = 0;
    if (!ReadFile(hCopy, read_buf, 10, &nread, 0) || strncmp(read_buf, "0123ABCDEF", 10) != 0) {
        printf("[winstorage] FAIL: test_copy.bin content mismatch\n");
        return 12;
    }
    CloseHandle(hCopy);

    // Move test_copy.bin to test_moved.bin
    if (!MoveFileA("test_copy.bin", "test_moved.bin")) {
        printf("[winstorage] FAIL: MoveFileA failed\n");
        return 13;
    }
    // Verify test_moved.bin exists with correct data
    void* hMoved = CreateFileA("test_moved.bin", GENERIC_READ, 0, 0, OPEN_EXISTING, 0, 0);
    if (hMoved == INVALID_HANDLE_VALUE) {
        printf("[winstorage] FAIL: Open test_moved.bin failed\n");
        return 14;
    }
    for (int i = 0; i < 16; i++) read_buf[i] = 0;
    if (!ReadFile(hMoved, read_buf, 10, &nread, 0) || strncmp(read_buf, "0123ABCDEF", 10) != 0) {
        printf("[winstorage] FAIL: test_moved.bin content mismatch\n");
        return 15;
    }
    CloseHandle(hMoved);
    printf("[winstorage] CopyFileA and MoveFileA verified PASS\n");

    // -------------------------------------------------------------
    // Test 3: Directory Enumeration (FindFirstFileA / FindNextFileA)
    // -------------------------------------------------------------
    WIN32_FIND_DATAA fd;
    void* hFind = FindFirstFileA("test_*.bin", &fd);
    if (hFind == INVALID_HANDLE_VALUE || !hFind) {
        printf("[winstorage] FAIL: FindFirstFileA failed, err=%u\n", GetLastError());
        return 16;
    }
    int file_count = 1;
    printf("[winstorage] Found file #%d: '%s' (size=%u)\n", file_count, fd.cFileName, fd.nFileSizeLow);

    while (FindNextFileA(hFind, &fd)) {
        file_count++;
        printf("[winstorage] Found file #%d: '%s' (size=%u)\n", file_count, fd.cFileName, fd.nFileSizeLow);
    }
    DWORD last_err = GetLastError();
    if (last_err != 18) { // 18 = ERROR_NO_MORE_FILES
        printf("[winstorage] FAIL: Expected ERROR_NO_MORE_FILES (18), got %u\n", last_err);
        return 17;
    }
    if (file_count != 2) {
        printf("[winstorage] FAIL: Expected 2 files matching 'test_*.bin', got %d\n", file_count);
        return 18;
    }
    if (!FindClose(hFind)) {
        printf("[winstorage] FAIL: FindClose failed\n");
        return 19;
    }
    printf("[winstorage] Directory search with wildcards verified (2 files found, ERROR_NO_MORE_FILES) PASS\n");

    // -------------------------------------------------------------
    // Test 4: File Deletion
    // -------------------------------------------------------------
    if (!DeleteFileA("test_seek.bin")) {
        printf("[winstorage] FAIL: DeleteFileA test_seek.bin failed\n");
        return 20;
    }
    if (!DeleteFileA("test_moved.bin")) {
        printf("[winstorage] FAIL: DeleteFileA test_moved.bin failed\n");
        return 21;
    }
    // Confirm no more files matching test_*.bin
    hFind = FindFirstFileA("test_*.bin", &fd);
    if (hFind != INVALID_HANDLE_VALUE) {
        printf("[winstorage] FAIL: FindFirstFileA found files after deletion\n");
        FindClose(hFind);
        return 22;
    }
    if (GetLastError() != 2) { // 2 = ERROR_FILE_NOT_FOUND
        printf("[winstorage] FAIL: Expected ERROR_FILE_NOT_FOUND (2), got %u\n", GetLastError());
        return 23;
    }
    printf("[winstorage] File deletion and cleanup verified PASS\n");

    // -------------------------------------------------------------
    // Test 5: FormatMessage and Version Information
    // -------------------------------------------------------------
    char msg_buf[128];
    DWORD msg_len = FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM, 0, 2, 0, msg_buf, sizeof(msg_buf), 0);
    if (msg_len == 0) {
        printf("[winstorage] FAIL: FormatMessageA fixed buffer failed\n");
        return 24;
    }
    printf("[winstorage] FormatMessageA for ERROR_FILE_NOT_FOUND: '%s'\n", msg_buf);

    char* allocated_msg = 0;
    DWORD alloc_len = FormatMessageA(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM, 0, 18, 0, (char*)&allocated_msg, 0, 0);
    if (alloc_len == 0 || !allocated_msg) {
        printf("[winstorage] FAIL: FormatMessageA allocate buffer failed\n");
        return 25;
    }
    printf("[winstorage] FormatMessageA allocated: '%s'\n", allocated_msg);
    free(allocated_msg);

    // Version Info
    DWORD dwDummy = 0;
    DWORD ver_sz = GetFileVersionInfoSizeA("dummy.exe", &dwDummy);
    if (ver_sz < sizeof(VS_FIXEDFILEINFO)) {
        printf("[winstorage] FAIL: GetFileVersionInfoSizeA returned %u\n", ver_sz);
        return 26;
    }
    void* ver_block = malloc(ver_sz);
    if (!GetFileVersionInfoA("dummy.exe", 0, ver_sz, ver_block)) {
        printf("[winstorage] FAIL: GetFileVersionInfoA failed\n");
        return 27;
    }
    VS_FIXEDFILEINFO* pFixed = 0;
    unsigned int fixed_len = 0;
    if (!VerQueryValueA(ver_block, "\\", (void**)&pFixed, &fixed_len) || !pFixed) {
        printf("[winstorage] FAIL: VerQueryValueA root failed\n");
        return 28;
    }
    if (pFixed->dwSignature != 0xFEEF04BD) {
        printf("[winstorage] FAIL: Invalid VS_FIXEDFILEINFO signature 0x%08X\n", pFixed->dwSignature);
        return 29;
    }
    printf("[winstorage] VerQueryValueA root ok: signature=0x%08X version=%u.%u PASS\n",
           pFixed->dwSignature, pFixed->dwFileVersionMS >> 16, pFixed->dwFileVersionMS & 0xFFFF);
    free(ver_block);

    // -------------------------------------------------------------
    // Test 6: Vectored Exception Handling (VEH)
    // -------------------------------------------------------------
    void* hVeh = AddVectoredExceptionHandler(1, test_veh_handler);
    if (!hVeh) {
        printf("[winstorage] FAIL: AddVectoredExceptionHandler failed\n");
        return 30;
    }
    printf("[winstorage] AddVectoredExceptionHandler registered handler=%p, handle=%p\n", test_veh_handler, hVeh);

    // Raise custom exception 0xE0000001 - VEH should intercept and resume
    RaiseException(0xE0000001, 0, 0, 0);

    if (g_veh_hits != 1) {
        printf("[winstorage] FAIL: VEH handler was not invoked, hits=%d\n", g_veh_hits);
        return 31;
    }
    printf("[winstorage] RaiseException intercepted by VEH successfully (g_veh_hits=%d) PASS\n", g_veh_hits);

    if (!RemoveVectoredExceptionHandler(hVeh)) {
        printf("[winstorage] FAIL: RemoveVectoredExceptionHandler failed\n");
        return 32;
    }
    printf("[winstorage] RemoveVectoredExceptionHandler unregistered VEH handle PASS\n");

    printf("[winstorage] ALL 6 TESTS COMPLETED SUCCESSFULLY! 100%% GREEN.\n");
    return 0;
}

void mainCRTStartup(void) {
    ExitProcess((unsigned)main());
}
