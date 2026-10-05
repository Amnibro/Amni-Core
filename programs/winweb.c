// programs/winweb.c - Guest Windows PE test for Phase 8 WinINet, WinHTTP & Cooperative Threading

typedef unsigned int DWORD;
typedef unsigned short WORD;
typedef unsigned char BYTE;
typedef unsigned long long ULONG_PTR;
typedef unsigned long long ULONGLONG;
typedef long long LONG_PTR;

#define WAIT_OBJECT_0   0
#define WAIT_TIMEOUT    258
#define STILL_ACTIVE    259
#define CREATE_SUSPENDED 0x00000004

#define INTERNET_CONNECTION_LAN     0x02
#define HTTP_QUERY_CONTENT_LENGTH   5
#define HTTP_QUERY_STATUS_CODE      19
#define HTTP_QUERY_FLAG_NUMBER      0x20000000

#define WINHTTP_QUERY_STATUS_CODE   19
#define WINHTTP_QUERY_FLAG_NUMBER   0x20000000

// CRT imports
__declspec(dllimport) int printf(const char*, ...);
__declspec(dllimport) int strcmp(const char*, const char*);
__declspec(dllimport) int strncmp(const char*, const char*, unsigned long long);
__declspec(dllimport) void ExitProcess(unsigned int);

// KERNEL32 imports
__declspec(dllimport) void* CreateThread(void*, ULONG_PTR, void*, void*, DWORD, DWORD*);
__declspec(dllimport) void ExitThread(DWORD);
__declspec(dllimport) int GetExitCodeThread(void*, DWORD*);
__declspec(dllimport) DWORD ResumeThread(void*);
__declspec(dllimport) DWORD SuspendThread(void*);
__declspec(dllimport) int TerminateThread(void*, DWORD);
__declspec(dllimport) DWORD WaitForSingleObject(void*, DWORD);
__declspec(dllimport) int CloseHandle(void*);

// WININET imports
__declspec(dllimport) int InternetGetConnectedState(DWORD*, DWORD);
__declspec(dllimport) void* InternetOpenA(const char*, DWORD, const char*, const char*, DWORD);
__declspec(dllimport) void* InternetConnectA(void*, const char*, WORD, const char*, const char*, DWORD, DWORD, ULONG_PTR);
__declspec(dllimport) void* HttpOpenRequestA(void*, const char*, const char*, const char*, const char*, const char**, DWORD, ULONG_PTR);
__declspec(dllimport) int HttpSendRequestA(void*, const char*, DWORD, void*, DWORD);
__declspec(dllimport) void* InternetOpenUrlA(void*, const char*, const char*, DWORD, DWORD, ULONG_PTR);
__declspec(dllimport) int HttpQueryInfoA(void*, DWORD, void*, DWORD*, DWORD*);
__declspec(dllimport) int InternetReadFile(void*, void*, DWORD, DWORD*);
__declspec(dllimport) int InternetCloseHandle(void*);

// WINHTTP imports
__declspec(dllimport) void* WinHttpOpen(const unsigned short*, DWORD, const unsigned short*, const unsigned short*, DWORD);
__declspec(dllimport) void* WinHttpConnect(void*, const unsigned short*, WORD, DWORD);
__declspec(dllimport) void* WinHttpOpenRequest(void*, const unsigned short*, const unsigned short*, const unsigned short*, const unsigned short*, const unsigned short**, DWORD);
__declspec(dllimport) int WinHttpSendRequest(void*, const unsigned short*, DWORD, void*, DWORD, DWORD, ULONG_PTR);
__declspec(dllimport) int WinHttpReceiveResponse(void*, void*);
__declspec(dllimport) int WinHttpQueryHeaders(void*, DWORD, const unsigned short*, void*, DWORD*, DWORD*);
__declspec(dllimport) int WinHttpQueryDataAvailable(void*, DWORD*);
__declspec(dllimport) int WinHttpReadData(void*, void*, DWORD, DWORD*);
__declspec(dllimport) int WinHttpCloseHandle(void*);

// Global shared state for worker threads
static volatile DWORD g_val1 = 0;
static volatile DWORD g_val2 = 0;

static DWORD worker_immediate(void* param) {
    g_val1 = (DWORD)(ULONG_PTR)param;
    return 0x4242;
}

static DWORD worker_suspended(void* param) {
    g_val2 = (DWORD)(ULONG_PTR)param;
    return 0x7777;
}

int main(void) {
    printf("[winweb] Starting Phase 8 Web Client & Threading Test Battery...\n");

    // -------------------------------------------------------------
    // Test 1: WinINet Connection State & HTTP Request/Read
    // -------------------------------------------------------------
    DWORD conn_flags = 0;
    if (!InternetGetConnectedState(&conn_flags, 0)) {
        printf("[winweb] FAIL: InternetGetConnectedState returned FALSE\n");
        return 1;
    }
    if (!(conn_flags & INTERNET_CONNECTION_LAN)) {
        printf("[winweb] FAIL: InternetGetConnectedState flags=0x%08X (expected LAN)\n", conn_flags);
        return 2;
    }
    printf("[winweb] InternetGetConnectedState PASS (flags=0x%08X)\n", conn_flags);

    void* hInet = InternetOpenA("AmniWebTest/1.0", 1, 0, 0, 0);
    if (!hInet) {
        printf("[winweb] FAIL: InternetOpenA returned NULL\n");
        return 3;
    }

    void* hUrl = InternetOpenUrlA(hInet, "http://127.0.0.1/test.txt", 0, 0, 0, 0);
    if (!hUrl) {
        printf("[winweb] FAIL: InternetOpenUrlA returned NULL\n");
        return 4;
    }

    // Query status code as string
    char status_str[16];
    DWORD status_len = sizeof(status_str);
    if (!HttpQueryInfoA(hUrl, HTTP_QUERY_STATUS_CODE, status_str, &status_len, 0)) {
        printf("[winweb] FAIL: HttpQueryInfoA (STATUS_CODE string) failed\n");
        return 5;
    }
    if (strcmp(status_str, "200") != 0) {
        printf("[winweb] FAIL: HttpQueryInfoA status string = %s (expected 200)\n", status_str);
        return 6;
    }

    // Query status code as integer
    DWORD status_num = 0;
    DWORD num_len = sizeof(status_num);
    if (!HttpQueryInfoA(hUrl, HTTP_QUERY_STATUS_CODE | HTTP_QUERY_FLAG_NUMBER, &status_num, &num_len, 0)) {
        printf("[winweb] FAIL: HttpQueryInfoA (STATUS_CODE number) failed\n");
        return 7;
    }
    if (status_num != 200) {
        printf("[winweb] FAIL: HttpQueryInfoA status num = %u (expected 200)\n", status_num);
        return 8;
    }

    // Read payload
    char read_buf[128];
    DWORD bytes_read = 0;
    for (int i = 0; i < 128; i++) read_buf[i] = 0;
    if (!InternetReadFile(hUrl, read_buf, sizeof(read_buf) - 1, &bytes_read)) {
        printf("[winweb] FAIL: InternetReadFile failed\n");
        return 9;
    }
    if (bytes_read == 0 || strncmp(read_buf, "AMNI_HTTP_PAYLOAD_17", 20) != 0) {
        printf("[winweb] FAIL: InternetReadFile bad payload: %s (bytes=%u)\n", read_buf, bytes_read);
        return 10;
    }

    // EOF check
    DWORD eof_bytes = 1;
    if (!InternetReadFile(hUrl, read_buf, sizeof(read_buf) - 1, &eof_bytes) || eof_bytes != 0) {
        printf("[winweb] FAIL: InternetReadFile EOF returned %u bytes\n", eof_bytes);
        return 11;
    }

    InternetCloseHandle(hUrl);
    InternetCloseHandle(hInet);
    printf("[winweb] WinINet Subsystem tests PASS\n");

    // -------------------------------------------------------------
    // Test 2: WinHTTP Session, Connect, Request, Read
    // -------------------------------------------------------------
    const unsigned short wAgent[] = { 'A','m','n','i','H','t','t','p','/','1','.','0',0 };
    void* hHttpSession = WinHttpOpen(wAgent, 0, 0, 0, 0);
    if (!hHttpSession) {
        printf("[winweb] FAIL: WinHttpOpen returned NULL\n");
        return 12;
    }

    const unsigned short wServer[] = { '1','2','7','.','0','.','0','.','1',0 };
    void* hHttpConnect = WinHttpConnect(hHttpSession, wServer, 80, 0);
    if (!hHttpConnect) {
        printf("[winweb] FAIL: WinHttpConnect returned NULL\n");
        return 13;
    }

    const unsigned short wVerb[] = { 'G','E','T',0 };
    const unsigned short wPath[] = { '/','a','p','i','/','v','1',0 };
    void* hHttpRequest = WinHttpOpenRequest(hHttpConnect, wVerb, wPath, 0, 0, 0, 0);
    if (!hHttpRequest) {
        printf("[winweb] FAIL: WinHttpOpenRequest returned NULL\n");
        return 14;
    }

    if (!WinHttpSendRequest(hHttpRequest, 0, 0, 0, 0, 0, 0)) {
        printf("[winweb] FAIL: WinHttpSendRequest failed\n");
        return 15;
    }

    if (!WinHttpReceiveResponse(hHttpRequest, 0)) {
        printf("[winweb] FAIL: WinHttpReceiveResponse failed\n");
        return 16;
    }

    DWORD http_code = 0;
    DWORD code_sz = sizeof(http_code);
    if (!WinHttpQueryHeaders(hHttpRequest, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, 0, &http_code, &code_sz, 0)) {
        printf("[winweb] FAIL: WinHttpQueryHeaders failed\n");
        return 17;
    }
    if (http_code != 200) {
        printf("[winweb] FAIL: WinHttpQueryHeaders code = %u (expected 200)\n", http_code);
        return 18;
    }

    DWORD avail = 0;
    if (!WinHttpQueryDataAvailable(hHttpRequest, &avail) || avail == 0) {
        printf("[winweb] FAIL: WinHttpQueryDataAvailable avail=%u\n", avail);
        return 19;
    }

    char http_buf[128];
    for (int i = 0; i < 128; i++) http_buf[i] = 0;
    DWORD http_read = 0;
    if (!WinHttpReadData(hHttpRequest, http_buf, sizeof(http_buf) - 1, &http_read)) {
        printf("[winweb] FAIL: WinHttpReadData failed\n");
        return 20;
    }
    if (http_read != avail || strncmp(http_buf, "AMNI_WINHTTP_PAYLOAD_17", 23) != 0) {
        printf("[winweb] FAIL: WinHttpReadData bad payload: %s (read=%u)\n", http_buf, http_read);
        return 21;
    }

    WinHttpCloseHandle(hHttpRequest);
    WinHttpCloseHandle(hHttpConnect);
    WinHttpCloseHandle(hHttpSession);
    printf("[winweb] WinHTTP Subsystem tests PASS\n");

    // -------------------------------------------------------------
    // Test 3: Cooperative Threading - Immediate Execution
    // -------------------------------------------------------------
    DWORD tid1 = 0;
    void* hThread1 = CreateThread(0, 0, (void*)worker_immediate, (void*)(ULONG_PTR)0x1717, 0, &tid1);
    if (!hThread1 || tid1 != 0x1700) {
        printf("[winweb] FAIL: CreateThread 1 h=%p tid=0x%04X (expected tid=0x1700)\n", hThread1, tid1);
        return 22;
    }
    if (g_val1 != 0x1717) {
        printf("[winweb] FAIL: worker_immediate did not run (g_val1=0x%08X)\n", g_val1);
        return 23;
    }

    DWORD w1 = WaitForSingleObject(hThread1, 0);
    if (w1 != WAIT_OBJECT_0) {
        printf("[winweb] FAIL: WaitForSingleObject thread 1 returned %u\n", w1);
        return 24;
    }

    DWORD exit1 = 0;
    if (!GetExitCodeThread(hThread1, &exit1) || exit1 != 0x4242) {
        printf("[winweb] FAIL: GetExitCodeThread 1 exit=0x%08X (expected 0x4242)\n", exit1);
        return 25;
    }
    CloseHandle(hThread1);
    printf("[winweb] Cooperative Threading (immediate) PASS\n");

    // -------------------------------------------------------------
    // Test 4: Cooperative Threading - Suspended Thread & Resume
    // -------------------------------------------------------------
    DWORD tid2 = 0;
    void* hThread2 = CreateThread(0, 0, (void*)worker_suspended, (void*)(ULONG_PTR)0x2020, CREATE_SUSPENDED, &tid2);
    if (!hThread2 || tid2 != 0x1701) {
        printf("[winweb] FAIL: CreateThread 2 h=%p tid=0x%04X (expected tid=0x1701)\n", hThread2, tid2);
        return 26;
    }
    if (g_val2 != 0) {
        printf("[winweb] FAIL: worker_suspended ran prematurely (g_val2=0x%08X)\n", g_val2);
        return 27;
    }

    DWORD exit2_before = 0;
    if (!GetExitCodeThread(hThread2, &exit2_before) || exit2_before != STILL_ACTIVE) {
        printf("[winweb] FAIL: GetExitCodeThread 2 before resume = %u (expected STILL_ACTIVE=259)\n", exit2_before);
        return 28;
    }

    DWORD prev_suspend = ResumeThread(hThread2);
    if (prev_suspend != 1) {
        printf("[winweb] FAIL: ResumeThread returned %u (expected 1)\n", prev_suspend);
        return 29;
    }

    if (g_val2 != 0x2020) {
        printf("[winweb] FAIL: worker_suspended did not run after resume (g_val2=0x%08X)\n", g_val2);
        return 30;
    }

    DWORD exit2_after = 0;
    if (!GetExitCodeThread(hThread2, &exit2_after) || exit2_after != 0x7777) {
        printf("[winweb] FAIL: GetExitCodeThread 2 after resume = 0x%08X (expected 0x7777)\n", exit2_after);
        return 31;
    }
    CloseHandle(hThread2);
    printf("[winweb] Cooperative Threading (suspended/resume) PASS\n");

    printf("WinINet, WinHTTP & Cooperative Threading PASS\n");
    return 0;
}

void mainCRTStartup(void) {
    ExitProcess((unsigned)main());
}
