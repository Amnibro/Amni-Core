// programs/winadvance.c - Guest Windows PE test for Phase 9 CryptoAPI, OLE Automation & Shell32

typedef unsigned int DWORD;
typedef unsigned short WORD;
typedef unsigned char BYTE;
typedef unsigned long long ULONG_PTR;
typedef unsigned long long ULONGLONG;
typedef long long LONG_PTR;

#define PROV_RSA_FULL       1
#define CRYPT_VERIFYCONTEXT 0xF0000000

#define CALG_MD5            0x8003
#define CALG_SHA1           0x8004
#define CALG_SHA_256        0x800C

#define HP_ALGID            0x0001
#define HP_HASHVAL          0x0002
#define HP_HASHSIZE         0x0004

#define VT_EMPTY    0
#define VT_NULL     1
#define VT_I2       2
#define VT_I4       3
#define VT_R4       4
#define VT_R8       5
#define VT_CY       6
#define VT_DATE     7
#define VT_BSTR     8
#define VT_DISPATCH 9
#define VT_ERROR    10
#define VT_BOOL     11
#define VT_VARIANT  12
#define VT_UNKNOWN  13

#define CSIDL_DESKTOP                 0x0000
#define CSIDL_PERSONAL                0x0005
#define CSIDL_APPDATA                 0x001A
#define CSIDL_LOCAL_APPDATA           0x001C
#define CSIDL_COMMON_APPDATA          0x0023
#define CSIDL_WINDOWS                 0x0024
#define CSIDL_SYSTEM                  0x0025
#define CSIDL_PROGRAM_FILES           0x0026

typedef struct {
    WORD vt;
    WORD wReserved1;
    WORD wReserved2;
    WORD wReserved3;
    union {
        long long   llVal;
        int         lVal;
        BYTE        bVal;
        short       iVal;
        float       fltVal;
        double      dblVal;
        short       boolVal;
        int         scode;
        void*       byref;
        WORD*       bstrVal;
        void*       punkVal;
        void*       pdispVal;
        BYTE        raw[8];
    };
} VARIANT;

// CRT imports
__declspec(dllimport) int printf(const char*, ...);
__declspec(dllimport) int strcmp(const char*, const char*);
__declspec(dllimport) int strncmp(const char*, const char*, unsigned long long);
__declspec(dllimport) void ExitProcess(unsigned int);

// KERNEL32 imports
__declspec(dllimport) int CloseHandle(void*);

// ADVAPI32 imports (CryptoAPI)
__declspec(dllimport) int CryptAcquireContextA(void**, const char*, const char*, DWORD, DWORD);
__declspec(dllimport) int CryptAcquireContextW(void**, const WORD*, const WORD*, DWORD, DWORD);
__declspec(dllimport) int CryptReleaseContext(void*, DWORD);
__declspec(dllimport) int CryptGenRandom(void*, DWORD, BYTE*);
__declspec(dllimport) int CryptCreateHash(void*, DWORD, void*, DWORD, void**);
__declspec(dllimport) int CryptHashData(void*, const BYTE*, DWORD, DWORD);
__declspec(dllimport) int CryptGetHashParam(void*, DWORD, BYTE*, DWORD*, DWORD);
__declspec(dllimport) int CryptDestroyHash(void*);
__declspec(dllimport) int CryptDeriveKey(void*, DWORD, void*, DWORD, void**);
__declspec(dllimport) int CryptDestroyKey(void*);

// OLEAUT32 imports
__declspec(dllimport) WORD* SysAllocString(const WORD*);
__declspec(dllimport) WORD* SysAllocStringLen(const WORD*, DWORD);
__declspec(dllimport) void SysFreeString(WORD*);
__declspec(dllimport) DWORD SysStringLen(const WORD*);
__declspec(dllimport) DWORD SysStringByteLen(const WORD*);
__declspec(dllimport) void VariantInit(VARIANT*);
__declspec(dllimport) int VariantClear(VARIANT*);
__declspec(dllimport) int VariantCopy(VARIANT*, const VARIANT*);

// SHELL32 imports
__declspec(dllimport) WORD** CommandLineToArgvW(const WORD*, int*);
__declspec(dllimport) int SHGetFolderPathA(void*, int, void*, DWORD, char*);
__declspec(dllimport) int SHGetFolderPathW(void*, int, void*, DWORD, WORD*);
__declspec(dllimport) int SHGetSpecialFolderPathA(void*, char*, int, int);
__declspec(dllimport) int SHGetSpecialFolderPathW(void*, WORD*, int, int);
__declspec(dllimport) int SHGetKnownFolderPath(const void*, DWORD, void*, WORD**);
__declspec(dllimport) void* ShellExecuteA(void*, const char*, const char*, const char*, const char*, int);
__declspec(dllimport) void* ShellExecuteW(void*, const WORD*, const WORD*, const WORD*, const WORD*, int);

static int w_strcmp_a(const WORD* w, const char* a) {
    int i = 0;
    while (w[i] && a[i]) {
        if ((char)(w[i] & 0xFF) != a[i]) return 1;
        i++;
    }
    return (w[i] != 0 || a[i] != 0);
}

int main(void) {
    printf("[winadvance] Testing Windows CryptoAPI, OLE Automation & Shell32 subsystems...\n");

    // -------------------------------------------------------------
    // Test 1: CryptoAPI Context & Randomness
    // -------------------------------------------------------------
    void* hProv = 0;
    if (!CryptAcquireContextA(&hProv, "AmniTestKeyContainer", 0, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT)) {
        printf("[winadvance] FAIL: CryptAcquireContextA failed\n");
        return 1;
    }
    if (!hProv) {
        printf("[winadvance] FAIL: CryptAcquireContextA returned NULL provider\n");
        return 2;
    }
    printf("[winadvance] CryptAcquireContextA ok, hProv=%p\n", hProv);

    BYTE rand_bytes[16];
    for (int i = 0; i < 16; i++) rand_bytes[i] = 0;
    if (!CryptGenRandom(hProv, 16, rand_bytes)) {
        printf("[winadvance] FAIL: CryptGenRandom failed\n");
        return 3;
    }
    int non_zero = 0;
    for (int i = 0; i < 16; i++) {
        if (rand_bytes[i] != 0) non_zero++;
    }
    if (non_zero == 0) {
        printf("[winadvance] FAIL: CryptGenRandom produced all zeroes\n");
        return 4;
    }
    printf("[winadvance] CryptGenRandom generated 16 bytes (non-zero count = %d) PASS\n", non_zero);

    // -------------------------------------------------------------
    // Test 2: CryptoAPI SHA-256 Hashing
    // -------------------------------------------------------------
    void* hHash = 0;
    if (!CryptCreateHash(hProv, CALG_SHA_256, 0, 0, &hHash)) {
        printf("[winadvance] FAIL: CryptCreateHash CALG_SHA_256 failed\n");
        return 5;
    }
    if (!hHash) {
        printf("[winadvance] FAIL: CryptCreateHash returned NULL hash\n");
        return 6;
    }

    const char* test_msg = "Hello Amni OS CryptoAPI";
    DWORD msg_len = 23;
    if (!CryptHashData(hHash, (const BYTE*)test_msg, msg_len, 0)) {
        printf("[winadvance] FAIL: CryptHashData failed\n");
        return 7;
    }

    DWORD hash_sz = 0;
    DWORD param_len = sizeof(DWORD);
    if (!CryptGetHashParam(hHash, HP_HASHSIZE, (BYTE*)&hash_sz, &param_len, 0)) {
        printf("[winadvance] FAIL: CryptGetHashParam HP_HASHSIZE failed\n");
        return 8;
    }
    if (hash_sz != 32) {
        printf("[winadvance] FAIL: HP_HASHSIZE = %u (expected 32)\n", hash_sz);
        return 9;
    }

    BYTE digest[32];
    param_len = 32;
    if (!CryptGetHashParam(hHash, HP_HASHVAL, digest, &param_len, 0)) {
        printf("[winadvance] FAIL: CryptGetHashParam HP_HASHVAL failed\n");
        return 10;
    }
    if (param_len != 32) {
        printf("[winadvance] FAIL: digest param_len = %u (expected 32)\n", param_len);
        return 11;
    }

    // Verify against a second hash of the same message
    void* hHash2 = 0;
    if (!CryptCreateHash(hProv, CALG_SHA_256, 0, 0, &hHash2)) {
        printf("[winadvance] FAIL: CryptCreateHash 2 failed\n");
        return 12;
    }
    CryptHashData(hHash2, (const BYTE*)test_msg, msg_len, 0);
    BYTE digest2[32];
    param_len = 32;
    CryptGetHashParam(hHash2, HP_HASHVAL, digest2, &param_len, 0);

    for (int i = 0; i < 32; i++) {
        if (digest[i] != digest2[i]) {
            printf("[winadvance] FAIL: Digest mismatch at byte %d\n", i);
            return 13;
        }
    }

    if (!CryptDestroyHash(hHash)) {
        printf("[winadvance] FAIL: CryptDestroyHash 1 failed\n");
        return 14;
    }
    if (!CloseHandle(hHash2)) {
        printf("[winadvance] FAIL: CloseHandle on hash 2 failed\n");
        return 15;
    }
    if (!CryptReleaseContext(hProv, 0)) {
        printf("[winadvance] FAIL: CryptReleaseContext failed\n");
        return 16;
    }
    printf("[winadvance] CryptoAPI context, RNG, SHA-256 hash & handles PASS\n");

    // -------------------------------------------------------------
    // Test 3: OLE Automation BSTR
    // -------------------------------------------------------------
    static const WORD hello_wstr[] = { 'H','e','l','l','o',' ','A','m','n','i',' ','O','L','E',0 };
    WORD* bstr = SysAllocString(hello_wstr);
    if (!bstr) {
        printf("[winadvance] FAIL: SysAllocString returned NULL\n");
        return 17;
    }
    DWORD slen = SysStringLen(bstr);
    DWORD sbytes = SysStringByteLen(bstr);
    if (slen != 14 || sbytes != 28) {
        printf("[winadvance] FAIL: BSTR slen=%u sbytes=%u (expected 14 and 28)\n", slen, sbytes);
        return 18;
    }
    DWORD prefix_len = *(const DWORD*)((const BYTE*)bstr - 4);
    if (prefix_len != 28) {
        printf("[winadvance] FAIL: BSTR prefix length = %u (expected 28)\n", prefix_len);
        return 19;
    }
    printf("[winadvance] OLE BSTR allocation & prefix length PASS\n");

    // -------------------------------------------------------------
    // Test 4: OLE Automation VARIANT & VariantCopy
    // -------------------------------------------------------------
    VARIANT vSrc;
    VariantInit(&vSrc);
    if (vSrc.vt != VT_EMPTY) {
        printf("[winadvance] FAIL: VariantInit did not set VT_EMPTY\n");
        return 20;
    }
    vSrc.vt = VT_BSTR;
    vSrc.bstrVal = bstr;

    VARIANT vDest;
    VariantInit(&vDest);
    if (VariantCopy(&vDest, &vSrc) != 0) {
        printf("[winadvance] FAIL: VariantCopy failed\n");
        return 21;
    }
    if (vDest.vt != VT_BSTR || !vDest.bstrVal) {
        printf("[winadvance] FAIL: VariantCopy dest vt=%u bstrVal=%p\n", vDest.vt, vDest.bstrVal);
        return 22;
    }
    if (vDest.bstrVal == vSrc.bstrVal) {
        printf("[winadvance] FAIL: VariantCopy shallow-copied BSTR pointer!\n");
        return 23;
    }
    if (SysStringLen(vDest.bstrVal) != 14) {
        printf("[winadvance] FAIL: vDest BSTR len = %u (expected 14)\n", SysStringLen(vDest.bstrVal));
        return 24;
    }

    VariantClear(&vDest);
    if (vDest.vt != VT_EMPTY) {
        printf("[winadvance] FAIL: VariantClear did not reset VT_EMPTY\n");
        return 25;
    }
    VariantClear(&vSrc);
    if (vSrc.vt != VT_EMPTY) {
        printf("[winadvance] FAIL: VariantClear src did not reset VT_EMPTY\n");
        return 26;
    }
    printf("[winadvance] OLE VARIANT Init/Copy/Clear PASS\n");

    // -------------------------------------------------------------
    // Test 5: Shell32 CommandLineToArgvW
    // -------------------------------------------------------------
    static const WORD cmdline[] = {
        'm','y','a','p','p','.','e','x','e',' ',
        '-','-','f','l','a','g',' ',
        '"','p','a','t','h',' ','w','i','t','h',' ','s','p','a','c','e','s','"',' ',
        'f','i','n','a','l',0
    };
    int numArgs = 0;
    WORD** argv = CommandLineToArgvW(cmdline, &numArgs);
    if (!argv || numArgs != 4) {
        printf("[winadvance] FAIL: CommandLineToArgvW numArgs = %d (expected 4)\n", numArgs);
        return 27;
    }
    if (w_strcmp_a(argv[0], "myapp.exe") != 0) {
        printf("[winadvance] FAIL: argv[0] mismatch\n");
        return 28;
    }
    if (w_strcmp_a(argv[1], "--flag") != 0) {
        printf("[winadvance] FAIL: argv[1] mismatch\n");
        return 29;
    }
    if (w_strcmp_a(argv[2], "path with spaces") != 0) {
        printf("[winadvance] FAIL: argv[2] mismatch (expected unquoted 'path with spaces')\n");
        return 30;
    }
    if (w_strcmp_a(argv[3], "final") != 0) {
        printf("[winadvance] FAIL: argv[3] mismatch\n");
        return 31;
    }
    if (argv[4] != 0) {
        printf("[winadvance] FAIL: argv[4] is not NULL\n");
        return 32;
    }
    printf("[winadvance] Shell32 CommandLineToArgvW PASS\n");

    // -------------------------------------------------------------
    // Test 6: Shell32 SHGetFolderPathA/W & ShellExecute
    // -------------------------------------------------------------
    char pathA[260];
    if (SHGetFolderPathA(0, CSIDL_APPDATA, 0, 0, pathA) != 0) {
        printf("[winadvance] FAIL: SHGetFolderPathA CSIDL_APPDATA failed\n");
        return 33;
    }
    if (strcmp(pathA, "C:\\Users\\amni\\AppData\\Roaming") != 0) {
        printf("[winadvance] FAIL: SHGetFolderPathA pathA = %s\n", pathA);
        return 34;
    }

    if (SHGetSpecialFolderPathA(0, pathA, CSIDL_SYSTEM, 0) != 1) {
        printf("[winadvance] FAIL: SHGetSpecialFolderPathA CSIDL_SYSTEM failed\n");
        return 35;
    }
    if (strcmp(pathA, "C:\\Windows\\System32") != 0) {
        printf("[winadvance] FAIL: SHGetSpecialFolderPathA CSIDL_SYSTEM = %s\n", pathA);
        return 36;
    }

    WORD pathW[260];
    if (SHGetFolderPathW(0, CSIDL_WINDOWS, 0, 0, pathW) != 0) {
        printf("[winadvance] FAIL: SHGetFolderPathW CSIDL_WINDOWS failed\n");
        return 37;
    }
    if (w_strcmp_a(pathW, "C:\\Windows") != 0) {
        printf("[winadvance] FAIL: SHGetFolderPathW CSIDL_WINDOWS mismatch\n");
        return 38;
    }

    void* hExec = ShellExecuteA(0, "open", "test.txt", 0, 0, 1);
    if ((ULONG_PTR)hExec <= 32) {
        printf("[winadvance] FAIL: ShellExecuteA returned %p (expected > 32)\n", hExec);
        return 39;
    }

    void* hExecW = ShellExecuteW(0, 0, hello_wstr, 0, 0, 1);
    if ((ULONG_PTR)hExecW <= 32) {
        printf("[winadvance] FAIL: ShellExecuteW returned %p (expected > 32)\n", hExecW);
        return 40;
    }

    printf("[winadvance] Shell32 Folders & ShellExecute PASS\n");

    printf("CryptoAPI, OLE Automation & Shell32 Subsystems PASS\n");
    return 0;
}

void mainCRTStartup(void) {
    ExitProcess((unsigned)main());
}
