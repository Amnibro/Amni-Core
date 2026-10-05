// programs/winsock.c - Guest Windows PE test for Phase 7 Winsock 2 & NT Multi-Object Sync

typedef unsigned int DWORD;
typedef unsigned short WORD;
typedef unsigned char BYTE;
typedef unsigned long long ULONG_PTR;
typedef unsigned long long ULONGLONG;
typedef long long LONG_PTR;

#define AF_INET         2
#define SOCK_STREAM     1
#define IPPROTO_TCP     6
#define INVALID_SOCKET  ((void*)(ULONG_PTR)~0ull)
#define SOCKET_ERROR    (-1)
#define FIONREAD        0x4004667f
#define WAIT_OBJECT_0   0
#define WAIT_TIMEOUT    258

// Winsock structures
typedef struct {
    WORD wVersion;
    WORD wHighVersion;
    char szDescription[257];
    char szSystemStatus[129];
    unsigned short iMaxSockets;
    unsigned short iMaxUdpDg;
    char* lpVendorInfo;
} WSADATA;

typedef struct {
    short sin_family;
    unsigned short sin_port;
    struct {
        unsigned int s_addr;
    } sin_addr;
    char sin_zero[8];
} SOCKADDR_IN;

typedef struct {
    unsigned int fd_count;
    void* fd_array[64];
} fd_set;

struct hostent {
    char* h_name;
    char** h_aliases;
    short h_addrtype;
    short h_length;
    char** h_addr_list;
};

struct addrinfo {
    int ai_flags;
    int ai_family;
    int ai_socktype;
    int ai_protocol;
    unsigned long long ai_addrlen;
    char* ai_canonname;
    void* ai_addr;
    struct addrinfo* ai_next;
};

typedef struct {
    unsigned short Length;
    unsigned short MaximumLength;
    unsigned short* Buffer;
} UNICODE_STRING;

typedef struct {
    unsigned short Length;
    unsigned short MaximumLength;
    char* Buffer;
} ANSI_STRING;

// CRT imports
__declspec(dllimport) int printf(const char*, ...);
__declspec(dllimport) int strcmp(const char*, const char*);
__declspec(dllimport) void ExitProcess(unsigned int);

// KERNEL32 imports
__declspec(dllimport) void* CreateEventA(void*, int, int, const char*);
__declspec(dllimport) int SetEvent(void*);
__declspec(dllimport) int ResetEvent(void*);
__declspec(dllimport) DWORD WaitForMultipleObjects(DWORD, const void**, int, DWORD);
__declspec(dllimport) DWORD SignalObjectAndWait(void*, void*, DWORD, int);
__declspec(dllimport) int CloseHandle(void*);

// WS2_32 imports
__declspec(dllimport) int WSAStartup(WORD, WSADATA*);
__declspec(dllimport) int WSACleanup(void);
__declspec(dllimport) int WSAGetLastError(void);
__declspec(dllimport) void* socket(int, int, int);
__declspec(dllimport) int closesocket(void*);
__declspec(dllimport) int bind(void*, const void*, int);
__declspec(dllimport) int listen(void*, int);
__declspec(dllimport) void* accept(void*, void*, int*);
__declspec(dllimport) int connect(void*, const void*, int);
__declspec(dllimport) int send(void*, const char*, int, int);
__declspec(dllimport) int recv(void*, char*, int, int);
__declspec(dllimport) int select(int, fd_set*, fd_set*, fd_set*, const void*);
__declspec(dllimport) int ioctlsocket(void*, long, DWORD*);
__declspec(dllimport) WORD htons(WORD);
__declspec(dllimport) WORD ntohs(WORD);
__declspec(dllimport) DWORD htonl(DWORD);
__declspec(dllimport) DWORD ntohl(DWORD);
__declspec(dllimport) DWORD inet_addr(const char*);
__declspec(dllimport) char* inet_ntoa(unsigned int);
__declspec(dllimport) struct hostent* gethostbyname(const char*);
__declspec(dllimport) int getaddrinfo(const char*, const char*, const void*, struct addrinfo**);
__declspec(dllimport) void freeaddrinfo(struct addrinfo*);
__declspec(dllimport) int getsockname(void*, void*, int*);
__declspec(dllimport) int getpeername(void*, void*, int*);

// NTDLL imports
__declspec(dllimport) void RtlInitUnicodeString(UNICODE_STRING*, const unsigned short*);
__declspec(dllimport) void RtlInitAnsiString(ANSI_STRING*, const char*);
__declspec(dllimport) DWORD RtlRandomEx(DWORD*);

int main(void) {
    printf("[winsock] Phase 7 Winsock 2 & NT Multi-Object Sync Suite starting...\n");

    // 1. WSAStartup
    WSADATA wsa;
    int err = WSAStartup(0x0202, &wsa);
    if (err != 0 || wsa.wVersion != 0x0202) {
        printf("[winsock] FAIL: WSAStartup returned %d (ver=0x%04X)\n", err, wsa.wVersion);
        return 1;
    }
    printf("[winsock] WSAStartup OK: %s (status: %s)\n", wsa.szDescription, wsa.szSystemStatus);

    // 2. Endian & IP conversion
    WORD p_net = htons(1717);
    WORD p_host = ntohs(p_net);
    if (p_host != 1717) {
        printf("[winsock] FAIL: htons/ntohs mismatch (%u != 1717)\n", (unsigned)p_host);
        return 2;
    }
    DWORD ip_amni = inet_addr("17.17.17.17");
    if (ip_amni != 0x11111111u) {
        printf("[winsock] FAIL: inet_addr(17.17.17.17) = 0x%08X (expected 0x11111111)\n", ip_amni);
        return 3;
    }
    char* s_ip = inet_ntoa(ip_amni);
    if (!s_ip || strcmp(s_ip, "17.17.17.17") != 0) {
        printf("[winsock] FAIL: inet_ntoa formatted '%s'\n", s_ip ? s_ip : "null");
        return 4;
    }
    printf("[winsock] Endian & IP conversion OK: %s <-> 0x%08X\n", s_ip, ip_amni);

    // 3. DNS Host resolution
    struct hostent* he_local = gethostbyname("localhost");
    if (!he_local || he_local->h_addrtype != AF_INET || *(DWORD*)he_local->h_addr_list[0] != 0x0100007fu) {
        printf("[winsock] FAIL: gethostbyname('localhost')\n");
        return 5;
    }
    struct hostent* he_amni = gethostbyname("amni");
    if (!he_amni || *(DWORD*)he_amni->h_addr_list[0] != 0x11111111u) {
        printf("[winsock] FAIL: gethostbyname('amni') != 17.17.17.17\n");
        return 6;
    }
    printf("[winsock] DNS gethostbyname OK: localhost -> 127.0.0.1, amni -> 17.17.17.17\n");

    // 4. getaddrinfo / freeaddrinfo
    struct addrinfo* ai = 0;
    if (getaddrinfo("localhost", "1717", 0, &ai) != 0 || !ai || ai->ai_family != AF_INET) {
        printf("[winsock] FAIL: getaddrinfo\n");
        return 7;
    }
    SOCKADDR_IN* sa_res = (SOCKADDR_IN*)ai->ai_addr;
    if (ntohs(sa_res->sin_port) != 1717) {
        printf("[winsock] FAIL: getaddrinfo resolved port %u != 1717\n", ntohs(sa_res->sin_port));
        return 8;
    }
    freeaddrinfo(ai);
    printf("[winsock] getaddrinfo OK: port 1717 resolved\n");

    // 5. Server socket setup
    void* s_srv = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s_srv == INVALID_SOCKET) {
        printf("[winsock] FAIL: socket(s_srv)\n");
        return 9;
    }
    SOCKADDR_IN srv_in;
    srv_in.sin_family = AF_INET;
    srv_in.sin_port = htons(1717);
    srv_in.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (bind(s_srv, &srv_in, sizeof(srv_in)) != 0) {
        printf("[winsock] FAIL: bind(s_srv) error %d\n", WSAGetLastError());
        return 10;
    }
    if (listen(s_srv, 5) != 0) {
        printf("[winsock] FAIL: listen(s_srv)\n");
        return 11;
    }
    printf("[winsock] Server listening on 127.0.0.1:1717\n");

    // 6. Client socket setup & connection
    void* s_cli = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s_cli == INVALID_SOCKET) {
        printf("[winsock] FAIL: socket(s_cli)\n");
        return 12;
    }
    if (connect(s_cli, &srv_in, sizeof(srv_in)) != 0) {
        printf("[winsock] FAIL: connect(s_cli) error %d\n", WSAGetLastError());
        return 13;
    }

    // 7. Accept incoming client
    SOCKADDR_IN peer_addr;
    int addrlen = sizeof(peer_addr);
    void* s_conn = accept(s_srv, &peer_addr, &addrlen);
    if (s_conn == INVALID_SOCKET) {
        printf("[winsock] FAIL: accept(s_srv)\n");
        return 14;
    }
    printf("[winsock] Connection established, accepted peer handle 0x%p\n", s_conn);

    // 8. Select write-readiness
    fd_set wfds;
    wfds.fd_count = 1;
    wfds.fd_array[0] = s_cli;
    int sel_w = select(0, 0, &wfds, 0, 0);
    if (sel_w != 1 || wfds.fd_count != 1) {
        printf("[winsock] FAIL: select writefds (%d)\n", sel_w);
        return 15;
    }

    // 9. Client -> Server IPC transfer
    const char* req = "AMNI_BASE17_SYN_REQ";
    int sent = send(s_cli, req, 19, 0);
    if (sent != 19) {
        printf("[winsock] FAIL: send returned %d\n", sent);
        return 16;
    }

    // Verify select read-readiness on server connection socket
    fd_set rfds;
    rfds.fd_count = 1;
    rfds.fd_array[0] = s_conn;
    int sel_r = select(0, &rfds, 0, 0, 0);
    if (sel_r != 1 || rfds.fd_count != 1) {
        printf("[winsock] FAIL: select readfds (%d)\n", sel_r);
        return 17;
    }

    char rx_buf[32];
    for (int i = 0; i < 32; i++) rx_buf[i] = 0;
    int recvd = recv(s_conn, rx_buf, sizeof(rx_buf) - 1, 0);
    if (recvd != 19 || strcmp(rx_buf, req) != 0) {
        printf("[winsock] FAIL: recv on server got %d bytes ('%s')\n", recvd, rx_buf);
        return 18;
    }
    printf("[winsock] Server received: '%s' (%d bytes)\n", rx_buf, recvd);

    // 10. Server -> Client IPC response
    const char* resp = "AMNI_BASE17_ACK_RSP";
    sent = send(s_conn, resp, 19, 0);
    if (sent != 19) {
        printf("[winsock] FAIL: send response %d\n", sent);
        return 19;
    }

    for (int i = 0; i < 32; i++) rx_buf[i] = 0;
    recvd = recv(s_cli, rx_buf, sizeof(rx_buf) - 1, 0);
    if (recvd != 19 || strcmp(rx_buf, resp) != 0) {
        printf("[winsock] FAIL: recv on client got %d bytes ('%s')\n", recvd, rx_buf);
        return 20;
    }
    printf("[winsock] Client received response: '%s' (%d bytes)\n", rx_buf, recvd);

    // 11. ioctlsocket FIONREAD check
    DWORD unread = 0xFFFFFFFF;
    if (ioctlsocket(s_cli, FIONREAD, &unread) != 0 || unread != 0) {
        printf("[winsock] FAIL: ioctlsocket FIONREAD unread=%u\n", (unsigned)unread);
        return 21;
    }

    // 12. Socket cleanup
    closesocket(s_cli);
    closesocket(s_conn);
    closesocket(s_srv);
    WSACleanup();
    printf("[winsock] Socket loopback lifecycle tests PASS\n");

    // 13. Multi-Object Synchronization (WaitForMultipleObjects & SignalObjectAndWait)
    void* ev_manual = CreateEventA(0, 1, 0, 0);
    void* ev_auto   = CreateEventA(0, 0, 0, 0);
    const void* events[2] = { ev_manual, ev_auto };

    // Initial wait (both non-signaled) -> timeout
    DWORD w = WaitForMultipleObjects(2, events, 0 /* wait any */, 0);
    if (w != WAIT_TIMEOUT) {
        printf("[winsock] FAIL: WaitForMultipleObjects unsignaled returned %u\n", (unsigned)w);
        return 22;
    }

    // Signal auto-reset event
    SetEvent(ev_auto);
    w = WaitForMultipleObjects(2, events, 0 /* wait any */, 0);
    if (w != 1) { // Index 1 is ev_auto
        printf("[winsock] FAIL: WaitForMultipleObjects wait any returned %u (expected 1)\n", (unsigned)w);
        return 23;
    }
    // Auto-reset event should now be reset
    w = WaitForMultipleObjects(2, events, 0 /* wait any */, 0);
    if (w != WAIT_TIMEOUT) {
        printf("[winsock] FAIL: WaitForMultipleObjects auto-reset did not consume event (%u)\n", (unsigned)w);
        return 24;
    }

    // Signal both, test bWaitAll = 1
    SetEvent(ev_manual);
    SetEvent(ev_auto);
    w = WaitForMultipleObjects(2, events, 1 /* wait all */, 0);
    if (w != WAIT_OBJECT_0) {
        printf("[winsock] FAIL: WaitForMultipleObjects wait all returned %u\n", (unsigned)w);
        return 25;
    }

    // SignalObjectAndWait: signals ev_auto, waits on ev_manual (still signaled)
    w = SignalObjectAndWait(ev_auto, ev_manual, 0, 0);
    if (w != WAIT_OBJECT_0) {
        printf("[winsock] FAIL: SignalObjectAndWait returned %u\n", (unsigned)w);
        return 26;
    }

    CloseHandle(ev_manual);
    CloseHandle(ev_auto);
    printf("[winsock] Multi-Object Synchronization tests PASS\n");

    // 14. NTDLL Native string & crypto primitives
    UNICODE_STRING u_str;
    const unsigned short w_data[] = { 'A','m','n','i','N','T',0 };
    RtlInitUnicodeString(&u_str, w_data);
    if (u_str.Length != 12 || u_str.MaximumLength != 14) {
        printf("[winsock] FAIL: RtlInitUnicodeString len=%u max=%u\n", u_str.Length, u_str.MaximumLength);
        return 27;
    }

    ANSI_STRING a_str;
    RtlInitAnsiString(&a_str, "AmniNT");
    if (a_str.Length != 6 || a_str.MaximumLength != 7) {
        printf("[winsock] FAIL: RtlInitAnsiString len=%u max=%u\n", a_str.Length, a_str.MaximumLength);
        return 28;
    }

    DWORD seed = 0x1717;
    DWORD rnd = RtlRandomEx(&seed);
    if (rnd == 0) {
        printf("[winsock] FAIL: RtlRandomEx returned 0\n");
        return 29;
    }
    printf("[winsock] NTDLL Native Subsystem tests PASS (rnd=0x%08X)\n", rnd);

    printf("Winsock 2 & NT Multi-Object Sync PASS\n");
    return 0;
}

void mainCRTStartup(void) {
    ExitProcess((unsigned)main());
}
