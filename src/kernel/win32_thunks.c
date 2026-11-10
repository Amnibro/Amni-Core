#include <stdint.h>
#include "amni_core/win32_thunks.h"
static uint64_t (*g_write)(int, const void*, uint64_t) = 0;
static void* win_CreateThread(void*,uint64_t,void*,void*,uint32_t,uint32_t*);
int g_unimpl_trace=0;
static volatile int g_unimpl_n=0;
static inline void rs_o(unsigned short p,unsigned char v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p));}
static inline unsigned char rs_i(unsigned short p){unsigned char v;__asm__ volatile("inb %1,%0":"=a"(v):"Nd"(p));return v;}
static void rs_pc(char c){int g=0;while(!(rs_i(0x3FD)&0x20)&&g++<100000){}rs_o(0x3F8,(unsigned char)c);}
static void rs_hx(uint64_t v){rs_pc('0');rs_pc('x');for(int i=60;i>=0;i-=4){int d=(int)((v>>i)&0xf);rs_pc((char)(d<10?'0'+d:'a'+d-10));}}
static void rs_str(const char*s){if(s)for(int i=0;i<72&&s[i];i++)rs_pc(s[i]);}
static int gp_is_instrument(const char*n){if(!n)return 0;if(n[0]=='G'&&n[1]=='e'&&n[2]=='t'&&n[3]=='R'&&n[4]=='e'&&n[5]=='a'&&n[6]=='l')return 1;int l=0;while(n[l])l++;if(l>=9){const char*g="Generated";int m=1;for(int i=0;i<9;i++)if(n[l-9+i]!=g[i]){m=0;break;}if(m)return 1;}return 0;}
static void win_OutputDebugStringA(const char*); static void win_OutputDebugStringW(const uint16_t*);
static void (*g_exit)(int) = 0;
static int (*g_filewrite)(const char*, const void*, uint64_t) = 0;
static int (*g_fileread)(const char*, void*, uint32_t) = 0;
static uint32_t g_last_error = 0;
void amni_win32_set_output(uint64_t (*w)(int, const void*, uint64_t)) { g_write = w; }
void amni_win32_set_exit(void (*e)(int)) { g_exit = e; }
static int64_t (*g_guest32)(uint32_t, const uint32_t*, int) = 0;
void amni_win32_set_guest32(int64_t (*g)(uint32_t, const uint32_t*, int)) { g_guest32 = g; }
void amni_win32_set_filewrite(int (*f)(const char*, const void*, uint64_t)) { g_filewrite = f; }
void amni_win32_set_fileread(int (*f)(const char*, void*, uint32_t)) { g_fileread = f; }
#define WINFILE_BASE 0x3000ull
#define NWF 8
#define RAMFS_MAX 16
typedef struct { int used, wmode; char name[96]; uint8_t buf[16384]; uint32_t len, pos; } winfile_t;
typedef struct { int used; char name[96]; uint8_t data[16384]; uint32_t len; } ramfile_t;
static winfile_t g_wf[NWF];
static ramfile_t g_ramfs[RAMFS_MAX];
typedef struct onexit_table_t onexit_table_t;
static int ucrt_exec_onexit(onexit_table_t* t);
static winfile_t* wf_get(void* h) {
    uint64_t v = (uint64_t)(uintptr_t)h;
    if (v >= WINFILE_BASE && v < WINFILE_BASE + NWF) { int s = (int)(v - WINFILE_BASE); if (g_wf[s].used) return &g_wf[s]; }
    return 0;
}
static int streq(const char* a, const char* b) {
    int i = 0;
    for (; a[i] && b[i]; i++) if (a[i] != b[i]) return 0;
    return a[i] == b[i];
}
static int streqi(const char* a, const char* b) {
    int i = 0;
    for (; a[i] && b[i]; i++) {
        char ca = a[i], cb = b[i];
        if (ca >= 'A' && ca <= 'Z') ca += 32;
        if (cb >= 'A' && cb <= 'Z') cb += 32;
        if (ca != cb) return 0;
    }
    char ca = a[i], cb = b[i];
    if (ca >= 'A' && ca <= 'Z') ca += 32;
    if (cb >= 'A' && cb <= 'Z') cb += 32;
    return ca == cb;
}
static inline uint32_t win_fnv1a(const char* s) {
    uint32_t h = 0x811C9DC5u;
    while (*s) {
        h ^= (uint8_t)*s++;
        h *= 0x01000193u;
    }
    return h;
}
static void* win_GetStdHandle(uint32_t n) { return (void*)(uint64_t)(0x1000u | (n & 0xFFu)); }
static void* wf_open(const char* name, uint32_t access, uint32_t disp) {
    int slot = -1; for (int i = 0; i < NWF; i++) if (!g_wf[i].used) { slot = i; break; }
    if (slot < 0) return (void*)(uint64_t)0xFFFFFFFFFFFFFFFFull;
    winfile_t* f = &g_wf[slot];
    int k = 0; if (name) while (name[k] && k < 95) { f->name[k] = name[k]; k++; } f->name[k] = 0;
    f->len = 0; f->pos = 0; f->used = 1;
    int wantwrite = (access & 0x40000000u) || disp == 1u || disp == 2u;
    f->wmode = wantwrite ? 1 : 0;
    if (disp != 1u && disp != 2u) {
        if (g_fileread) {
            int n = g_fileread(f->name, f->buf, (uint32_t)sizeof(f->buf));
            if (n > 0) f->len = (uint32_t)n;
        }
        if (f->len == 0) {
            for (int r = 0; r < RAMFS_MAX; r++) {
                if (g_ramfs[r].used && streq(g_ramfs[r].name, f->name)) {
                    f->len = g_ramfs[r].len;
                    for (uint32_t b = 0; b < f->len && b < sizeof(f->buf); b++)
                        f->buf[b] = g_ramfs[r].data[b];
                    break;
                }
            }
        }
    }
    return (void*)(WINFILE_BASE + (uint64_t)slot);
}
static void* win_CreateFileA(const char* name, uint32_t access, uint32_t share, void* sec, uint32_t disp, uint32_t flags, void* tmpl) {
    (void)share; (void)sec; (void)flags; (void)tmpl;
    return wf_open(name, access, disp);
}
static void* win_CreateFileW(const uint16_t* wname, uint32_t access, uint32_t share, void* sec, uint32_t disp, uint32_t flags, void* tmpl) {
    (void)share; (void)sec; (void)flags; (void)tmpl;
    char nb[96]; int i = 0; if (wname) while (wname[i] && i < 95) { nb[i] = (char)(wname[i] & 0xFFu); i++; } nb[i] = 0;
    return wf_open(nb, access, disp);
}
static int win_WriteFile(void* h, const void* buf, uint32_t len, uint32_t* written, void* ovl) {
    (void)ovl;
    winfile_t* f = wf_get(h);
    if (f && f->wmode) {
        const uint8_t* b = (const uint8_t*)buf;
        for (uint32_t i = 0; i < len && f->pos < sizeof(f->buf); i++) {
            f->buf[f->pos++] = b[i];
            if (f->pos > f->len) f->len = f->pos;
        }
    }
    else if (g_write && buf) g_write(1, buf, len);
    if (written) *written = len;
    return 1;
}
static int win_ReadFile(void* h, void* buf, uint32_t len, uint32_t* nread, void* ovl) {
    (void)ovl;
    winfile_t* f = wf_get(h);
    if (f) {
        uint32_t avail = f->len > f->pos ? f->len - f->pos : 0;
        uint32_t n = (len < avail) ? len : avail;
        for (uint32_t i = 0; i < n; i++) ((uint8_t*)buf)[i] = f->buf[f->pos + i];
        f->pos += n;
        if (nread) *nread = n;
        return 1;
    }
    if (nread) *nread = 0;
    return 1;
}
static uint32_t win_GetFileSize(void* h, uint32_t* hi) { if (hi) *hi = 0; winfile_t* f = wf_get(h); return f ? f->len : 0xFFFFFFFFu; }
static int sync_close(void* h);
static int map_close(void* h);
static int sock_close(void* h);
static int wininet_close(void* h);
static int winhttp_close(void* h);
static int thread_close(void* h);
static int crypto_close(void* h);
static int hash_close(void* h);
static int find_close(void* h);
static int veh_close(void* h);
static int win_CloseHandle(void* h) {
    if (sync_close(h)) return 1;
    if (map_close(h)) return 1;
    if (sock_close(h)) return 1;
    if (wininet_close(h)) return 1;
    if (winhttp_close(h)) return 1;
    if (thread_close(h)) return 1;
    if (crypto_close(h)) return 1;
    if (hash_close(h)) return 1;
    if (find_close(h)) return 1;
    if (veh_close(h)) return 1;
    winfile_t* f = wf_get(h);
    if (f) {
        if (f->wmode) {
            int rslot = -1;
            for (int r = 0; r < RAMFS_MAX; r++) {
                if (g_ramfs[r].used && streq(g_ramfs[r].name, f->name)) { rslot = r; break; }
                if (!g_ramfs[r].used && rslot < 0) rslot = r;
            }
            if (rslot >= 0) {
                ramfile_t* rf = &g_ramfs[rslot];
                rf->used = 1;
                int k = 0; while (f->name[k] && k < 95) { rf->name[k] = f->name[k]; k++; } rf->name[k] = 0;
                rf->len = f->len;
                for (uint32_t b = 0; b < f->len && b < sizeof(rf->data); b++)
                    rf->data[b] = f->buf[b];
            }
            if (g_filewrite) g_filewrite(f->name, f->buf, f->len);
        }
        f->used = 0;
    }
    return 1;
}
static int win_WriteConsoleA(void* h, const void* buf, uint32_t len, uint32_t* written, void* rsv) {
    (void)h; (void)rsv;
    if (g_write && buf) g_write(1, buf, len);
    if (written) *written = len;
    return 1;
}
static void win_ExitProcess(uint32_t code) {
    ucrt_exec_onexit(0);
    if (g_exit) g_exit((int)code);
    for (;;) {}
}
static uint32_t win_GetLastError(void) { return g_last_error; }
static void win_SetLastError(uint32_t e) { g_last_error = e; }
static uint8_t g_heap[1u << 26];
static uint8_t* g_last_ptr = 0; static uint64_t g_last_size = 0;
static uint64_t g_heap_off = 0;
/* Real malloc/free via the UEFI pool allocator (no custom heap bookkeeping). 16-aligned, 16-byte prefix: [raw ptr][size]. Falls back to the bump heap if the pool isn't wired. */
static void* (*g_pool_alloc)(uint64_t) = 0; static void (*g_pool_free)(void*) = 0;
void amni_win32_set_pool(void* (*a)(uint64_t), void (*f)(void*)) { g_pool_alloc = a; g_pool_free = f; }
static uint8_t* heap_bump(uint64_t size, int zero);
static void* xmalloc(uint64_t n) {
    if (g_pool_alloc) { uint8_t* raw = (uint8_t*)g_pool_alloc(n + 32); if (!raw) return 0; uint8_t* al = (uint8_t*)((((uint64_t)(uintptr_t)raw) + 16u + 15u) & ~15ull); *(void**)(al - 16) = raw; *(uint64_t*)(al - 8) = n; return al; }
    return heap_bump(n, 0);
}
static void xfree(void* p) { if (!p || !g_pool_alloc) return; void* raw = *(void**)((uint8_t*)p - 16); if (g_pool_free) g_pool_free(raw); }
static uint64_t xsize(void* p) { if (g_pool_alloc && p) return *(uint64_t*)((uint8_t*)p - 8); return 0; }
static void* win_GetProcessHeap(void) { return (void*)g_heap; }
static void* win_HeapAlloc(void* heap, uint32_t flags, uint64_t size) {
    (void)heap; uint8_t* p = (uint8_t*)xmalloc(size);
    if (p && (flags & 0x8u)) for (uint64_t i = 0; i < size; i++) p[i] = 0;
    return p;
}
static int win_HeapFree(void* heap, uint32_t flags, void* mem) { (void)heap; (void)flags; xfree(mem); return 1; }
static uint32_t win_lstrlenA(const char* s) { uint32_t n = 0; if (s) while (s[n]) n++; return n; }
static char g_cmdline[256] = "amni.exe";
static uint16_t g_cmdlineW[256] = { 'a', 'm', 'n', 'i', '.', 'e', 'x', 'e', 0 };
void amni_win32_set_cmdline(const char* s) {
    int i = 0; if (s) while (s[i] && i < 255) { g_cmdline[i] = s[i]; g_cmdlineW[i] = (uint16_t)(unsigned char)s[i]; i++; }
    g_cmdline[i] = 0; g_cmdlineW[i] = 0;
}
static char* win_GetCommandLineA(void) { return g_cmdline; }
static uint16_t* win_GetCommandLineW(void) { return g_cmdlineW; }
uint16_t* amni_win32_cmdlineW(void) { return g_cmdlineW; }
/* DATA imports: msvcrt _acmdln/_wcmdln are `char*`/`wchar_t*` VARIABLES (the CRT command line). The IAT slot must point to a pointer-variable, not a function -- else apps deref code bytes as the cmdline (#GP). */
char* g_acmdln_var = g_cmdline;
uint16_t* g_wcmdln_var = g_cmdlineW;
typedef struct { const char* k; const char* v; } envpair_t;
static const envpair_t g_env[] = {
    { "OS", "Amni-Core" },
    { "COMPUTERNAME", "amni-core" },
    { "PROCESSOR_ARCHITECTURE", "AMD64" },
    { "PATH", "\\EFI\\amni\\programs" },
    { "AMNI_BASE", "17" },
    { "PROMPT", "root@amni-core" },
    { "SystemRoot", "C:\\Windows" },
    { "SystemDrive", "C:" },
    { "TEMP", "C:\\Windows\\Temp" },
    { "TMP", "C:\\Windows\\Temp" },
    { "USERPROFILE", "C:\\Users\\user" },
    { "APPDATA", "C:\\Users\\user\\AppData\\Roaming" },
    { "LOCALAPPDATA", "C:\\Users\\user\\AppData\\Local" },
    { "ProgramFiles", "C:\\Program Files" },
    { "HOMEDRIVE", "C:" },
    { "HOMEPATH", "\\Users\\user" },
    { "USERNAME", "user" },
    { "WINDIR", "C:\\Windows" }
};
#define NENV (sizeof(g_env) / sizeof(g_env[0]))
static uint32_t win_GetEnvironmentVariableA(const char* name, char* buf, uint32_t size) {
    if (name) for (unsigned e = 0; e < NENV; e++) if (streqi(name, g_env[e].k)) {
        const char* v = g_env[e].v; uint32_t L = 0; while (v[L]) L++;
        if (buf && size > L) { for (uint32_t j = 0; j <= L; j++) buf[j] = v[j]; return L; }
        return L + 1;
    }
    g_last_error = 203; return 0;
}
static uint32_t win_GetEnvironmentVariableW(const uint16_t* wname, uint16_t* wbuf, uint32_t size) {
    char nb[64]; int i = 0; if (wname) while (wname[i] && i < 63) { nb[i] = (char)(wname[i] & 0xFFu); i++; } nb[i] = 0;
    for (unsigned e = 0; e < NENV; e++) if (streqi(nb, g_env[e].k)) {
        const char* v = g_env[e].v; uint32_t L = 0; while (v[L]) L++;
        if (wbuf && size > L) { for (uint32_t j = 0; j <= L; j++) wbuf[j] = (uint16_t)(unsigned char)v[j]; return L; }
        return L + 1;
    }
    g_last_error = 203; return 0;
}
static uint32_t win_ExpandEnvironmentStringsA(const char* src, char* dst, uint32_t size) {
    if (!src) return 0;
    char tmp[2048];
    uint32_t to = 0;
    for (uint32_t i = 0; src[i] && to + 1 < sizeof(tmp); ) {
        if (src[i] == '%') {
            uint32_t j = i + 1;
            while (src[j] && src[j] != '%') j++;
            if (src[j] == '%') {
                char var[128];
                uint32_t vlen = j - (i + 1);
                if (vlen > 0 && vlen < sizeof(var)) {
                    for (uint32_t k = 0; k < vlen; k++) var[k] = src[i + 1 + k];
                    var[vlen] = 0;
                    const char* val = 0;
                    for (unsigned e = 0; e < NENV; e++) {
                        if (streqi(var, g_env[e].k)) { val = g_env[e].v; break; }
                    }
                    if (val) {
                        for (uint32_t k = 0; val[k] && to + 1 < sizeof(tmp); k++) tmp[to++] = val[k];
                        i = j + 1;
                        continue;
                    }
                }
            }
        }
        tmp[to++] = src[i++];
    }
    tmp[to] = 0;
    uint32_t need = to + 1;
    if (dst && size >= need) {
        for (uint32_t k = 0; k <= to; k++) dst[k] = tmp[k];
        return need;
    }
    return need;
}
static uint32_t win_ExpandEnvironmentStringsW(const uint16_t* src, uint16_t* dst, uint32_t size) {
    if (!src) return 0;
    char srcA[1024];
    uint32_t i = 0;
    while (src[i] && i + 1 < sizeof(srcA)) {
        srcA[i] = (char)(src[i] & 0xFFu);
        i++;
    }
    srcA[i] = 0;
    char dstA[2048];
    uint32_t need = win_ExpandEnvironmentStringsA(srcA, dstA, sizeof(dstA));
    if (dst && size >= need) {
        for (uint32_t j = 0; j < need; j++) dst[j] = (uint16_t)(unsigned char)dstA[j];
        return need;
    }
    return need;
}
static int win_WriteConsoleW(void* h, const uint16_t* wbuf, uint32_t len, uint32_t* written, void* rsv) {
    (void)h; (void)rsv;
    if (g_write && wbuf) { char tmp[512]; uint32_t o = 0; for (uint32_t i = 0; i < len; i++) { if (o >= sizeof(tmp)) { g_write(1, tmp, o); o = 0; } tmp[o++] = (char)(wbuf[i] & 0xFFu); } if (o) g_write(1, tmp, o); }
    if (written) *written = len; return 1;
}
static int win_MultiByteToWideChar(uint32_t cp, uint32_t flags, const char* mb, int mblen, uint16_t* wbuf, int wlen) {
    (void)cp; (void)flags; if (!mb) return 0;
    int count = 0, i = 0;
    for (;;) {
        char ch = mb[i];
        if (mblen < 0) { if (wlen) { if (count >= wlen) return 0; wbuf[count] = (uint16_t)(unsigned char)ch; } count++; if (!ch) break; i++; }
        else { if (i >= mblen) break; if (wlen) { if (count >= wlen) return 0; wbuf[count] = (uint16_t)(unsigned char)ch; } count++; i++; }
    }
    return count;
}
static int win_WideCharToMultiByte(uint32_t cp, uint32_t flags, const uint16_t* ws, int wlen, char* mb, int mblen, const char* def, int* used) {
    (void)cp; (void)flags; (void)def; (void)used; if (!ws) return 0;
    int count = 0, i = 0;
    for (;;) {
        uint16_t wc = ws[i];
        if (wlen < 0) { if (mblen) { if (count >= mblen) return 0; mb[count] = (char)(wc & 0xFFu); } count++; if (!wc) break; i++; }
        else { if (i >= wlen) break; if (mblen) { if (count >= mblen) return 0; mb[count] = (char)(wc & 0xFFu); } count++; i++; }
    }
    return count;
}
static int nm_eq_csrsrv_a(const char* n){ if(!n) return 0; const char* t="csrsrv.dll"; for(int i=0;t[i];i++){ char c=n[i]; if(c>='A'&&c<='Z') c+=32; if(c!=t[i]) return 0; } return 1; }
static int nm_eq_csrsrv_w(const unsigned short* n){ if(!n) return 0; const char* t="csrsrv.dll"; for(int i=0;t[i];i++){ unsigned short c=n[i]; if(c>='A'&&c<='Z') c+=32; if(c!=(unsigned short)t[i]) return 0; } return 1; }
/* csrsrv.dll is never loaded in an app process; dxgi's factory probes GetModuleHandle("csrsrv.dll")
   and only builds the factory when it's ABSENT. Returning a fake handle for it made dxgi skip
   factory creation -> [rbx]==0 -> E_UNEXPECTED. Report it (and only it) as not-loaded. */
static int win_mod_absent(const void* n){ return n && (nm_eq_csrsrv_a((const char*)n)||nm_eq_csrsrv_w((const unsigned short*)n)); }
static void* win_GetModuleHandleA(const char* n) { return win_mod_absent(n)?(void*)0:(void*)0x140000000ull; }
static void win_Sleep(uint32_t ms) { (void)ms; }
static uint32_t g_tick = 0;
static uint32_t win_GetTickCount(void) { return (g_tick += 16u); }
static uint8_t* heap_bump(uint64_t size, int zero) {
    uint64_t a = (g_heap_off + 15u) & ~15ull;
    if (a + size > sizeof(g_heap)) { if(g_write){char m[40];const char*hx="0123456789ABCDEF";int o=0;const char*pfx="[heapfail sz=0x";while(*pfx)m[o++]=*pfx++;for(int s=60;s>=0;s-=4)m[o++]=hx[(size>>s)&0xF];m[o++]='\n';g_write(2,m,(uint64_t)o);} return 0; }
    g_heap_off = a + size;
    uint8_t* p = g_heap + a;
    if (zero) for (uint64_t i = 0; i < size; i++) p[i] = 0;
    g_last_ptr = p; g_last_size = size;
    return p;
}
static int crt_digits(char* tmp, uint64_t v, int base, int upper) {
    const char* d = upper ? "0123456789ABCDEF" : "0123456789abcdef";
    if (!v) { tmp[0] = '0'; return 1; }
    char rev[24]; int r = 0;
    while (v) { rev[r++] = d[v % (uint64_t)base]; v /= (uint64_t)base; }
    int n = 0; while (r) tmp[n++] = rev[--r]; return n;
}
static int crt_vsnfmt(char* out, uint64_t cap, const char* fmt, __builtin_va_list ap) {
    uint64_t n = 0;
#define CPUT(c) do { char _c = (char)(c); if (out && n + 1 < cap) out[n] = _c; n++; } while (0)
    for (const char* p = fmt; *p; p++) {
        if (*p != '%') { CPUT(*p); continue; }
        p++;
        int zero = 0, left = 0, plus = 0, space = 0;
        for (; *p == '0' || *p == '-' || *p == '+' || *p == ' '; p++) { zero |= (*p == '0'); left |= (*p == '-'); plus |= (*p == '+'); space |= (*p == ' '); }
        int width = 0; for (; *p >= '0' && *p <= '9'; p++) width = width * 10 + (*p - '0');
        int lng = 0; for (; *p == 'l'; p++) lng++; if (*p == 'z' || *p == 'j' || *p == 't') { lng = 2; p++; } else if (*p == 'h') p++;
        char conv = *p, tmp[32]; int tl = 0, neg = 0;
        if (conv == 'd' || conv == 'i') { long long v = (lng >= 2) ? __builtin_va_arg(ap, long long) : (long long)__builtin_va_arg(ap, int); unsigned long long uv = v < 0 ? (neg = 1, (unsigned long long)(-v)) : (unsigned long long)v; tl = crt_digits(tmp, uv, 10, 0); }
        else if (conv == 'u') { unsigned long long v = (lng >= 2) ? __builtin_va_arg(ap, unsigned long long) : (unsigned long long)__builtin_va_arg(ap, unsigned int); tl = crt_digits(tmp, v, 10, 0); }
        else if (conv == 'x' || conv == 'X') { unsigned long long v = (lng >= 2) ? __builtin_va_arg(ap, unsigned long long) : (unsigned long long)__builtin_va_arg(ap, unsigned int); tl = crt_digits(tmp, v, 16, conv == 'X'); }
        else if (conv == 'p') { unsigned long long v = (unsigned long long)(uintptr_t)__builtin_va_arg(ap, void*); CPUT('0'); CPUT('x'); int dl = crt_digits(tmp, v, 16, 0); for (int i = 0; i < dl; i++) CPUT(tmp[i]); continue; }
        else if (conv == 'c') { tmp[0] = (char)__builtin_va_arg(ap, int); tl = 1; }
        else if (conv == 's') { const char* s = __builtin_va_arg(ap, const char*); if (!s) s = "(null)"; int sl = 0; while (s[sl]) sl++; int pad = width - sl; if (!left) while (pad-- > 0) CPUT(' '); for (int i = 0; i < sl; i++) CPUT(s[i]); if (left) while (pad-- > 0) CPUT(' '); continue; }
        else if (conv == '%') { CPUT('%'); continue; }
        else { CPUT('%'); if (conv) CPUT(conv); continue; }
        int sign = neg || plus || space, total = tl + sign, pad = width - total;
        if (!left && !zero) while (pad-- > 0) CPUT(' ');
        if (neg) CPUT('-'); else if (plus) CPUT('+'); else if (space) CPUT(' ');
        if (!left && zero) while (pad-- > 0) CPUT('0');
        for (int i = 0; i < tl; i++) CPUT(tmp[i]);
        if (left) while (pad-- > 0) CPUT(' ');
    }
    if (out && cap) out[n < cap ? n : cap - 1] = 0;
    return (int)n;
#undef CPUT
}
static int win_printf(const char* fmt, ...) { char b[2048]; __builtin_va_list ap; __builtin_va_start(ap, fmt); int n = crt_vsnfmt(b, sizeof(b), fmt, ap); __builtin_va_end(ap); if (g_write) g_write(1, b, (uint64_t)(n < (int)sizeof(b) ? n : (int)sizeof(b) - 1)); return n; }
static int win_sprintf(char* dst, const char* fmt, ...) { __builtin_va_list ap; __builtin_va_start(ap, fmt); int n = crt_vsnfmt(dst, 0x7fffffffull, fmt, ap); __builtin_va_end(ap); return n; }
static int win_snprintf(char* dst, uint64_t cap, const char* fmt, ...) { __builtin_va_list ap; __builtin_va_start(ap, fmt); int n = crt_vsnfmt(dst, cap, fmt, ap); __builtin_va_end(ap); return n; }
static int win_puts(const char* s) { if (g_write && s) { uint64_t n = 0; while (s[n]) n++; g_write(1, s, n); g_write(1, "\n", 1); } return 0; }
static int win_putchar(int c) { char ch = (char)c; if (g_write) g_write(1, &ch, 1); return c; }
static void* win_malloc(uint64_t size) { return xmalloc(size); }
static void* win_calloc(uint64_t cnt, uint64_t size) { uint64_t t = cnt * size; uint8_t* p = (uint8_t*)xmalloc(t); if (p) for (uint64_t i = 0; i < t; i++) p[i] = 0; return p; }
static void win_free(void* p) { xfree(p); }
static void* win_aligned_malloc(uint64_t size, uint64_t align) { if (align < sizeof(void*)) align = sizeof(void*); uint8_t* raw = (uint8_t*)xmalloc(size + align + sizeof(void*)); if (!raw) return 0; uint8_t* aln = (uint8_t*)(((uintptr_t)(raw + sizeof(void*)) + align - 1) & ~(align - 1)); ((void**)aln)[-1] = raw; return aln; }
static void win_aligned_free(void* p) { if (p) xfree(((void**)p)[-1]); }
static void* win_aligned_realloc(void* p, uint64_t size, uint64_t align) { void* n = win_aligned_malloc(size, align); if (n && p) { uint64_t old = xsize(((void**)p)[-1]); uint64_t c = old < size ? old : size; for (uint64_t i = 0; i < c; i++) ((uint8_t*)n)[i] = ((uint8_t*)p)[i]; } if (p) win_aligned_free(p); return n; }
static void* win_setnewhandler(void* h) { (void)h; return 0; }
static void* win_memcpy(void* d, const void* s, uint64_t n) { uint8_t* a = (uint8_t*)d; const uint8_t* b = (const uint8_t*)s; for (uint64_t i = 0; i < n; i++) a[i] = b[i]; return d; }
static void* win_memmove(void* d, const void* s, uint64_t n) { uint8_t* a = (uint8_t*)d; const uint8_t* b = (const uint8_t*)s; if (a < b) for (uint64_t i = 0; i < n; i++) a[i] = b[i]; else for (uint64_t i = n; i; i--) a[i - 1] = b[i - 1]; return d; }
static void* win_memset(void* d, int c, uint64_t n) { uint8_t* a = (uint8_t*)d; for (uint64_t i = 0; i < n; i++) a[i] = (uint8_t)c; return d; }
static void* win_realloc(void* p, uint64_t size) {
    if (!p) return xmalloc(size);
    if (g_pool_alloc) { uint64_t old = xsize(p); uint8_t* q = (uint8_t*)xmalloc(size); if (q) { uint64_t cpy = old < size ? old : size; for (uint64_t i = 0; i < cpy; i++) q[i] = ((uint8_t*)p)[i]; xfree(p); } return q; }
    if ((uint8_t*)p == g_last_ptr) { uint64_t a = (uint8_t*)p - g_heap; if (a + size <= sizeof(g_heap)) { g_heap_off = a + size; g_last_size = size; return p; } return 0; }
    uint8_t* q = heap_bump(size, 0); if (q) for (uint64_t i = 0; i < size; i++) q[i] = ((uint8_t*)p)[i]; return q;
}
static uint64_t win_strlen(const char* s) { uint64_t n = 0; if (s) while (s[n]) n++; return n; }
static int win_strcmp(const char* a, const char* b) { while (*a && *a == *b) { a++; b++; } return (int)(uint8_t)*a - (int)(uint8_t)*b; }
static int win_strncmp(const char* a, const char* b, uint64_t n) { for (uint64_t i = 0; i < n; i++) { if (a[i] != b[i] || !a[i]) return (int)(uint8_t)a[i] - (int)(uint8_t)b[i]; } return 0; }
static char* win_strcpy(char* d, const char* s) { char* r = d; while ((*d++ = *s++)) ; return r; }
static char* win_strncpy(char* d, const char* s, uint64_t n) { uint64_t i = 0; for (; i < n && s[i]; i++) d[i] = s[i]; for (; i < n; i++) d[i] = 0; return d; }
static char* win_strcat(char* d, const char* s) { char* r = d; while (*d) d++; while ((*d++ = *s++)) ; return r; }
static char* win_strchr(const char* s, int c) { for (; *s; s++) if (*s == (char)c) return (char*)s; return (char)c ? 0 : (char*)s; }
static int win_atoi(const char* s) { int sgn = 1, v = 0; if (!s) return 0; while (*s == ' ' || *s == '\t') s++; if (*s == '-') { sgn = -1; s++; } else if (*s == '+') s++; while (*s >= '0' && *s <= '9') v = v * 10 + (*s++ - '0'); return sgn * v; }
static long win_atol(const char* s) { long sgn = 1, v = 0; if (!s) return 0; while (*s == ' ' || *s == '\t') s++; if (*s == '-') { sgn = -1; s++; } else if (*s == '+') s++; while (*s >= '0' && *s <= '9') v = v * 10 + (*s++ - '0'); return sgn * v; }
static char* win_strstr(const char* h, const char* n) { if (!*n) return (char*)h; for (; *h; h++) { const char* a = h; const char* b = n; while (*a && *b && *a == *b) { a++; b++; } if (!*b) return (char*)h; } return 0; }
static char* win_strrchr(const char* s, int c) { const char* last = 0; for (;; s++) { if (*s == (char)c) last = s; if (!*s) break; } return (char*)last; }
static void* win_memchr(const void* s, int c, uint64_t n) { const uint8_t* p = (const uint8_t*)s; for (uint64_t i = 0; i < n; i++) if (p[i] == (uint8_t)c) return (void*)(p + i); return 0; }
static int win_memcmp(const void* a, const void* b, uint64_t n) { const uint8_t* x = (const uint8_t*)a; const uint8_t* y = (const uint8_t*)b; for (uint64_t i = 0; i < n; i++) if (x[i] != y[i]) return (int)x[i] - (int)y[i]; return 0; }
static char* win_strncat(char* d, const char* s, uint64_t n) { char* r = d; while (*d) d++; uint64_t i = 0; for (; i < n && s[i]; i++) d[i] = s[i]; d[i] = 0; return r; }
static int win_tolower(int c) { return (c >= 'A' && c <= 'Z') ? c + 32 : c; }
static int win_toupper(int c) { return (c >= 'a' && c <= 'z') ? c - 32 : c; }
static int win_vsnprintf(char* d, uint64_t cap, const char* fmt, __builtin_va_list ap) { return crt_vsnfmt(d, cap, fmt, ap); }
#define WSTDOUT 0x2001ull
#define WSTDERR 0x2002ull
static void* win_acrt_iob(uint32_t i) { return (void*)(uint64_t)(0x2000u + i); }
static uint64_t crt_fout(void* f, const char* p, uint64_t n) {
    uint64_t v = (uint64_t)(uintptr_t)f;
    if (v == WSTDOUT || v == WSTDERR) { if (g_write) g_write(1, p, n); return n; }
    winfile_t* wf = wf_get(f);
    if (wf && wf->wmode) { for (uint64_t i = 0; i < n && wf->len < sizeof(wf->buf); i++) wf->buf[wf->len++] = (uint8_t)p[i]; return n; }
    return 0;
}
static uint64_t win_fwrite(const void* p, uint64_t size, uint64_t nmemb, void* f) { crt_fout(f, (const char*)p, size * nmemb); return nmemb; }
static int win_fputs(const char* s, void* f) { uint64_t n = 0; if (s) { while (s[n]) n++; crt_fout(f, s, n); } return 0; }
static int win_fputc(int c, void* f) { char ch = (char)c; crt_fout(f, &ch, 1); return c; }
static int win_fprintf(void* f, const char* fmt, ...) { char b[2048]; __builtin_va_list ap; __builtin_va_start(ap, fmt); int n = crt_vsnfmt(b, sizeof(b), fmt, ap); __builtin_va_end(ap); crt_fout(f, b, (uint64_t)(n < (int)sizeof(b) ? n : (int)sizeof(b) - 1)); return n; }
static void* win_fopen(const char* name, const char* mode) { int wr = (mode && (mode[0] == 'w' || mode[0] == 'a')); return wf_open(name, wr ? 0x40000000u : 0x80000000u, wr ? 2u : 3u); }
static int win_fclose(void* f) { winfile_t* wf = wf_get(f); if (wf) { if (wf->wmode && g_filewrite) g_filewrite(wf->name, wf->buf, wf->len); wf->used = 0; } return 0; }
static uint64_t win_fread(void* p, uint64_t size, uint64_t nmemb, void* f) { winfile_t* wf = wf_get(f); if (wf && !wf->wmode) { uint64_t want = size * nmemb, avail = wf->len - wf->pos, n = want < avail ? want : avail; for (uint64_t i = 0; i < n; i++) ((uint8_t*)p)[i] = wf->buf[wf->pos + i]; wf->pos += (uint32_t)n; return size ? n / size : 0; } return 0; }
#define WIN_VMEM_MAX 128
typedef struct {
    uint64_t base;
    uint64_t size;
    uint32_t state;
    uint32_t protect;
    uint32_t alloc_protect;
    uint32_t type;
    uint8_t  used;
} win_vmem_entry_t;
static win_vmem_entry_t g_vmem[WIN_VMEM_MAX];

static void* win_VirtualAlloc(void* addr, uint64_t size, uint32_t type, uint32_t protect) {
    (void)addr;
    if (!size) return 0;
    uint64_t aligned_size = (size + 4095u) & ~4095ull;
    uint8_t* p = (uint8_t*)xmalloc(aligned_size);
    if (!p) return 0;
    for (uint64_t i = 0; i < aligned_size; i++) p[i] = 0;
    int slot = -1;
    for (int i = 0; i < WIN_VMEM_MAX; i++) {
        if (!g_vmem[i].used) { slot = i; break; }
    }
    if (slot >= 0) {
        g_vmem[slot].base = (uint64_t)(uintptr_t)p;
        g_vmem[slot].size = aligned_size;
        g_vmem[slot].state = (type & 0x1000u) ? 0x1000u /* MEM_COMMIT */ : 0x2000u /* MEM_RESERVE */;
        g_vmem[slot].protect = protect ? protect : 0x04u /* PAGE_READWRITE */;
        g_vmem[slot].alloc_protect = protect ? protect : 0x04u;
        g_vmem[slot].type = 0x20000u; /* MEM_PRIVATE */
        g_vmem[slot].used = 1;
    }
    return p;
}

static int win_VirtualFree(void* p, uint64_t size, uint32_t type) {
    (void)size;
    if (!p) return 0;
    uint64_t target = (uint64_t)(uintptr_t)p;
    for (int i = 0; i < WIN_VMEM_MAX; i++) {
        if (g_vmem[i].used && g_vmem[i].base == target) {
            if (type & 0x8000u /* MEM_RELEASE */) {
                g_vmem[i].used = 0;
                g_vmem[i].state = 0x10000u; /* MEM_FREE */
                g_vmem[i].protect = 0x01u;  /* PAGE_NOACCESS */
                xfree(p);
                return 1;
            } else if (type & 0x4000u /* MEM_DECOMMIT */) {
                g_vmem[i].state = 0x2000u; /* MEM_RESERVE */
                return 1;
            }
        }
    }
    xfree(p);
    return 1;
}

typedef struct {
    uint64_t BaseAddress;
    uint64_t AllocationBase;
    uint32_t AllocationProtect;
    uint32_t __alignment1;
    uint64_t RegionSize;
    uint32_t State;
    uint32_t Protect;
    uint32_t Type;
    uint32_t __alignment2;
} win_mbi64_t;

static uint64_t win_VirtualQuery(const void* addr, void* buf, uint64_t len) {
    if (!buf || len < sizeof(win_mbi64_t)) return 0;
    win_mbi64_t* mbi = (win_mbi64_t*)buf;
    uint64_t target = (uint64_t)(uintptr_t)addr;
    for (int i = 0; i < WIN_VMEM_MAX; i++) {
        if (g_vmem[i].used && target >= g_vmem[i].base && target < g_vmem[i].base + g_vmem[i].size) {
            mbi->BaseAddress = g_vmem[i].base;
            mbi->AllocationBase = g_vmem[i].base;
            mbi->AllocationProtect = g_vmem[i].alloc_protect;
            mbi->__alignment1 = 0;
            mbi->RegionSize = g_vmem[i].size;
            mbi->State = g_vmem[i].state;
            mbi->Protect = g_vmem[i].protect;
            mbi->Type = g_vmem[i].type;
            mbi->__alignment2 = 0;
            return sizeof(win_mbi64_t);
        }
    }
    for (int i = 0; i < WIN_VMEM_MAX; i++) {
        if (!g_vmem[i].used && g_vmem[i].base && target >= g_vmem[i].base && target < g_vmem[i].base + g_vmem[i].size) {
            mbi->BaseAddress = g_vmem[i].base;
            mbi->AllocationBase = 0;
            mbi->AllocationProtect = 0;
            mbi->__alignment1 = 0;
            mbi->RegionSize = g_vmem[i].size;
            mbi->State = 0x10000u; /* MEM_FREE */
            mbi->Protect = 0x01u;   /* PAGE_NOACCESS */
            mbi->Type = 0;
            mbi->__alignment2 = 0;
            return sizeof(win_mbi64_t);
        }
    }
    mbi->BaseAddress = target & ~4095ull;
    mbi->AllocationBase = target & ~4095ull;
    mbi->AllocationProtect = 0x04u; /* PAGE_READWRITE */
    mbi->__alignment1 = 0;
    mbi->RegionSize = 4096;
    mbi->State = 0x1000u; /* MEM_COMMIT */
    mbi->Protect = 0x04u; /* PAGE_READWRITE */
    mbi->Type = 0x20000u; /* MEM_PRIVATE */
    mbi->__alignment2 = 0;
    return sizeof(win_mbi64_t);
}

static uint64_t win_VirtualQueryEx(void* proc, const void* addr, void* buf, uint64_t len) {
    (void)proc;
    return win_VirtualQuery(addr, buf, len);
}

static int win_VirtualProtect(void* addr, uint64_t size, uint32_t new_protect, uint32_t* old_protect) {
    (void)size;
    if (!addr) return 0;
    uint64_t target = (uint64_t)(uintptr_t)addr;
    for (int i = 0; i < WIN_VMEM_MAX; i++) {
        if (g_vmem[i].used && target >= g_vmem[i].base && target < g_vmem[i].base + g_vmem[i].size) {
            if (old_protect) *old_protect = g_vmem[i].protect;
            g_vmem[i].protect = new_protect;
            return 1;
        }
    }
    if (old_protect) *old_protect = 0x04u; /* PAGE_READWRITE */
    return 1;
}

static int win_VirtualProtectEx(void* proc, void* addr, uint64_t size, uint32_t new_protect, uint32_t* old_protect) {
    (void)proc;
    return win_VirtualProtect(addr, size, new_protect, old_protect);
}

typedef struct {
    uint32_t cb;
    uint32_t _pad1;
    void* lpReserved;
    void* lpDesktop;
    void* lpTitle;
    uint32_t dwX;
    uint32_t dwY;
    uint32_t dwXSize;
    uint32_t dwYSize;
    uint32_t dwXCountChars;
    uint32_t dwYCountChars;
    uint32_t dwFillAttribute;
    uint32_t dwFlags;
    uint16_t wShowWindow;
    uint16_t cbReserved2;
    uint32_t _pad2;
    void* lpReserved2;
    void* hStdInput;
    void* hStdOutput;
    void* hStdError;
} win_startupinfo64_t;

static void win_GetStartupInfoA(void* si_ptr) {
    if (!si_ptr) return;
    win_startupinfo64_t* si = (win_startupinfo64_t*)si_ptr;
    for (uint64_t i = 0; i < sizeof(win_startupinfo64_t); i++) ((uint8_t*)si)[i] = 0;
    si->cb = (uint32_t)sizeof(win_startupinfo64_t);
    si->dwFlags = 0x100u; /* STARTF_USESTDHANDLES */
    si->wShowWindow = 1u; /* SW_SHOWNORMAL */
    si->hStdInput = win_GetStdHandle((uint32_t)-10);
    si->hStdOutput = win_GetStdHandle((uint32_t)-11);
    si->hStdError = win_GetStdHandle((uint32_t)-12);
}

static void win_GetStartupInfoW(void* si_ptr) {
    win_GetStartupInfoA(si_ptr);
}
static void* win_GetCurrentProcess(void) { return (void*)~0ull; }
static void* win_GetCurrentThread(void) { return (void*)(~0ull - 1); }
static uint32_t win_GetCurrentProcessId(void) { return 0x1717u; }
static uint32_t win_GetCurrentThreadId(void) { return 0x17u; }
static uint64_t win_GetTickCount64(void) { return (uint64_t)(g_tick += 16u); }
static int win_QueryPerformanceCounter(uint64_t* p) { uint32_t lo,hi; __asm__ volatile("rdtsc":"=a"(lo),"=d"(hi)); if (p) *p = ((uint64_t)hi<<32)|lo; return 1; }
static int win_QueryPerformanceFrequency(uint64_t* p) { if (p) *p = 1000000000ull; return 1; }
static void win_GetSystemTimeAsFileTime(uint64_t* ft) { static uint64_t t = 0x01D0000000000000ull; t += 10000; if (ft) *ft = t; }
static uint32_t win_GetModuleFileNameA(void* h, char* buf, uint32_t sz) { (void)h; const char* p = g_cmdline; uint32_t i = 0; if (buf) for (; p[i] && i + 1 < sz; i++) buf[i] = p[i]; if (buf && sz) buf[i] = 0; return i; }

/* =========================================================================
 * Phase 13: Win32 Synchronization Primitives & Hardware Atomics
 * ========================================================================= */

typedef struct _RTL_CRITICAL_SECTION {
    void* DebugInfo;
    int32_t LockCount;
    int32_t RecursionCount;
    void* OwningThread;
    void* LockSemaphore;
    uint64_t SpinCount;
} win_critical_section_t;

static void win_InitializeCriticalSection(win_critical_section_t* cs) {
    if (!cs) return;
    cs->DebugInfo = 0;
    cs->LockCount = -1;
    cs->RecursionCount = 0;
    cs->OwningThread = 0;
    cs->LockSemaphore = 0;
    cs->SpinCount = 0;
}

static int win_InitializeCriticalSectionAndSpinCount(win_critical_section_t* cs, uint32_t spin) {
    if (!cs) return 0;
    win_InitializeCriticalSection(cs);
    cs->SpinCount = spin;
    return 1;
}

static void win_DeleteCriticalSection(win_critical_section_t* cs) {
    if (!cs) return;
    cs->LockCount = -1;
    cs->RecursionCount = 0;
    cs->OwningThread = 0;
    cs->SpinCount = 0;
}

static void win_EnterCriticalSection(win_critical_section_t* cs) {
    if (!cs) return;
    void* tid = (void*)(uintptr_t)win_GetCurrentThreadId();
    if (cs->OwningThread == tid) {
        cs->RecursionCount++;
        cs->LockCount++;
        return;
    }
    while (__atomic_exchange_n(&cs->OwningThread, tid, __ATOMIC_SEQ_CST) != 0) {
        __asm__ volatile("pause");
    }
    cs->LockCount = 0;
    cs->RecursionCount = 1;
}

static void win_LeaveCriticalSection(win_critical_section_t* cs) {
    if (!cs) return;
    void* tid = (void*)(uintptr_t)win_GetCurrentThreadId();
    if (cs->OwningThread == tid) {
        cs->RecursionCount--;
        cs->LockCount--;
        if (cs->RecursionCount <= 0) {
            cs->RecursionCount = 0;
            cs->LockCount = -1;
            __atomic_store_n(&cs->OwningThread, (void*)0, __ATOMIC_SEQ_CST);
        }
    }
}

static int win_TryEnterCriticalSection(win_critical_section_t* cs) {
    if (!cs) return 0;
    void* tid = (void*)(uintptr_t)win_GetCurrentThreadId();
    if (cs->OwningThread == tid) {
        cs->RecursionCount++;
        cs->LockCount++;
        return 1;
    }
    void* expected = 0;
    if (__atomic_compare_exchange_n(&cs->OwningThread, &expected, tid, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) {
        cs->LockCount = 0;
        cs->RecursionCount = 1;
        return 1;
    }
    return 0;
}

static int32_t win_InterlockedIncrement(int32_t volatile* addend) {
    return __atomic_add_fetch(addend, 1, __ATOMIC_SEQ_CST);
}

static int32_t win_InterlockedDecrement(int32_t volatile* addend) {
    return __atomic_sub_fetch(addend, 1, __ATOMIC_SEQ_CST);
}

static int32_t win_InterlockedExchange(int32_t volatile* target, int32_t val) {
    return __atomic_exchange_n(target, val, __ATOMIC_SEQ_CST);
}

static int32_t win_InterlockedCompareExchange(int32_t volatile* dest, int32_t exch, int32_t comp) {
    int32_t expected = comp;
    __atomic_compare_exchange_n(dest, &expected, exch, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    return expected;
}

static int32_t win_InterlockedExchangeAdd(int32_t volatile* addend, int32_t val) {
    return __atomic_fetch_add(addend, val, __ATOMIC_SEQ_CST);
}

static int64_t win_InterlockedIncrement64(int64_t volatile* addend) {
    return __atomic_add_fetch(addend, 1, __ATOMIC_SEQ_CST);
}

static int64_t win_InterlockedDecrement64(int64_t volatile* addend) {
    return __atomic_sub_fetch(addend, 1, __ATOMIC_SEQ_CST);
}

static int64_t win_InterlockedExchange64(int64_t volatile* target, int64_t val) {
    return __atomic_exchange_n(target, val, __ATOMIC_SEQ_CST);
}

static int64_t win_InterlockedCompareExchange64(int64_t volatile* dest, int64_t exch, int64_t comp) {
    int64_t expected = comp;
    __atomic_compare_exchange_n(dest, &expected, exch, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    return expected;
}

typedef void(*pvfv_t)(void);
typedef int(*pifv_t)(void);
static void ucrt_initterm(pvfv_t*a,pvfv_t*b){if(g_guest32){for(uint32_t*q=(uint32_t*)(void*)a;q<(uint32_t*)(void*)b;q++)if(*q)g_guest32(*q,0,0);return;}for(pvfv_t*p=a;p<b;p++)if(*p)(*p)();}
static int ucrt_initterm_e(pifv_t*a,pifv_t*b){if(g_guest32){for(uint32_t*q=(uint32_t*)(void*)a;q<(uint32_t*)(void*)b;q++){int r=*q?(int)g_guest32(*q,0,0):0;if(r)return r;}return 0;}for(pifv_t*p=a;p<b;p++)if(*p){int r=(*p)();if(r)return r;}return 0;}
static int g_commode=0,g_argc=0,g_errno_v=0;
static char*g_argv_arr[1]={0};static char**g_argv=g_argv_arr;
static char*g_env_arr[1]={0};
#define MAX_ONEXIT 64
typedef void (*onexit_fn)(void);
static onexit_fn g_atexit_table[MAX_ONEXIT];
static int g_atexit_count = 0;
struct onexit_table_t { void* first; void* last; void* end; };
static int ucrt_init_onexit(onexit_table_t* t) {
    if (t) {
        t->first = (void*)g_atexit_table;
        t->last = (void*)(g_atexit_table + g_atexit_count);
        t->end = (void*)(g_atexit_table + MAX_ONEXIT);
    }
    return 0;
}
static int ucrt_reg_onexit(onexit_table_t* t, void* f) {
    if (f && g_atexit_count < MAX_ONEXIT) {
        g_atexit_table[g_atexit_count++] = (onexit_fn)f;
        if (t) {
            t->first = (void*)g_atexit_table;
            t->last = (void*)(g_atexit_table + g_atexit_count);
        }
        return 0;
    }
    return -1;
}
static int ucrt_exec_onexit(onexit_table_t* t) {
    (void)t;
    while (g_atexit_count > 0) {
        onexit_fn fn = g_atexit_table[--g_atexit_count];
        if (fn) fn();
    }
    if (t) t->last = t->first;
    return 0;
}
static int ucrt_atexit(void* f) {
    if (f && g_atexit_count < MAX_ONEXIT) {
        g_atexit_table[g_atexit_count++] = (onexit_fn)f;
        return 0;
    }
    return -1;
}
static int ucrt_ret0(void){return 0;}
static int ucrt_ret0i(int x){(void)x;return 0;}
static void ucrt_void(void){}
static void ucrt_voidi(int x){(void)x;}
static int*ucrt_p_commode(void){return &g_commode;}
static int*ucrt_p_argc(void){return &g_argc;}
static char***ucrt_p_argv(void){return &g_argv;}
static int*ucrt_errno(void){return &g_errno_v;}
static uint16_t*ucrt_wide_cmdline(void){return g_cmdlineW;}
static char*ucrt_narrow_cmdline(void){return g_cmdline;}
static char**ucrt_narrow_env(void){return g_env_arr;}
static int ucrt_seh_filter(void*a,void*b){(void)a;(void)b;return 0;}
static void ucrt_invalid_param(void){}
static int ucrt_callnewh(uint64_t s){(void)s;return 0;}
static void ucrt_exit(int c){ucrt_exec_onexit(0);if(g_exit)g_exit(c);for(;;){}}
static int ucrt_c_spec_handler(void){return 1;}
static void*ucrt_cur_exc(void){return 0;}
static int ucrt_wcscmp(const uint16_t*a,const uint16_t*b){uint64_t i=0;for(;a[i]&&a[i]==b[i];i++);return (int)a[i]-(int)b[i];}
static uint64_t ucrt_wcslen(const uint16_t*s){uint64_t n=0;if(s)while(s[n])n++;return n;}
static uint64_t ucrt_wcsnlen(const uint16_t*s,uint64_t m){uint64_t n=0;if(s)while(n<m&&s[n])n++;return n;}
static uint16_t*ucrt_wcschr(const uint16_t*s,uint16_t c){for(;*s;s++)if(*s==c)return (uint16_t*)s;return c?0:(uint16_t*)s;}
static uint16_t*ucrt_wcsrchr(const uint16_t*s,uint16_t c){const uint16_t*r=0;for(;*s;s++)if(*s==c)r=s;return (uint16_t*)r;}
static int ucrt_wcsicmp(const uint16_t*a,const uint16_t*b){uint64_t i=0;for(;a[i]&&b[i];i++){uint16_t x=a[i],y=b[i];x=(x>='A'&&x<='Z')?(uint16_t)(x+32):x;y=(y>='A'&&y<='Z')?(uint16_t)(y+32):y;if(x!=y)return (int)x-(int)y;}return (int)a[i]-(int)b[i];}
static long ucrt_wtol(const uint16_t*s){long r=0,sg=1;if(!s)return 0;while(*s==' ')s++;if(*s=='-'){sg=-1;s++;}else if(*s=='+')s++;while(*s>='0'&&*s<='9'){r=r*10+(*s-'0');s++;}return r*sg;}
static int ucrt_iswdigit(int c){return c>='0'&&c<='9';}
static int ucrt_vswprintf(void*a,void*b,void*c,void*d,void*e){(void)a;(void)b;(void)c;(void)d;(void)e;return 0;}
static void*g_tls[128];static int g_tls_n=1;
static uint32_t k_TlsAlloc(void){return (g_tls_n<128)?(uint32_t)(g_tls_n++):0xFFFFFFFFu;}
static void*k_TlsGetValue(uint32_t i){return (i<128)?g_tls[i]:0;}
static int k_TlsSetValue(uint32_t i,void*v){(i<128)?(g_tls[i]=v):(void)0;return 1;}
static int k_TlsFree(uint32_t i){(void)i;return 1;}
static int k_csec_ex(void*p,uint32_t s,uint32_t f){(void)p;(void)s;(void)f;return 1;}
static void*k_EncodePointer(void*p){return p;}
static void*k_ModuleHandle(void*n){return win_mod_absent(n)?(void*)0:(void*)0x10000ull;}
static int k_ModuleHandleEx(uint32_t fl,void*n,void**out){(void)fl;if(win_mod_absent(n)){if(out)*out=0;return 0;}if(out)*out=(void*)0x10000ull;return 1;}
static void k_StartupInfo(void* p) { win_GetStartupInfoA(p); }
static int k_ret1(void){return 1;}
static uint32_t k_GetACP(void){return 65001u;}
static uint64_t amni_ucrt_resolve(const char*f){
return streq(f,"_initterm")?(uint64_t)(uintptr_t)ucrt_initterm:
streq(f,"_initterm_e")?(uint64_t)(uintptr_t)ucrt_initterm_e:
streq(f,"_initialize_onexit_table")?(uint64_t)(uintptr_t)ucrt_init_onexit:
streq(f,"_register_onexit_function")?(uint64_t)(uintptr_t)ucrt_reg_onexit:
streq(f,"_execute_onexit_table")?(uint64_t)(uintptr_t)ucrt_exec_onexit:
streq(f,"_crt_atexit")?(uint64_t)(uintptr_t)ucrt_atexit:
streq(f,"_crt_at_quick_exit")?(uint64_t)(uintptr_t)ucrt_atexit:
streq(f,"_register_thread_local_exe_atexit_callback")?(uint64_t)(uintptr_t)ucrt_atexit:
streq(f,"_set_app_type")?(uint64_t)(uintptr_t)ucrt_voidi:
streq(f,"__set_app_type")?(uint64_t)(uintptr_t)ucrt_voidi:
streq(f,"_set_fmode")?(uint64_t)(uintptr_t)ucrt_ret0i:
streq(f,"_get_fmode")?(uint64_t)(uintptr_t)ucrt_ret0:
streq(f,"_set_new_mode")?(uint64_t)(uintptr_t)ucrt_ret0i:
streq(f,"_configthreadlocale")?(uint64_t)(uintptr_t)ucrt_ret0i:
streq(f,"_configure_narrow_argv")?(uint64_t)(uintptr_t)ucrt_ret0i:
streq(f,"_configure_wide_argv")?(uint64_t)(uintptr_t)ucrt_ret0i:
streq(f,"__p__commode")?(uint64_t)(uintptr_t)ucrt_p_commode:
streq(f,"__p__fmode")?(uint64_t)(uintptr_t)ucrt_p_commode:
streq(f,"__p___argc")?(uint64_t)(uintptr_t)ucrt_p_argc:
streq(f,"__p___argv")?(uint64_t)(uintptr_t)ucrt_p_argv:
streq(f,"__p___wargv")?(uint64_t)(uintptr_t)ucrt_p_argv:
streq(f,"_seh_filter_exe")?(uint64_t)(uintptr_t)ucrt_seh_filter:
streq(f,"_invalid_parameter_noinfo")?(uint64_t)(uintptr_t)ucrt_invalid_param:
streq(f,"_invalid_parameter_noinfo_noreturn")?(uint64_t)(uintptr_t)ucrt_invalid_param:
streq(f,"_callnewh")?(uint64_t)(uintptr_t)ucrt_callnewh:
streq(f,"_purecall")?(uint64_t)(uintptr_t)ucrt_exit:
streq(f,"_get_wide_winmain_command_line")?(uint64_t)(uintptr_t)ucrt_wide_cmdline:
streq(f,"_get_narrow_winmain_command_line")?(uint64_t)(uintptr_t)ucrt_narrow_cmdline:
streq(f,"_initialize_wide_environment")?(uint64_t)(uintptr_t)ucrt_ret0:
streq(f,"_initialize_narrow_environment")?(uint64_t)(uintptr_t)ucrt_ret0:
streq(f,"_get_initial_narrow_environment")?(uint64_t)(uintptr_t)ucrt_narrow_env:
streq(f,"_get_initial_wide_environment")?(uint64_t)(uintptr_t)ucrt_narrow_env:
streq(f,"_cexit")?(uint64_t)(uintptr_t)ucrt_void:
streq(f,"_c_exit")?(uint64_t)(uintptr_t)ucrt_void:
streq(f,"_exit")?(uint64_t)(uintptr_t)ucrt_exit:
streq(f,"exit")?(uint64_t)(uintptr_t)ucrt_exit:
streq(f,"quick_exit")?(uint64_t)(uintptr_t)ucrt_exit:
streq(f,"terminate")||streq(f,"_invoke_watson")||streq(f,"_amsg_exit")||streq(f,"__std_terminate")||streq(f,"RaiseFailFastException")||streq(f,"__fastfail")?(uint64_t)(uintptr_t)ucrt_exit:
streq(f,"_errno")?(uint64_t)(uintptr_t)ucrt_errno:
streq(f,"__C_specific_handler")?(uint64_t)(uintptr_t)ucrt_c_spec_handler:
streq(f,"__CxxFrameHandler3")?(uint64_t)(uintptr_t)ucrt_c_spec_handler:
streq(f,"_CxxThrowException")?(uint64_t)(uintptr_t)ucrt_void:
streq(f,"__current_exception")?(uint64_t)(uintptr_t)ucrt_cur_exc:
streq(f,"__current_exception_context")?(uint64_t)(uintptr_t)ucrt_cur_exc:
streq(f,"__std_exception_copy")?(uint64_t)(uintptr_t)ucrt_void:
streq(f,"__std_exception_destroy")?(uint64_t)(uintptr_t)ucrt_void:
streq(f,"wcscmp")?(uint64_t)(uintptr_t)ucrt_wcscmp:
streq(f,"wcslen")?(uint64_t)(uintptr_t)ucrt_wcslen:
streq(f,"wcsnlen")?(uint64_t)(uintptr_t)ucrt_wcsnlen:
streq(f,"wcschr")?(uint64_t)(uintptr_t)ucrt_wcschr:
streq(f,"wcsrchr")?(uint64_t)(uintptr_t)ucrt_wcsrchr:
streq(f,"_wcsicmp")?(uint64_t)(uintptr_t)ucrt_wcsicmp:
streq(f,"_wtol")?(uint64_t)(uintptr_t)ucrt_wtol:
streq(f,"iswdigit")?(uint64_t)(uintptr_t)ucrt_iswdigit:
streq(f,"__stdio_common_vswprintf")?(uint64_t)(uintptr_t)ucrt_vswprintf:
streq(f,"TlsAlloc")?(uint64_t)(uintptr_t)k_TlsAlloc:
streq(f,"TlsGetValue")?(uint64_t)(uintptr_t)k_TlsGetValue:
streq(f,"TlsSetValue")?(uint64_t)(uintptr_t)k_TlsSetValue:
streq(f,"TlsFree")?(uint64_t)(uintptr_t)k_TlsFree:
streq(f,"FlsAlloc")?(uint64_t)(uintptr_t)k_TlsAlloc:
streq(f,"FlsGetValue")?(uint64_t)(uintptr_t)k_TlsGetValue:
streq(f,"FlsSetValue")?(uint64_t)(uintptr_t)k_TlsSetValue:
streq(f,"FlsFree")?(uint64_t)(uintptr_t)k_TlsFree:
streq(f,"InitializeCriticalSection")?(uint64_t)(uintptr_t)win_InitializeCriticalSection:
streq(f,"InitializeCriticalSectionAndSpinCount")?(uint64_t)(uintptr_t)win_InitializeCriticalSectionAndSpinCount:
streq(f,"InitializeCriticalSectionEx")?(uint64_t)(uintptr_t)win_InitializeCriticalSectionAndSpinCount:
streq(f,"EnterCriticalSection")?(uint64_t)(uintptr_t)win_EnterCriticalSection:
streq(f,"LeaveCriticalSection")?(uint64_t)(uintptr_t)win_LeaveCriticalSection:
streq(f,"DeleteCriticalSection")?(uint64_t)(uintptr_t)win_DeleteCriticalSection:
streq(f,"TryEnterCriticalSection")?(uint64_t)(uintptr_t)win_TryEnterCriticalSection:
streq(f,"InterlockedIncrement")?(uint64_t)(uintptr_t)win_InterlockedIncrement:
streq(f,"InterlockedDecrement")?(uint64_t)(uintptr_t)win_InterlockedDecrement:
streq(f,"InterlockedExchange")?(uint64_t)(uintptr_t)win_InterlockedExchange:
streq(f,"InterlockedCompareExchange")?(uint64_t)(uintptr_t)win_InterlockedCompareExchange:
streq(f,"InterlockedExchangeAdd")?(uint64_t)(uintptr_t)win_InterlockedExchangeAdd:
streq(f,"InterlockedIncrement64")?(uint64_t)(uintptr_t)win_InterlockedIncrement64:
streq(f,"InterlockedDecrement64")?(uint64_t)(uintptr_t)win_InterlockedDecrement64:
streq(f,"InterlockedExchange64")?(uint64_t)(uintptr_t)win_InterlockedExchange64:
streq(f,"InterlockedCompareExchange64")?(uint64_t)(uintptr_t)win_InterlockedCompareExchange64:
streq(f,"EncodePointer")?(uint64_t)(uintptr_t)k_EncodePointer:
streq(f,"DecodePointer")?(uint64_t)(uintptr_t)k_EncodePointer:
streq(f,"GetModuleHandleW")?(uint64_t)(uintptr_t)k_ModuleHandle:
streq(f,"GetModuleHandleExW")?(uint64_t)(uintptr_t)k_ModuleHandleEx:
streq(f,"GetModuleHandleExA")?(uint64_t)(uintptr_t)k_ModuleHandleEx:
streq(f,"GetStartupInfoW")?(uint64_t)(uintptr_t)k_StartupInfo:
streq(f,"GetStartupInfoA")?(uint64_t)(uintptr_t)k_StartupInfo:
streq(f,"SetUnhandledExceptionFilter")?(uint64_t)(uintptr_t)ucrt_ret0:
streq(f,"UnhandledExceptionFilter")?(uint64_t)(uintptr_t)ucrt_ret0:
streq(f,"SetErrorMode")?(uint64_t)(uintptr_t)ucrt_ret0:
streq(f,"IsProcessorFeaturePresent")?(uint64_t)(uintptr_t)k_ret1:
streq(f,"IsDebuggerPresent")?(uint64_t)(uintptr_t)ucrt_ret0:
streq(f,"RtlCaptureContext")?(uint64_t)(uintptr_t)ucrt_void:
streq(f,"RtlLookupFunctionEntry")?(uint64_t)(uintptr_t)ucrt_cur_exc:
streq(f,"RtlVirtualUnwind")?(uint64_t)(uintptr_t)ucrt_cur_exc:
streq(f,"RtlUnwindEx")?(uint64_t)(uintptr_t)ucrt_void:
streq(f,"RtlPcToFileHeader")?(uint64_t)(uintptr_t)ucrt_cur_exc:
streq(f,"GetACP")?(uint64_t)(uintptr_t)k_GetACP:
streq(f,"TerminateProcess")?(uint64_t)(uintptr_t)ucrt_exit:0;
}
static uint64_t k_ret_neg1(void){return (uint64_t)-1;}
static void*k_lib(void){return (void*)0x20000ull;}
static void*k_handle3(void){return (void*)0x30000ull;}
static void*k_ident(void*p){return p;}
static void*k_galloc(uint32_t fl,uint64_t sz){(void)fl;return win_malloc(sz);}
static void*k_comalloc(uint64_t sz){return win_malloc(sz);}
static uint32_t k_reg2(void){return 2u;}
static uint32_t k_reg_nomore(void){return 259u;}
static uint32_t k_lang(void){return 0x409u;}
static uint32_t k_dpi96(void){return 96u;}
static int k_muldiv(int a,int b,int c){return c?(int)((long long)a*b/c):-1;}
static int k_iswow64(void*h,int*p){(void)h;if(p)*p=0;return 1;}
static int k_wtoi(const uint16_t*s){return (int)ucrt_wtol(s);}
static int k_wcsncmp(const uint16_t*a,const uint16_t*b,uint64_t n){uint64_t i=0;for(;i<n&&a[i]&&a[i]==b[i];i++);return (i==n)?0:(int)a[i]-(int)b[i];}
static uint32_t k_ModuleFileNameW(void*h,uint16_t*buf,uint32_t sz){(void)h;uint32_t i=0;if(buf)for(;g_cmdlineW[i]&&i+1<sz;i++)buf[i]=g_cmdlineW[i];if(buf&&sz)buf[i]=0;return i;}
static uint32_t k_WindowsDirW(uint16_t*buf,uint32_t sz){const char*w="C:\\Windows";uint32_t i=0;if(buf)for(;w[i]&&i+1<sz;i++)buf[i]=(uint16_t)w[i];if(buf&&sz)buf[i]=0;return i;}
static void* (*g_dll_load)(const char*)=0;
static uint64_t (*g_dll_sym)(void*,const char*)=0;
void amni_win32_set_dll_loader(void*(*ld)(const char*), uint64_t(*sym)(void*,const char*)){g_dll_load=ld;g_dll_sym=sym;}
static uint64_t (*g_full_resolve)(const char*,const char*)=0;
void amni_win32_set_resolver(uint64_t(*r)(const char*,const char*)){g_full_resolve=r;}
uint64_t amni_win32_unimpl_addr(void);
static void* win_LoadLibraryA(const char* name){
    if (name) {
        if (streqi(name, "kernel32") || streqi(name, "kernel32.dll")) return (void*)0x10000000ull;
        if (streqi(name, "user32") || streqi(name, "user32.dll")) return (void*)0x20000000ull;
        if (streqi(name, "gdi32") || streqi(name, "gdi32.dll")) return (void*)0x30000000ull;
        if (streqi(name, "advapi32") || streqi(name, "advapi32.dll")) return (void*)0x40000000ull;
        if (streqi(name, "msvcrt") || streqi(name, "msvcrt.dll")) return (void*)0x50000000ull;
    }
    if (name && g_dll_load) { void* h = g_dll_load(name); if (h) return h; }
    return (void*)0x20000ull;
}
static void* win_LoadLibraryW(const uint16_t* wname){ char b[160]; int i=0; if(wname){for(;wname[i]&&i<159;i++)b[i]=(char)(wname[i]&0xFF);} b[i]=0; return win_LoadLibraryA(b); }
static void* win_LoadLibraryExA(const char* name, void* h, uint32_t f){ (void)h;(void)f; return win_LoadLibraryA(name); }
static int win_FreeLibrary(void* h) { (void)h; return 1; }
static void* win_GetProcAddress(void* h, const char* name){ if((uintptr_t)name<0x10000) return 0; if(g_unimpl_trace){rs_pc('G');rs_pc('P');rs_pc(':');rs_str(name);rs_pc('\r');rs_pc('\n');} if(g_dll_sym){uint64_t a=g_dll_sym(h,name); if(a) return (void*)(uintptr_t)a;} uint64_t r=g_full_resolve?g_full_resolve(0,name):amni_win32_resolve(0,name); if(r&&r!=amni_win32_unimpl_addr())return (void*)(uintptr_t)r; return gp_is_instrument(name)?0:(void*)(uintptr_t)amni_win32_unimpl_addr(); }
static void*k_GetProcAddress(void*h,const char*name){(void)h;uint64_t r=g_full_resolve?g_full_resolve(0,name):amni_win32_resolve(0,name);return (r&&r!=amni_win32_unimpl_addr())?(void*)(uintptr_t)r:0;}
static const uint16_t* k_CharNextW(const uint16_t* s){return (s&&*s)?(s+1):s;}

/* Full path & directory implementations */
static uint32_t k_GetFullPathNameW(const uint16_t* name, uint32_t len, uint16_t* buf, uint16_t** part) {
    if (!name) return 0;
    int is_abs = (name[0] && name[1] == ':' && (name[2] == '\\' || name[2] == '/')) ||
                 (name[0] == '\\' || name[0] == '/');
    uint32_t nlen = 0;
    while (name[nlen]) nlen++;
    uint32_t needed = is_abs ? nlen : (3 + nlen);
    if (len <= needed || !buf) return needed + 1;
    uint32_t pos = 0;
    if (!is_abs) {
        buf[pos++] = 'C'; buf[pos++] = ':'; buf[pos++] = '\\';
    }
    uint32_t last_sep = pos;
    for (uint32_t i = 0; i < nlen; i++) {
        uint16_t ch = name[i];
        if (ch == '/') ch = '\\';
        if (ch == '\\') last_sep = pos + 1;
        buf[pos++] = ch;
    }
    buf[pos] = 0;
    if (part) *part = (last_sep < pos) ? (buf + last_sep) : (buf + pos);
    return pos;
}

static uint32_t k_GetFullPathNameA(const char* name, uint32_t len, char* buf, char** part) {
    if (!name) return 0;
    int is_abs = (name[0] && name[1] == ':' && (name[2] == '\\' || name[2] == '/')) ||
                 (name[0] == '\\' || name[0] == '/');
    uint32_t nlen = 0;
    while (name[nlen]) nlen++;
    uint32_t needed = is_abs ? nlen : (3 + nlen);
    if (len <= needed || !buf) return needed + 1;
    uint32_t pos = 0;
    if (!is_abs) {
        buf[pos++] = 'C'; buf[pos++] = ':'; buf[pos++] = '\\';
    }
    uint32_t last_sep = pos;
    for (uint32_t i = 0; i < nlen; i++) {
        char ch = name[i];
        if (ch == '/') ch = '\\';
        if (ch == '\\') last_sep = pos + 1;
        buf[pos++] = ch;
    }
    buf[pos] = 0;
    if (part) *part = (last_sep < pos) ? (buf + last_sep) : (buf + pos);
    return pos;
}

static uint32_t k_GetCurrentDirectoryW(uint32_t len, uint16_t* buf) {
    if (len <= 3 || !buf) return 4;
    buf[0] = 'C'; buf[1] = ':'; buf[2] = '\\'; buf[3] = 0;
    return 3;
}

static uint32_t k_GetCurrentDirectoryA(uint32_t len, char* buf) {
    if (len <= 3 || !buf) return 4;
    buf[0] = 'C'; buf[1] = ':'; buf[2] = '\\'; buf[3] = 0;
    return 3;
}

static uint32_t k_GetFileAttributesW(const uint16_t* name) {
    if (!name) return 0xFFFFFFFFu;
    char b[160]; int i = 0;
    while (name[i] && i < 159) { b[i] = (char)(name[i] & 0xFF); i++; }
    b[i] = 0;
    if ((i >= 2 && b[1] == ':' && (b[2] == '\\' || b[2] == '/' || b[2] == 0)) ||
        (i == 1 && (b[0] == '.' || b[0] == '\\' || b[0] == '/')) ||
        (i == 2 && b[0] == '.' && b[1] == '.')) {
        return 0x10u; /* FILE_ATTRIBUTE_DIRECTORY */
    }
    for (int k = 0; k < NWF; k++) {
        if (g_wf[k].used && streq(g_wf[k].name, b)) return 0x80u; /* FILE_ATTRIBUTE_NORMAL */
    }
    for (int r = 0; r < RAMFS_MAX; r++) {
        if (g_ramfs[r].used && streq(g_ramfs[r].name, b)) return 0x80u;
    }
    if (i > 0 && (b[i - 1] == '\\' || b[i - 1] == '/')) return 0x10u;
    return 0x80u;
}

static uint32_t k_GetFileAttributesA(const char* name) {
    if (!name) return 0xFFFFFFFFu;
    uint16_t wn[160]; int i = 0;
    while (name[i] && i < 159) { wn[i] = (uint16_t)(unsigned char)name[i]; i++; }
    wn[i] = 0;
    return k_GetFileAttributesW(wn);
}

static int k_GetFileAttributesExW(const uint16_t* name, uint32_t level, void* info) {
    (void)level;
    if (!info) return 0;
    uint32_t* p = (uint32_t*)info;
    p[0] = k_GetFileAttributesW(name);
    p[1] = 0; p[2] = 0x01D00000u;
    p[3] = 0; p[4] = 0x01D00000u;
    p[5] = 0; p[6] = 0x01D00000u;
    p[7] = 0; p[8] = 4096u;
    return 1;
}

static uint32_t k_GetDriveTypeW(const uint16_t* root) { (void)root; return 3u; }
static uint32_t k_GetDriveTypeA(const char* root) { (void)root; return 3u; }

static int k_GetVolumeInformationW(const uint16_t* root, uint16_t* vn, uint32_t vnsz, uint32_t* ser, uint32_t* maxc, uint32_t* flags, uint16_t* fsn, uint32_t fssz) {
    (void)root;
    if (vn && vnsz) {
        const char* n = "Amni"; uint32_t i = 0;
        for (; n[i] && i + 1 < vnsz; i++) vn[i] = (uint16_t)n[i];
        vn[i] = 0;
    }
    if (ser) *ser = 0x414D4E49u;
    if (maxc) *maxc = 255;
    if (flags) *flags = 3;
    if (fsn && fssz) {
        const char* n = "NTFS"; uint32_t i = 0;
        for (; n[i] && i + 1 < fssz; i++) fsn[i] = (uint16_t)n[i];
        fsn[i] = 0;
    }
    return 1;
}

static int k_GetVolumeInformationA(const char* root, char* vn, uint32_t vnsz, uint32_t* ser, uint32_t* maxc, uint32_t* flags, char* fsn, uint32_t fssz) {
    (void)root;
    if (vn && vnsz) {
        const char* n = "Amni"; uint32_t i = 0;
        for (; n[i] && i + 1 < vnsz; i++) vn[i] = n[i];
        vn[i] = 0;
    }
    if (ser) *ser = 0x414D4E49u;
    if (maxc) *maxc = 255;
    if (flags) *flags = 3;
    if (fsn && fssz) {
        const char* n = "NTFS"; uint32_t i = 0;
        for (; n[i] && i + 1 < fssz; i++) fsn[i] = n[i];
        fsn[i] = 0;
    }
    return 1;
}

static int k_GetDiskFreeSpaceW(const uint16_t* root, uint32_t* spc, uint32_t* bps, uint32_t* fc, uint32_t* tc) {
    (void)root;
    if (spc) *spc = 8;
    if (bps) *bps = 512;
    if (fc) *fc = 2000000u;
    if (tc) *tc = 4000000u;
    return 1;
}

static int k_GetDiskFreeSpaceExW(const uint16_t* dir, uint64_t* freeAvail, uint64_t* total, uint64_t* totalFree) {
    (void)dir;
    uint64_t t = 20ull * 1024 * 1024 * 1024;
    uint64_t f = 10ull * 1024 * 1024 * 1024;
    if (freeAvail) *freeAvail = f;
    if (total) *total = t;
    if (totalFree) *totalFree = f;
    return 1;
}

static uint32_t k_GetSystemDirectoryW(uint16_t* buf, uint32_t sz) {
    const char* s = "C:\\Windows\\System32"; uint32_t i = 0;
    if (buf) for (; s[i] && i + 1 < sz; i++) buf[i] = (uint16_t)s[i];
    if (buf && sz) buf[i] = 0;
    return i;
}

static uint32_t k_GetTempPathW(uint32_t sz, uint16_t* buf) {
    const char* s = "C:\\Temp\\"; uint32_t i = 0;
    if (buf) for (; s[i] && i + 1 < sz; i++) buf[i] = (uint16_t)s[i];
    if (buf && sz) buf[i] = 0;
    return i;
}

static int k_GetComputerNameW(uint16_t* buf, uint32_t* sz) {
    const char* s = "amni-core"; uint32_t i = 0;
    if (buf && sz) {
        for (; s[i] && i + 1 < *sz; i++) buf[i] = (uint16_t)s[i];
        buf[i] = 0; *sz = i;
    } else if (sz) { *sz = 10; }
    return 1;
}

static int k_GetComputerNameA(char* buf, uint32_t* sz) {
    const char* s = "amni-core"; uint32_t i = 0;
    if (buf && sz) {
        for (; s[i] && i + 1 < *sz; i++) buf[i] = s[i];
        buf[i] = 0; *sz = i;
    } else if (sz) { *sz = 10; }
    return 1;
}

/* Win32 Windowing & GDI Subsystem */
#define WIN32_THUNK_MAX_WINS 8
typedef struct {
    int used;
    void* wndproc;
    char class_name[64];
    char title[96];
    int x, y, w, h;
    int painted;
    uint32_t clicks;
    uint32_t style;
    uint32_t exStyle;
    uint64_t user_data;
    int visible;
    int enabled;
} thunk_win_t;

static thunk_win_t g_thunk_wins[WIN32_THUNK_MAX_WINS];

typedef struct {
    void* hwnd;
    uint32_t msg;
    uint64_t wp;
    uint64_t lp;
} thunk_msg_t;

#define THUNK_MSGQ_SIZE 32
static thunk_msg_t g_thunk_msgq[THUNK_MSGQ_SIZE];
static int g_thunk_qhead = 0, g_thunk_qtail = 0;
static int g_thunk_quit = 0;
static uint32_t g_thunk_quitcode = 0;

static void thunk_post_msg(void* hwnd, uint32_t msg, uint64_t wp, uint64_t lp) {
    int next = (g_thunk_qtail + 1) % THUNK_MSGQ_SIZE;
    if (next == g_thunk_qhead) return;
    g_thunk_msgq[g_thunk_qtail] = (thunk_msg_t){ hwnd, msg, wp, lp };
    g_thunk_qtail = next;
}

static uint16_t win_RegisterClassA(const void* wcp) {
    if (!wcp) return 0;
    void* wndproc = *(void* const*)((const char*)wcp + 8);
    const char* cls = *(const char* const*)((const char*)wcp + 8 + 6 * sizeof(void*));
    int slot = -1;
    for (int i = 0; i < WIN32_THUNK_MAX_WINS; i++) {
        if (!g_thunk_wins[i].used) { slot = i; break; }
    }
    if (slot >= 0) {
        thunk_win_t* w = &g_thunk_wins[slot];
        w->used = 1;
        w->wndproc = wndproc;
        w->painted = 0;
        w->clicks = 0;
        w->style = 0;
        w->exStyle = 0;
        w->user_data = 0;
        w->visible = 1;
        w->enabled = 1;
        int k = 0; if (cls) while (cls[k] && k < 63) { w->class_name[k] = cls[k]; k++; }
        w->class_name[k] = 0;
    }
    return 0x1717u;
}

static uint16_t win_RegisterClassW(const void* wcp) {
    return win_RegisterClassA(wcp);
}

static void* win_CreateWindowExA(uint32_t exStyle, const char* cls, const char* title, uint32_t style,
                                 int x, int y, int w, int h, void* parent, void* menu, void* inst, void* param) {
    (void)cls; (void)parent; (void)menu; (void)inst; (void)param;
    int slot = -1;
    for (int i = 0; i < WIN32_THUNK_MAX_WINS; i++) {
        if (g_thunk_wins[i].used && g_thunk_wins[i].title[0] == 0) {
            slot = i; break;
        }
    }
    if (slot < 0) {
        for (int i = 0; i < WIN32_THUNK_MAX_WINS; i++) {
            if (!g_thunk_wins[i].used) { slot = i; break; }
        }
    }
    if (slot < 0) return (void*)0x4000ull;
    thunk_win_t* win = &g_thunk_wins[slot];
    win->used = 1;
    win->x = x; win->y = y; win->w = w; win->h = h;
    win->style = style;
    win->exStyle = exStyle;
    win->user_data = 0;
    win->visible = 1;
    win->enabled = 1;
    int k = 0; if (title) while (title[k] && k < 95) { win->title[k] = title[k]; k++; }
    win->title[k] = 0;
    return (void*)(uintptr_t)(0x4000ull + (uint64_t)slot);
}

static void* win_CreateWindowExW(uint32_t exStyle, const uint16_t* cls, const uint16_t* title, uint32_t style,
                                 int x, int y, int w, int h, void* parent, void* menu, void* inst, void* param) {
    char tbuf[96]; int i = 0;
    if (title) while (title[i] && i < 95) { tbuf[i] = (char)(title[i] & 0xFF); i++; }
    tbuf[i] = 0;
    return win_CreateWindowExA(exStyle, (const char*)cls, tbuf, style, x, y, w, h, parent, menu, inst, param);
}

static int win_ShowWindow(void* hwnd, int cmd) {
    uint64_t hval = (uint64_t)(uintptr_t)hwnd;
    if (hval >= 0x4000ull && hval < 0x4000ull + WIN32_THUNK_MAX_WINS) {
        int s = (int)(hval - 0x4000ull);
        if (g_thunk_wins[s].used) {
            g_thunk_wins[s].visible = (cmd == 0) ? 0 : 1;
        }
    }
    thunk_post_msg(hwnd, 0x000Fu, 0, 0);
    return 1;
}

static int win_UpdateWindow(void* hwnd) {
    thunk_post_msg(hwnd, 0x000Fu, 0, 0);
    return 1;
}

static void win_PostQuitMessage(int code) {
    g_thunk_quit = 1;
    g_thunk_quitcode = (uint32_t)code;
    thunk_post_msg(0, 0x0012u, (uint64_t)(uint32_t)code, 0);
}

static int64_t win_DefWindowProcA(void* hwnd, uint32_t msg, uint64_t wp, uint64_t lp) {
    (void)hwnd; (void)wp; (void)lp;
    if (msg == 0x0002u) {
        win_PostQuitMessage(0);
    }
    return 0;
}

static int64_t win_DefWindowProcW(void* hwnd, uint32_t msg, uint64_t wp, uint64_t lp) {
    return win_DefWindowProcA(hwnd, msg, wp, lp);
}

static int g_interactive_gui = 0;
static void (*g_gui_yield_cb)(void*) = 0;
static void* g_gui_yield_ctx = 0;

static int win_GetMessageA(void* msg_out, void* hwnd, uint32_t min_msg, uint32_t max_msg) {
    (void)hwnd; (void)min_msg; (void)max_msg;
    if (g_thunk_quit && g_thunk_qhead == g_thunk_qtail) return 0;

    if (g_thunk_qhead == g_thunk_qtail) {
        if (g_interactive_gui) {
            if (g_gui_yield_cb) {
                g_gui_yield_cb(g_gui_yield_ctx);
            }
            if (g_thunk_quit && g_thunk_qhead == g_thunk_qtail) return 0;
            if (g_thunk_qhead == g_thunk_qtail) return 0;
        } else {
            int found_active = 0;
            for (int i = 0; i < WIN32_THUNK_MAX_WINS; i++) {
                if (g_thunk_wins[i].used) {
                    found_active = 1;
                    void* wh = (void*)(uintptr_t)(0x4000ull + (uint64_t)i);
                    if (!g_thunk_wins[i].painted) {
                        g_thunk_wins[i].painted = 1;
                        thunk_post_msg(wh, 0x000Fu, 0, 0);
                        thunk_post_msg(wh, 0x0201u, 1ull, ((uint64_t)24 << 16) | 24ull);
                        thunk_post_msg(wh, 0x0102u, (uint64_t)'A', 1ull);
                        thunk_post_msg(wh, 0x0012u, 0, 0);
                        break;
                    }
                }
            }
            if (!found_active || g_thunk_qhead == g_thunk_qtail) {
                return 0;
            }
        }
    }

    thunk_msg_t m = g_thunk_msgq[g_thunk_qhead];
    g_thunk_qhead = (g_thunk_qhead + 1) % THUNK_MSGQ_SIZE;
    if (msg_out) {
        uint8_t* p = (uint8_t*)msg_out;
        *(uint64_t*)(p + 0) = (uint64_t)(uintptr_t)m.hwnd;
        *(uint32_t*)(p + 8) = m.msg;
        *(uint64_t*)(p + 16) = m.wp;
        *(uint64_t*)(p + 24) = m.lp;
    }
    return (m.msg == 0x0012u) ? 0 : 1;
}

static int win_GetMessageW(void* m, void* h, uint32_t min, uint32_t max) {
    return win_GetMessageA(m, h, min, max);
}

static int win_PeekMessageA(void* msg_out, void* hwnd, uint32_t min_msg, uint32_t max_msg, uint32_t remove) {
    (void)hwnd; (void)min_msg; (void)max_msg;
    if (g_thunk_qhead == g_thunk_qtail) return 0;
    thunk_msg_t m = g_thunk_msgq[g_thunk_qhead];
    if (remove & 1) g_thunk_qhead = (g_thunk_qhead + 1) % THUNK_MSGQ_SIZE;
    if (msg_out) {
        uint8_t* p = (uint8_t*)msg_out;
        *(uint64_t*)(p + 0) = (uint64_t)(uintptr_t)m.hwnd;
        *(uint32_t*)(p + 8) = m.msg;
        *(uint64_t*)(p + 16) = m.wp;
        *(uint64_t*)(p + 24) = m.lp;
    }
    return 1;
}

static int win_PeekMessageW(void* m, void* h, uint32_t min, uint32_t max, uint32_t r) {
    return win_PeekMessageA(m, h, min, max, r);
}

static int win_TranslateMessage(const void* m) { (void)m; return 0; }

static int64_t win_DispatchMessageA(const void* m) {
    if (!m) return 0;
    const uint8_t* p = (const uint8_t*)m;
    void* hwnd = (void*)*(const uint64_t*)(p + 0);
    uint32_t msg = *(const uint32_t*)(p + 8);
    uint64_t wp = *(const uint64_t*)(p + 16);
    uint64_t lp = *(const uint64_t*)(p + 24);

    uint64_t hval = (uint64_t)(uintptr_t)hwnd;
    if (hval >= 0x4000ull && hval < 0x4000ull + WIN32_THUNK_MAX_WINS) {
        int idx = (int)(hval - 0x4000ull);
        if (g_thunk_wins[idx].used && g_thunk_wins[idx].wndproc) {
            int64_t (*wproc)(void*, uint32_t, uint64_t, uint64_t) =
                (int64_t (*)(void*, uint32_t, uint64_t, uint64_t))(uintptr_t)g_thunk_wins[idx].wndproc;
            return wproc(hwnd, msg, wp, lp);
        }
    }
    return win_DefWindowProcA(hwnd, msg, wp, lp);
}

static int64_t win_DispatchMessageW(const void* m) {
    return win_DispatchMessageA(m);
}

static int win_PostMessageA(void* hwnd, uint32_t msg, uint64_t wp, uint64_t lp) {
    thunk_post_msg(hwnd, msg, wp, lp);
    return 1;
}

static int win_PostMessageW(void* hwnd, uint32_t msg, uint64_t wp, uint64_t lp) {
    return win_PostMessageA(hwnd, msg, wp, lp);
}

static int64_t win_SendMessageA(void* hwnd, uint32_t msg, uint64_t wp, uint64_t lp) {
    uint64_t hval = (uint64_t)(uintptr_t)hwnd;
    if (hval >= 0x4000ull && hval < 0x4000ull + WIN32_THUNK_MAX_WINS) {
        int idx = (int)(hval - 0x4000ull);
        if (g_thunk_wins[idx].used && g_thunk_wins[idx].wndproc) {
            int64_t (*wproc)(void*, uint32_t, uint64_t, uint64_t) =
                (int64_t (*)(void*, uint32_t, uint64_t, uint64_t))(uintptr_t)g_thunk_wins[idx].wndproc;
            return wproc(hwnd, msg, wp, lp);
        }
    }
    return win_DefWindowProcA(hwnd, msg, wp, lp);
}

static int64_t win_SendMessageW(void* hwnd, uint32_t msg, uint64_t wp, uint64_t lp) {
    return win_SendMessageA(hwnd, msg, wp, lp);
}

static uint64_t win_GetWindowLongPtrA(void* hwnd, int idx) {
    uint64_t hval = (uint64_t)(uintptr_t)hwnd;
    if (hval >= 0x4000ull && hval < 0x4000ull + WIN32_THUNK_MAX_WINS) {
        int s = (int)(hval - 0x4000ull);
        if (g_thunk_wins[s].used) {
            if (idx == -21) return g_thunk_wins[s].user_data;
            if (idx == -4) return (uint64_t)(uintptr_t)g_thunk_wins[s].wndproc;
            if (idx == -16) return (uint64_t)g_thunk_wins[s].style;
            if (idx == -20) return (uint64_t)g_thunk_wins[s].exStyle;
            if (idx == -12) return 0x17u;
        }
    }
    return 0;
}

static uint64_t win_GetWindowLongPtrW(void* hwnd, int idx) { return win_GetWindowLongPtrA(hwnd, idx); }
static uint32_t win_GetWindowLongA(void* hwnd, int idx) { return (uint32_t)win_GetWindowLongPtrA(hwnd, idx); }
static uint32_t win_GetWindowLongW(void* hwnd, int idx) { return (uint32_t)win_GetWindowLongPtrA(hwnd, idx); }

static uint64_t win_SetWindowLongPtrA(void* hwnd, int idx, uint64_t new_val) {
    uint64_t hval = (uint64_t)(uintptr_t)hwnd;
    if (hval >= 0x4000ull && hval < 0x4000ull + WIN32_THUNK_MAX_WINS) {
        int s = (int)(hval - 0x4000ull);
        if (g_thunk_wins[s].used) {
            uint64_t old = 0;
            if (idx == -21) { old = g_thunk_wins[s].user_data; g_thunk_wins[s].user_data = new_val; return old; }
            if (idx == -4) { old = (uint64_t)(uintptr_t)g_thunk_wins[s].wndproc; g_thunk_wins[s].wndproc = (void*)(uintptr_t)new_val; return old; }
            if (idx == -16) { old = (uint64_t)g_thunk_wins[s].style; g_thunk_wins[s].style = (uint32_t)new_val; return old; }
            if (idx == -20) { old = (uint64_t)g_thunk_wins[s].exStyle; g_thunk_wins[s].exStyle = (uint32_t)new_val; return old; }
        }
    }
    return 0;
}

static uint64_t win_SetWindowLongPtrW(void* hwnd, int idx, uint64_t new_val) { return win_SetWindowLongPtrA(hwnd, idx, new_val); }
static uint32_t win_SetWindowLongA(void* hwnd, int idx, uint32_t new_val) { return (uint32_t)win_SetWindowLongPtrA(hwnd, idx, (uint64_t)new_val); }
static uint32_t win_SetWindowLongW(void* hwnd, int idx, uint32_t new_val) { return (uint32_t)win_SetWindowLongPtrA(hwnd, idx, (uint64_t)new_val); }

static int win_GetWindowRect(void* hwnd, int32_t* rect) {
    if (!rect) return 0;
    uint64_t hval = (uint64_t)(uintptr_t)hwnd;
    if (hval >= 0x4000ull && hval < 0x4000ull + WIN32_THUNK_MAX_WINS) {
        int s = (int)(hval - 0x4000ull);
        if (g_thunk_wins[s].used) {
            rect[0] = g_thunk_wins[s].x;
            rect[1] = g_thunk_wins[s].y;
            rect[2] = g_thunk_wins[s].x + g_thunk_wins[s].w;
            rect[3] = g_thunk_wins[s].y + g_thunk_wins[s].h;
            return 1;
        }
    }
    rect[0] = 0; rect[1] = 0; rect[2] = 640; rect[3] = 480;
    return 1;
}

static int win_SetWindowTextA(void* hwnd, const char* str) {
    uint64_t hval = (uint64_t)(uintptr_t)hwnd;
    if (hval >= 0x4000ull && hval < 0x4000ull + WIN32_THUNK_MAX_WINS) {
        int s = (int)(hval - 0x4000ull);
        if (g_thunk_wins[s].used) {
            int k = 0; if (str) while (str[k] && k < 95) { g_thunk_wins[s].title[k] = str[k]; k++; }
            g_thunk_wins[s].title[k] = 0;
            return 1;
        }
    }
    return 0;
}

static int win_SetWindowTextW(void* hwnd, const uint16_t* wstr) {
    char buf[96]; int i = 0;
    if (wstr) while (wstr[i] && i < 95) { buf[i] = (char)(wstr[i] & 0xFF); i++; }
    buf[i] = 0;
    return win_SetWindowTextA(hwnd, buf);
}

static int win_GetWindowTextA(void* hwnd, char* str, int max_count) {
    if (!str || max_count <= 0) return 0;
    uint64_t hval = (uint64_t)(uintptr_t)hwnd;
    if (hval >= 0x4000ull && hval < 0x4000ull + WIN32_THUNK_MAX_WINS) {
        int s = (int)(hval - 0x4000ull);
        if (g_thunk_wins[s].used) {
            int i = 0;
            while (g_thunk_wins[s].title[i] && i < max_count - 1) {
                str[i] = g_thunk_wins[s].title[i];
                i++;
            }
            str[i] = 0;
            return i;
        }
    }
    str[0] = 0;
    return 0;
}

static int win_GetWindowTextW(void* hwnd, uint16_t* wstr, int max_count) {
    if (!wstr || max_count <= 0) return 0;
    char buf[96];
    int n = win_GetWindowTextA(hwnd, buf, (max_count < 96) ? max_count : 96);
    for (int i = 0; i < n; i++) wstr[i] = (uint16_t)(unsigned char)buf[i];
    wstr[n] = 0;
    return n;
}

static int win_GetWindowTextLengthA(void* hwnd) {
    uint64_t hval = (uint64_t)(uintptr_t)hwnd;
    if (hval >= 0x4000ull && hval < 0x4000ull + WIN32_THUNK_MAX_WINS) {
        int s = (int)(hval - 0x4000ull);
        if (g_thunk_wins[s].used) {
            int i = 0;
            while (g_thunk_wins[s].title[i]) i++;
            return i;
        }
    }
    return 0;
}

static int win_GetWindowTextLengthW(void* hwnd) { return win_GetWindowTextLengthA(hwnd); }

static int win_IsWindow(void* hwnd) {
    uint64_t hval = (uint64_t)(uintptr_t)hwnd;
    if (hval >= 0x4000ull && hval < 0x4000ull + WIN32_THUNK_MAX_WINS) {
        int s = (int)(hval - 0x4000ull);
        return g_thunk_wins[s].used ? 1 : 0;
    }
    return 0;
}

static int win_IsWindowVisible(void* hwnd) {
    uint64_t hval = (uint64_t)(uintptr_t)hwnd;
    if (hval >= 0x4000ull && hval < 0x4000ull + WIN32_THUNK_MAX_WINS) {
        int s = (int)(hval - 0x4000ull);
        return (g_thunk_wins[s].used && g_thunk_wins[s].visible) ? 1 : 0;
    }
    return 0;
}

static int win_EnableWindow(void* hwnd, int enable) {
    uint64_t hval = (uint64_t)(uintptr_t)hwnd;
    if (hval >= 0x4000ull && hval < 0x4000ull + WIN32_THUNK_MAX_WINS) {
        int s = (int)(hval - 0x4000ull);
        if (g_thunk_wins[s].used) {
            int prev = g_thunk_wins[s].enabled;
            g_thunk_wins[s].enabled = enable ? 1 : 0;
            return prev ? 0 : 1;
        }
    }
    return 0;
}

static void* g_focused_hwnd = (void*)0x4000ull;
static void* win_SetFocus(void* hwnd) {
    void* prev = g_focused_hwnd;
    if (win_IsWindow(hwnd)) g_focused_hwnd = hwnd;
    return prev;
}

static void* win_GetFocus(void) { return g_focused_hwnd; }
static void* win_GetForegroundWindow(void) { return g_focused_hwnd; }
static int win_SetForegroundWindow(void* hwnd) {
    if (win_IsWindow(hwnd)) { g_focused_hwnd = hwnd; return 1; }
    return 0;
}

static int win_ScreenToClient(void* hwnd, int32_t* pt) {
    if (!pt) return 0;
    uint64_t hval = (uint64_t)(uintptr_t)hwnd;
    if (hval >= 0x4000ull && hval < 0x4000ull + WIN32_THUNK_MAX_WINS) {
        int s = (int)(hval - 0x4000ull);
        if (g_thunk_wins[s].used) {
            pt[0] -= g_thunk_wins[s].x;
            pt[1] -= g_thunk_wins[s].y;
            return 1;
        }
    }
    return 1;
}

static int win_ClientToScreen(void* hwnd, int32_t* pt) {
    if (!pt) return 0;
    uint64_t hval = (uint64_t)(uintptr_t)hwnd;
    if (hval >= 0x4000ull && hval < 0x4000ull + WIN32_THUNK_MAX_WINS) {
        int s = (int)(hval - 0x4000ull);
        if (g_thunk_wins[s].used) {
            pt[0] += g_thunk_wins[s].x;
            pt[1] += g_thunk_wins[s].y;
            return 1;
        }
    }
    return 1;
}

void AMNI_SYSV_ABI amni_win32_set_gui_yield(int enable, void (*yield_cb)(void*), void* ctx) {
    g_interactive_gui = enable;
    g_gui_yield_cb = yield_cb;
    g_gui_yield_ctx = ctx;
}

static void* get_active_window(void) {
    if (win_IsWindow(g_focused_hwnd)) return g_focused_hwnd;
    for (int i = 0; i < WIN32_THUNK_MAX_WINS; i++) {
        if (g_thunk_wins[i].used) {
            return (void*)(uintptr_t)(0x4000ull + (uint64_t)i);
        }
    }
    return 0;
}

int AMNI_SYSV_ABI amni_win32_inject_mouse(uint32_t msg, uint32_t wParam, int32_t x, int32_t y) {
    void* wh = get_active_window();
    if (!wh) return 0;
    uint64_t lp = ((uint64_t)(uint16_t)y << 16) | (uint64_t)(uint16_t)x;
    thunk_post_msg(wh, msg, (uint64_t)wParam, lp);
    return 1;
}

int AMNI_SYSV_ABI amni_win32_inject_key(uint32_t msg, uint32_t vk, uint32_t scancode) {
    void* wh = get_active_window();
    if (!wh) return 0;
    thunk_post_msg(wh, msg, (uint64_t)vk, (uint64_t)scancode);
    return 1;
}

static void* win_BeginPaint(void* hwnd, void* ps) {
    if (ps) {
        uint8_t* p = (uint8_t*)ps;
        for (int i = 0; i < 64; i++) p[i] = 0;
        *(void**)(p + 0) = (void*)0x5000ull;
    }
    return (void*)0x5000ull;
}

static int win_EndPaint(void* hwnd, const void* ps) {
    (void)hwnd; (void)ps;
    return 1;
}

static void* win_GetDC(void* hwnd) { (void)hwnd; return (void*)0x5000ull; }
static int win_ReleaseDC(void* hwnd, void* hdc) { (void)hwnd; (void)hdc; return 1; }

static int win_TextOutA(void* hdc, int x, int y, const char* str, int len) {
    (void)hdc; (void)x; (void)y;
    if (g_write && str && len > 0) {
        g_write(1, str, (uint64_t)len);
        g_write(1, "\n", 1);
    }
    return 1;
}

static int win_TextOutW(void* hdc, int x, int y, const uint16_t* str, int len) {
    (void)hdc; (void)x; (void)y;
    if (g_write && str && len > 0) {
        char buf[256]; int n = 0;
        for (int i = 0; i < len && n < 255; i++) buf[n++] = (char)(str[i] & 0xFF);
        buf[n] = 0;
        g_write(1, buf, (uint64_t)n);
        g_write(1, "\n", 1);
    }
    return 1;
}

static void* win_CreateSolidBrush(uint32_t color) {
    return (void*)(uint64_t)(0x7C000000ull | (color & 0xFFFFFFu));
}

static void* win_CreatePen(int style, int width, uint32_t color) {
    (void)style; (void)width;
    return (void*)(uint64_t)(0x7B000000ull | (color & 0xFFFFFFu));
}

/* Phase 14: memory DCs and real bitmaps. Handles stay clear of window slots
 * (0x4000), the screen DC (0x5000), and colour-tagged pens/brushes. */
#define WIN_BMP_MAX 17
#define WIN_MDC_MAX 17
#define WIN_BMP_TAG 0x7A000000ull
#define WIN_MDC_BASE 0x17170000ull
#define WIN_SCREEN_DC 0x5000ull
#define WIN_BMP_MAX_EDGE 1024

typedef struct {
    int live;
    int stock;
    int32_t w, h;
    uint32_t* px;
} win_bmp_t;

typedef struct {
    int live;
    int bmp;
} win_mdc_t;

static win_bmp_t g_bmps[WIN_BMP_MAX];
static win_mdc_t g_mdcs[WIN_MDC_MAX];
static win_bmp_t g_screen;
static int g_stock_bmp = -1;

static void* bmp_handle(int i) {
    return (void*)(uintptr_t)(WIN_BMP_TAG | (uint32_t)i);
}

static int bmp_index(void* h) {
    uint64_t v = (uint64_t)(uintptr_t)h;
    if ((v & 0xFF000000ull) != WIN_BMP_TAG) return -1;
    uint32_t i = (uint32_t)(v & 0x00FFFFFFu);
    if (i >= WIN_BMP_MAX || !g_bmps[i].live) return -1;
    return (int)i;
}

static int mdc_index(void* h) {
    uint64_t v = (uint64_t)(uintptr_t)h;
    if (v < WIN_MDC_BASE || v >= WIN_MDC_BASE + (uint64_t)WIN_MDC_MAX) return -1;
    int i = (int)(v - WIN_MDC_BASE);
    if (!g_mdcs[i].live) return -1;
    return i;
}

static int bmp_alloc(int32_t w, int32_t h, const void* bits, int bitcount) {
    if (w <= 0 || h <= 0 || w > WIN_BMP_MAX_EDGE || h > WIN_BMP_MAX_EDGE) {
        win_SetLastError(87);
        return -1;
    }
    int slot = -1;
    for (int i = 0; i < WIN_BMP_MAX; i++) if (!g_bmps[i].live) { slot = i; break; }
    if (slot < 0) { win_SetLastError(8); return -1; }
    uint64_t n = (uint64_t)w * (uint64_t)h;
    uint32_t* px = (uint32_t*)xmalloc(n * 4u);
    if (!px) { win_SetLastError(8); return -1; }
    win_memset(px, 0, n * 4u);
    if (bits && bitcount == 32) {
        const uint32_t* src = (const uint32_t*)bits;
        for (uint64_t i = 0; i < n; i++) px[i] = src[i] & 0x00FFFFFFu;
    } else if (bits && bitcount == 24) {
        const uint8_t* src = (const uint8_t*)bits;
        uint32_t stride = ((uint32_t)w * 3u + 3u) & ~3u;
        for (int32_t y = 0; y < h; y++) {
            const uint8_t* row = src + (uint64_t)y * stride;
            for (int32_t x = 0; x < w; x++) {
                uint32_t b = row[x * 3], g = row[x * 3 + 1], r = row[x * 3 + 2];
                px[(uint64_t)y * (uint64_t)w + (uint64_t)x] = r | (g << 8) | (b << 16);
            }
        }
    } else if (bits && bitcount == 1) {
        const uint8_t* src = (const uint8_t*)bits;
        uint32_t stride = (((uint32_t)w + 31u) >> 5) << 2;
        for (int32_t y = 0; y < h; y++) {
            const uint8_t* row = src + (uint64_t)y * stride;
            for (int32_t x = 0; x < w; x++) {
                int on = (row[x >> 3] >> (7 - (x & 7))) & 1;
                px[(uint64_t)y * (uint64_t)w + (uint64_t)x] = on ? 0x00FFFFFFu : 0u;
            }
        }
    }
    g_bmps[slot].live = 1;
    g_bmps[slot].stock = 0;
    g_bmps[slot].w = w;
    g_bmps[slot].h = h;
    g_bmps[slot].px = px;
    win_SetLastError(0);
    return slot;
}

static int bmp_stock(void) {
    if (g_stock_bmp >= 0 && g_bmps[g_stock_bmp].live) return g_stock_bmp;
    int s = bmp_alloc(1, 1, 0, 32);
    if (s < 0) return -1;
    g_bmps[s].stock = 1;
    g_bmps[s].px[0] = 0x00FFFFFFu;
    g_stock_bmp = s;
    return s;
}

static win_bmp_t* dc_surface(void* hdc, int touch_screen) {
    if ((uint64_t)(uintptr_t)hdc == WIN_SCREEN_DC) {
        if (!g_screen.live && touch_screen) {
            /* Match GetSystemMetrics: 1024 by 768. */
            g_screen.w = 1024;
            g_screen.h = 768;
            g_screen.px = (uint32_t*)xmalloc((uint64_t)g_screen.w * (uint64_t)g_screen.h * 4u);
            if (!g_screen.px) return 0;
            win_memset(g_screen.px, 0, (uint64_t)g_screen.w * (uint64_t)g_screen.h * 4u);
            g_screen.live = 1;
            g_screen.stock = 1;
        }
        return g_screen.live ? &g_screen : 0;
    }
    int m = mdc_index(hdc);
    if (m < 0) return 0;
    int b = g_mdcs[m].bmp;
    if (b < 0 || b >= WIN_BMP_MAX || !g_bmps[b].live) return 0;
    return &g_bmps[b];
}

static void* win_CreateCompatibleDC(void* hdc) {
    (void)hdc;
    for (int i = 0; i < WIN_MDC_MAX; i++) {
        if (!g_mdcs[i].live) {
            g_mdcs[i].live = 1;
            g_mdcs[i].bmp = bmp_stock();
            win_SetLastError(0);
            return (void*)(uintptr_t)(WIN_MDC_BASE + (uint64_t)i);
        }
    }
    win_SetLastError(8);
    return 0;
}

static int win_DeleteDC(void* hdc) {
    int m = mdc_index(hdc);
    if (m < 0) return 0;
    g_mdcs[m].live = 0;
    g_mdcs[m].bmp = -1;
    return 1;
}

static void* win_CreateCompatibleBitmap(void* hdc, int w, int h) {
    (void)hdc;
    int s = bmp_alloc(w, h, 0, 32);
    return s < 0 ? 0 : bmp_handle(s);
}

static void* win_CreateBitmap(int w, int h, uint32_t planes, uint32_t bitcount, const void* bits) {
    (void)planes;
    int s = bmp_alloc(w, h, bits, (int)bitcount);
    return s < 0 ? 0 : bmp_handle(s);
}

static void* win_SelectObject(void* hdc, void* obj) {
    int bi = bmp_index(obj);
    int m = mdc_index(hdc);
    if (bi >= 0 && m >= 0) {
        int prev = g_mdcs[m].bmp;
        g_mdcs[m].bmp = bi;
        return prev >= 0 ? bmp_handle(prev) : 0;
    }
    return obj;
}

static int win_DeleteObject(void* obj) {
    int bi = bmp_index(obj);
    if (bi < 0) return 1;
    if (g_bmps[bi].stock) return 0;
    for (int i = 0; i < WIN_MDC_MAX; i++) {
        if (g_mdcs[i].bmp == bi) g_mdcs[i].bmp = g_stock_bmp;
    }
    xfree(g_bmps[bi].px);
    g_bmps[bi].px = 0;
    g_bmps[bi].live = 0;
    g_bmps[bi].stock = 0;
    return 1;
}

static int win_FillRect(void* hdc, const int* rect, void* brush) {
    (void)hdc; (void)rect; (void)brush;
    return 1;
}

static int win_Rectangle(void* hdc, int left, int top, int right, int bottom) {
    (void)hdc; (void)left; (void)top; (void)right; (void)bottom;
    return 1;
}

static int win_Ellipse(void* hdc, int left, int top, int right, int bottom) {
    (void)hdc; (void)left; (void)top; (void)right; (void)bottom;
    return 1;
}

static int win_RoundRect(void* hdc, int left, int top, int right, int bottom, int rw, int rh) {
    (void)hdc; (void)left; (void)top; (void)right; (void)bottom; (void)rw; (void)rh;
    return 1;
}

static int win_MoveToEx(void* hdc, int x, int y, void* prev) {
    (void)hdc; (void)x; (void)y; (void)prev;
    return 1;
}

static int win_LineTo(void* hdc, int x, int y) {
    (void)hdc; (void)x; (void)y;
    return 1;
}

static uint32_t* pix_at(win_bmp_t* b, int x, int y) {
    if (!b || !b->px || x < 0 || y < 0 || x >= b->w || y >= b->h) return 0;
    return &b->px[(uint64_t)y * (uint64_t)b->w + (uint64_t)x];
}

static uint32_t win_GetPixel(void* hdc, int x, int y) {
    uint32_t* p = pix_at(dc_surface(hdc, 1), x, y);
    if (!p) return 0xFFFFFFFFu;
    return *p & 0x00FFFFFFu;
}

static uint32_t win_SetPixel(void* hdc, int x, int y, uint32_t color) {
    uint32_t* p = pix_at(dc_surface(hdc, 1), x, y);
    if (!p) return 0xFFFFFFFFu;
    uint32_t old = *p & 0x00FFFFFFu;
    *p = color & 0x00FFFFFFu;
    return old;
}

static int win_BitBlt(void* dst, int x, int y, int w, int h, void* src, int sx, int sy, uint32_t rop) {
    win_bmp_t* db = dc_surface(dst, 1);
    if (!db || !db->px || w == 0 || h == 0) return 0;
    int need_src = !(rop == 0x00000042u || rop == 0x00FF0062u || rop == 0x00550009u || rop == 0x00F00021u);
    win_bmp_t* sb = 0;
    if (need_src) {
        sb = dc_surface(src, 1);
        if (!sb || !sb->px) return 0;
    }
    if (w < 0) w = -w;
    if (h < 0) h = -h;
    for (int row = 0; row < h; row++) {
        int dy = y + row;
        int syy = sy + row;
        if (dy < 0 || dy >= db->h) continue;
        for (int col = 0; col < w; col++) {
            int dx = x + col;
            if (dx < 0 || dx >= db->w) continue;
            uint32_t* dp = &db->px[(uint64_t)dy * (uint64_t)db->w + (uint64_t)dx];
            uint32_t d = *dp & 0x00FFFFFFu;
            uint32_t s = 0;
            if (need_src) {
                int sxx = sx + col;
                if (syy < 0 || sxx < 0 || syy >= sb->h || sxx >= sb->w) continue;
                s = sb->px[(uint64_t)syy * (uint64_t)sb->w + (uint64_t)sxx] & 0x00FFFFFFu;
            }
            uint32_t n = d;
            if (rop == 0x00CC0020u) n = s;
            else if (rop == 0x00330008u) n = (~s) & 0x00FFFFFFu;
            else if (rop == 0x008800C6u) n = s & d;
            else if (rop == 0x00EE0086u) n = s | d;
            else if (rop == 0x00660046u) n = s ^ d;
            else if (rop == 0x00000042u) n = 0;
            else if (rop == 0x00FF0062u) n = 0x00FFFFFFu;
            else if (rop == 0x00550009u) n = (~d) & 0x00FFFFFFu;
            else if (rop == 0x00F00021u) n = 0;
            else n = s;
            *dp = n;
        }
    }
    return 1;
}

static uint32_t win_SetTextColor(void* hdc, uint32_t color) {
    (void)hdc;
    return color;
}

static int win_SetBkMode(void* hdc, int mode) {
    (void)hdc;
    return mode;
}

static void* win_GetStockObject(int id) {
    return (void*)(uint64_t)(0x7D000000ull | (uint32_t)(id & 0xFF));
}

static int win_SetDIBitsToDevice(void* hdc, int dx, int dy, int w, int h, int sx, int sy,
                                 int sl, int nl, const void* bits, const void* bmi, uint32_t u) {
    (void)hdc; (void)dx; (void)dy; (void)w; (void)h; (void)sx; (void)sy; (void)sl; (void)nl;
    (void)bits; (void)bmi; (void)u;
    return h;
}

static int win_StretchDIBits(void* hdc, int dx, int dy, int dw, int dh, int sx, int sy,
                             int sw, int sh, const void* bits, const void* bmi, uint32_t u, uint32_t rop) {
    (void)hdc; (void)dx; (void)dy; (void)dw; (void)dh; (void)sx; (void)sy; (void)sw; (void)sh;
    (void)bits; (void)bmi; (void)u; (void)rop;
    return dh;
}

static int win_GetClientRect(void* hwnd, int* rect) {
    (void)hwnd;
    if (rect) { rect[0] = 0; rect[1] = 0; rect[2] = 470; rect[3] = 330; }
    return 1;
}

static int win_DestroyWindow(void* hwnd) {
    (void)hwnd;
    return 1;
}

static int win_InvalidateRect(void* hwnd, const void* rect, int erase) {
    (void)hwnd; (void)rect; (void)erase;
    return 1;
}

static void* win_LoadDummy(void* inst, const void* name) {
    (void)inst; (void)name;
    return (void*)0x8000ull;
}

static int win_GetSystemMetrics(int idx) {
    if (idx == 0) return 1024;
    if (idx == 1) return 768;
    return 0;
}

static int win_MessageBoxA(void* hwnd, const char* text, const char* cap, uint32_t type) {
    (void)hwnd; (void)type;
    if (g_write && text) {
        if (cap) { g_write(1, "[MessageBox] ", 13); g_write(1, cap, win_strlen(cap)); g_write(1, ": ", 2); }
        g_write(1, text, win_strlen(text));
        g_write(1, "\n", 1);
    }
    return 1;
}

static int win_MessageBoxW(void* hwnd, const uint16_t* text, const uint16_t* cap, uint32_t type) {
    (void)hwnd; (void)cap; (void)type;
    if (g_write && text) {
        char buf[256]; int n = 0;
        while (text[n] && n < 255) { buf[n] = (char)(text[n] & 0xFF); n++; }
        buf[n] = 0;
        g_write(1, buf, (uint64_t)n);
        g_write(1, "\n", 1);
    }
    return 1;
}

/* =========================================================================
 * Phase 12: Win32 Clipboard Subsystem, GDI Text Metrics & Window Placement
 * ========================================================================= */

#define WIN_CF_TEXT             1
#define WIN_CF_BITMAP           2
#define WIN_CF_UNICODETEXT      13
#define WIN_CF_HDROP            15

#define WIN_CLIPBOARD_BUF_SIZE  4096

typedef struct {
    int is_open;
    void* h_owner;
    int has_text;
    int has_unitext;
    char text[WIN_CLIPBOARD_BUF_SIZE];
    uint16_t unitext[WIN_CLIPBOARD_BUF_SIZE];
    uint32_t custom_format;
    char custom_name[64];
} win_clipboard_t;

static win_clipboard_t g_clipboard;

static int win_OpenClipboard(void* hwnd) {
    g_clipboard.is_open = 1;
    g_clipboard.h_owner = hwnd;
    return 1;
}

static int win_CloseClipboard(void) {
    g_clipboard.is_open = 0;
    return 1;
}

static int win_EmptyClipboard(void) {
    g_clipboard.has_text = 0;
    g_clipboard.has_unitext = 0;
    g_clipboard.text[0] = 0;
    g_clipboard.unitext[0] = 0;
    g_clipboard.custom_format = 0;
    g_clipboard.custom_name[0] = 0;
    return 1;
}

static void* win_SetClipboardData(uint32_t uFormat, void* hMem) {
    if (!hMem) return 0;
    if (uFormat == WIN_CF_TEXT) {
        const char* src = (const char*)hMem;
        int i = 0;
        while (src[i] && i < WIN_CLIPBOARD_BUF_SIZE - 1) {
            g_clipboard.text[i] = src[i];
            i++;
        }
        g_clipboard.text[i] = 0;
        g_clipboard.has_text = 1;

        /* Cross-synthesize UTF-16 companion format */
        int j = 0;
        while (g_clipboard.text[j] && j < WIN_CLIPBOARD_BUF_SIZE - 1) {
            g_clipboard.unitext[j] = (uint16_t)(uint8_t)g_clipboard.text[j];
            j++;
        }
        g_clipboard.unitext[j] = 0;
        g_clipboard.has_unitext = 1;
        return hMem;
    } else if (uFormat == WIN_CF_UNICODETEXT) {
        const uint16_t* src = (const uint16_t*)hMem;
        int i = 0;
        while (src[i] && i < WIN_CLIPBOARD_BUF_SIZE - 1) {
            g_clipboard.unitext[i] = src[i];
            i++;
        }
        g_clipboard.unitext[i] = 0;
        g_clipboard.has_unitext = 1;

        /* Cross-synthesize ANSI companion format */
        int j = 0;
        while (g_clipboard.unitext[j] && j < WIN_CLIPBOARD_BUF_SIZE - 1) {
            uint16_t w = g_clipboard.unitext[j];
            g_clipboard.text[j] = (w < 128) ? (char)w : '?';
            j++;
        }
        g_clipboard.text[j] = 0;
        g_clipboard.has_text = 1;
        return hMem;
    } else {
        /* Generic / custom format payload */
        g_clipboard.custom_format = uFormat;
        const char* src = (const char*)hMem;
        int i = 0;
        while (src[i] && i < WIN_CLIPBOARD_BUF_SIZE - 1) {
            g_clipboard.text[i] = src[i];
            i++;
        }
        g_clipboard.text[i] = 0;
        g_clipboard.has_text = 1;
        return hMem;
    }
}

static void* win_GetClipboardData(uint32_t uFormat) {
    if (uFormat == WIN_CF_TEXT) {
        return g_clipboard.has_text ? (void*)g_clipboard.text : 0;
    } else if (uFormat == WIN_CF_UNICODETEXT) {
        return g_clipboard.has_unitext ? (void*)g_clipboard.unitext : 0;
    } else if (uFormat != 0 && uFormat == g_clipboard.custom_format) {
        return g_clipboard.has_text ? (void*)g_clipboard.text : 0;
    }
    return 0;
}

static int win_IsClipboardFormatAvailable(uint32_t uFormat) {
    if (uFormat == WIN_CF_TEXT && g_clipboard.has_text) return 1;
    if (uFormat == WIN_CF_UNICODETEXT && g_clipboard.has_unitext) return 1;
    if (uFormat != 0 && uFormat == g_clipboard.custom_format) return 1;
    return 0;
}

static uint32_t win_EnumClipboardFormats(uint32_t uFormat) {
    if (uFormat == 0) {
        if (g_clipboard.has_text) return WIN_CF_TEXT;
        if (g_clipboard.has_unitext) return WIN_CF_UNICODETEXT;
        if (g_clipboard.custom_format) return g_clipboard.custom_format;
        return 0;
    }
    if (uFormat == WIN_CF_TEXT) {
        if (g_clipboard.has_unitext) return WIN_CF_UNICODETEXT;
        if (g_clipboard.custom_format) return g_clipboard.custom_format;
        return 0;
    }
    if (uFormat == WIN_CF_UNICODETEXT) {
        if (g_clipboard.custom_format) return g_clipboard.custom_format;
        return 0;
    }
    return 0;
}

static uint32_t win_RegisterClipboardFormatA(const char* lpszFormat) {
    if (!lpszFormat) return 0;
    uint32_t h = win_fnv1a(lpszFormat);
    uint32_t fmt = 0xC000u | (h & 0x3FFFu);
    int i = 0;
    while (lpszFormat[i] && i < 63) {
        g_clipboard.custom_name[i] = lpszFormat[i];
        i++;
    }
    g_clipboard.custom_name[i] = 0;
    g_clipboard.custom_format = fmt;
    return fmt;
}

static uint32_t win_RegisterClipboardFormatW(const uint16_t* lpszFormat) {
    if (!lpszFormat) return 0;
    char buf[64]; int i = 0;
    while (lpszFormat[i] && i < 63) {
        buf[i] = (char)(lpszFormat[i] & 0xFF);
        i++;
    }
    buf[i] = 0;
    return win_RegisterClipboardFormatA(buf);
}

/* GDI Text Measurement */
typedef struct {
    int32_t tmHeight;
    int32_t tmAscent;
    int32_t tmDescent;
    int32_t tmInternalLeading;
    int32_t tmExternalLeading;
    int32_t tmAveCharWidth;
    int32_t tmMaxCharWidth;
    int32_t tmWeight;
    int32_t tmOverhang;
    int32_t tmDigitizedAspectX;
    int32_t tmDigitizedAspectY;
    uint8_t tmFirstChar;
    uint8_t tmLastChar;
    uint8_t tmDefaultChar;
    uint8_t tmBreakChar;
    uint8_t tmItalic;
    uint8_t tmUnderlined;
    uint8_t tmStruckOut;
    uint8_t tmPitchAndFamily;
    uint8_t tmCharSet;
} win_textmetric_a_t;

typedef struct {
    int32_t tmHeight;
    int32_t tmAscent;
    int32_t tmDescent;
    int32_t tmInternalLeading;
    int32_t tmExternalLeading;
    int32_t tmAveCharWidth;
    int32_t tmMaxCharWidth;
    int32_t tmWeight;
    int32_t tmOverhang;
    int32_t tmDigitizedAspectX;
    int32_t tmDigitizedAspectY;
    uint16_t tmFirstChar;
    uint16_t tmLastChar;
    uint16_t tmDefaultChar;
    uint16_t tmBreakChar;
    uint8_t tmItalic;
    uint8_t tmUnderlined;
    uint8_t tmStruckOut;
    uint8_t tmPitchAndFamily;
    uint8_t tmCharSet;
} win_textmetric_w_t;

static int win_GetTextMetricsA(void* hdc, win_textmetric_a_t* tm) {
    (void)hdc;
    if (!tm) return 0;
    tm->tmHeight = 16;
    tm->tmAscent = 13;
    tm->tmDescent = 3;
    tm->tmInternalLeading = 0;
    tm->tmExternalLeading = 0;
    tm->tmAveCharWidth = 8;
    tm->tmMaxCharWidth = 16;
    tm->tmWeight = 400;
    tm->tmOverhang = 0;
    tm->tmDigitizedAspectX = 96;
    tm->tmDigitizedAspectY = 96;
    tm->tmFirstChar = 32;
    tm->tmLastChar = 126;
    tm->tmDefaultChar = '?';
    tm->tmBreakChar = ' ';
    tm->tmItalic = 0;
    tm->tmUnderlined = 0;
    tm->tmStruckOut = 0;
    tm->tmPitchAndFamily = 2; /* TMPF_VARIABLE */
    tm->tmCharSet = 0;        /* ANSI_CHARSET */
    return 1;
}

static int win_GetTextMetricsW(void* hdc, win_textmetric_w_t* tm) {
    (void)hdc;
    if (!tm) return 0;
    tm->tmHeight = 16;
    tm->tmAscent = 13;
    tm->tmDescent = 3;
    tm->tmInternalLeading = 0;
    tm->tmExternalLeading = 0;
    tm->tmAveCharWidth = 8;
    tm->tmMaxCharWidth = 16;
    tm->tmWeight = 400;
    tm->tmOverhang = 0;
    tm->tmDigitizedAspectX = 96;
    tm->tmDigitizedAspectY = 96;
    tm->tmFirstChar = 32;
    tm->tmLastChar = 0xFFFF;
    tm->tmDefaultChar = '?';
    tm->tmBreakChar = ' ';
    tm->tmItalic = 0;
    tm->tmUnderlined = 0;
    tm->tmStruckOut = 0;
    tm->tmPitchAndFamily = 2;
    tm->tmCharSet = 1;        /* DEFAULT_CHARSET */
    return 1;
}

typedef struct {
    int32_t cx;
    int32_t cy;
} win_size_t;

static int win_GetTextExtentPoint32A(void* hdc, const char* str, int c, win_size_t* sz) {
    (void)hdc;
    if (!sz) return 0;
    if (c < 0 && str) c = (int)win_strlen(str);
    sz->cx = (c > 0) ? (c * 8) : 0;
    sz->cy = 16;
    return 1;
}

static int win_GetTextExtentPoint32W(void* hdc, const uint16_t* str, int c, win_size_t* sz) {
    (void)hdc;
    if (!sz) return 0;
    if (c < 0 && str) {
        int len = 0;
        while (str[len]) len++;
        c = len;
    }
    sz->cx = (c > 0) ? (c * 8) : 0;
    sz->cy = 16;
    return 1;
}

#define WIN_DT_CENTER       0x00000001
#define WIN_DT_RIGHT        0x00000002
#define WIN_DT_VCENTER      0x00000004
#define WIN_DT_BOTTOM       0x00000008
#define WIN_DT_WORDBREAK    0x00000010
#define WIN_DT_SINGLELINE   0x00000020
#define WIN_DT_CALCRECT     0x00000400

typedef struct {
    int32_t left;
    int32_t top;
    int32_t right;
    int32_t bottom;
} win_rect_t;

static int win_DrawTextA(void* hdc, const char* str, int cchText, win_rect_t* lprc, uint32_t format) {
    if (!str) return 0;
    int len = cchText;
    if (len < 0) len = (int)win_strlen(str);

    int line_count = 1;
    int max_line_len = 0;
    int cur_line_len = 0;
    for (int i = 0; i < len; i++) {
        if (str[i] == '\n') {
            line_count++;
            if (cur_line_len > max_line_len) max_line_len = cur_line_len;
            cur_line_len = 0;
        } else {
            cur_line_len++;
        }
    }
    if (cur_line_len > max_line_len) max_line_len = cur_line_len;

    int text_w = max_line_len * 8;
    int text_h = line_count * 16;

    if (format & WIN_DT_CALCRECT) {
        if (lprc) {
            lprc->right = lprc->left + text_w;
            lprc->bottom = lprc->top + text_h;
        }
        return text_h;
    }

    /* Renders text */
    if (g_write && len > 0) {
        g_write(1, str, (uint64_t)len);
        g_write(1, "\n", 1);
    }
    (void)hdc;
    return text_h;
}

static int win_DrawTextW(void* hdc, const uint16_t* str, int cchText, win_rect_t* lprc, uint32_t format) {
    if (!str) return 0;
    char buf[512];
    int len = cchText;
    if (len < 0) {
        int cnt = 0;
        while (str[cnt] && cnt < 511) { buf[cnt] = (char)(str[cnt] & 0xFF); cnt++; }
        buf[cnt] = 0;
        len = cnt;
    } else {
        int cnt = (len < 511) ? len : 511;
        for (int i = 0; i < cnt; i++) buf[i] = (char)(str[i] & 0xFF);
        buf[cnt] = 0;
        len = cnt;
    }
    return win_DrawTextA(hdc, buf, len, lprc, format);
}

/* Window Placement Subsystem */
static thunk_win_t* thunk_win_get(void* hwnd) {
    uint64_t val = (uint64_t)(uintptr_t)hwnd;
    if (val >= 0x4000ull && val < 0x4000ull + WIN32_THUNK_MAX_WINS) {
        int s = (int)(val - 0x4000ull);
        if (g_thunk_wins[s].used) return &g_thunk_wins[s];
    }
    return 0;
}

#define WIN_SWP_NOSIZE          0x0001
#define WIN_SWP_NOMOVE          0x0002
#define WIN_SWP_NOZORDER        0x0004
#define WIN_SWP_NOREDRAW        0x0008
#define WIN_SWP_NOACTIVATE      0x0010
#define WIN_SWP_FRAMECHANGED    0x0020
#define WIN_SWP_SHOWWINDOW      0x0040
#define WIN_SWP_HIDEWINDOW      0x0080

static int win_SetWindowPos(void* hwnd, void* insert_after, int x, int y, int cx, int cy, uint32_t flags) {
    (void)insert_after;
    thunk_win_t* w = thunk_win_get(hwnd);
    if (!w) return 0;

    if (!(flags & WIN_SWP_NOMOVE)) {
        w->x = x;
        w->y = y;
    }
    if (!(flags & WIN_SWP_NOSIZE)) {
        w->w = cx;
        w->h = cy;
    }
    if (flags & WIN_SWP_SHOWWINDOW) {
        w->visible = 1;
    }
    if (flags & WIN_SWP_HIDEWINDOW) {
        w->visible = 0;
    }
    return 1;
}

static int win_MoveWindow(void* hwnd, int x, int y, int w, int h, int repaint) {
    thunk_win_t* win = thunk_win_get(hwnd);
    if (!win) return 0;
    win->x = x;
    win->y = y;
    win->w = w;
    win->h = h;
    if (repaint) win->painted = 0;
    return 1;
}

typedef struct {
    int32_t x;
    int32_t y;
} win_point_t;

typedef struct {
    uint32_t length;
    uint32_t flags;
    uint32_t showCmd;
    win_point_t ptMinPosition;
    win_point_t ptMaxPosition;
    win_rect_t rcNormalPosition;
} win_windowplacement_t;

static int win_GetWindowPlacement(void* hwnd, win_windowplacement_t* wp) {
    if (!wp) return 0;
    thunk_win_t* w = thunk_win_get(hwnd);
    if (!w) return 0;
    wp->flags = 0;
    wp->showCmd = w->visible ? 1 : 0; /* SW_SHOWNORMAL = 1, SW_HIDE = 0 */
    wp->ptMinPosition.x = -1;
    wp->ptMinPosition.y = -1;
    wp->ptMaxPosition.x = -1;
    wp->ptMaxPosition.y = -1;
    wp->rcNormalPosition.left = w->x;
    wp->rcNormalPosition.top = w->y;
    wp->rcNormalPosition.right = w->x + w->w;
    wp->rcNormalPosition.bottom = w->y + w->h;
    return 1;
}

static int win_SetWindowPlacement(void* hwnd, const win_windowplacement_t* wp) {
    if (!wp) return 0;
    thunk_win_t* w = thunk_win_get(hwnd);
    if (!w) return 0;
    w->x = wp->rcNormalPosition.left;
    w->y = wp->rcNormalPosition.top;
    w->w = wp->rcNormalPosition.right - wp->rcNormalPosition.left;
    w->h = wp->rcNormalPosition.bottom - wp->rcNormalPosition.top;
    w->visible = (wp->showCmd == 0) ? 0 : 1;
    return 1;
}

/* Win32 Timer Subsystem */
#define WIN_MAX_TIMERS 16

typedef struct {
    int active;
    void* hwnd;
    uint64_t id;
    uint32_t elapse;
    void* proc;
    uint64_t last_tick;
} win_timer_t;

static win_timer_t g_timers[WIN_MAX_TIMERS];
static uint64_t g_timer_seq = 0x1000;

static uint64_t win_SetTimer(void* hwnd, uint64_t id, uint32_t elapse, void* proc) {
    int slot = -1;
    if (id != 0) {
        for (int i = 0; i < WIN_MAX_TIMERS; i++) {
            if (g_timers[i].active && g_timers[i].hwnd == hwnd && g_timers[i].id == id) {
                slot = i;
                break;
            }
        }
    }
    if (slot < 0) {
        for (int i = 0; i < WIN_MAX_TIMERS; i++) {
            if (!g_timers[i].active) {
                slot = i;
                break;
            }
        }
    }
    if (slot < 0) return 0;

    uint64_t timer_id = id ? id : (++g_timer_seq);
    g_timers[slot].active = 1;
    g_timers[slot].hwnd = hwnd;
    g_timers[slot].id = timer_id;
    g_timers[slot].elapse = elapse;
    g_timers[slot].proc = proc;
    g_timers[slot].last_tick = (uint64_t)win_GetTickCount();
    return timer_id;
}

static int win_KillTimer(void* hwnd, uint64_t id) {
    for (int i = 0; i < WIN_MAX_TIMERS; i++) {
        if (g_timers[i].active && g_timers[i].hwnd == hwnd && g_timers[i].id == id) {
            g_timers[i].active = 0;
            return 1;
        }
    }
    return 0;
}

/* =========================================================================
 * Phase 4: In-RAM Registry Hive & System Telemetry Subsystem
 * ========================================================================= */


#define REG_MAX_KEYS 64
#define REG_MAX_VALS 128
#define REG_KEY_NAME_MAX 128
#define REG_VAL_NAME_MAX 64
#define REG_VAL_DATA_MAX 256

#define REG_NONE                0
#define REG_SZ                  1
#define REG_EXPAND_SZ           2
#define REG_BINARY              3
#define REG_DWORD               4
#define REG_DWORD_LITTLE_ENDIAN 4
#define REG_DWORD_BIG_ENDIAN    5
#define REG_LINK                6
#define REG_MULTI_SZ            7
#define REG_QWORD               11

#define REG_CREATED_NEW_KEY     1
#define REG_OPENED_EXISTING_KEY 2

#define ERROR_SUCCESS           0
#define ERROR_FILE_NOT_FOUND    2
#define ERROR_ACCESS_DENIED     5
#define ERROR_INVALID_HANDLE    6
#define ERROR_INVALID_PARAMETER 87
#define ERROR_MORE_DATA         234
#define ERROR_NO_MORE_ITEMS     259

typedef struct {
    char path[REG_KEY_NAME_MAX];
    int in_use;
} amni_reg_key_t;

typedef struct {
    uint32_t key_idx;
    char name[REG_VAL_NAME_MAX];
    uint32_t type;
    uint32_t size;
    uint8_t data[REG_VAL_DATA_MAX];
    int in_use;
} amni_reg_val_t;

static amni_reg_key_t g_reg_keys[REG_MAX_KEYS];
static amni_reg_val_t g_reg_vals[REG_MAX_VALS];
static int g_reg_inited = 0;

static int reg_stricmp(const char* a, const char* b) {
    if (!a || !b) return (a == b) ? 0 : (a ? 1 : -1);
    uint32_t i = 0;
    while (a[i] && b[i]) {
        char ca = a[i]; if (ca >= 'A' && ca <= 'Z') ca = (char)(ca + 32);
        char cb = b[i]; if (cb >= 'A' && cb <= 'Z') cb = (char)(cb + 32);
        if (ca != cb) return (unsigned char)ca - (unsigned char)cb;
        i++;
    }
    return (unsigned char)a[i] - (unsigned char)b[i];
}

static int reg_strnicmp(const char* a, const char* b, uint32_t n) {
    if (!a || !b) return (a == b) ? 0 : (a ? 1 : -1);
    for (uint32_t i = 0; i < n; i++) {
        char ca = a[i]; if (ca >= 'A' && ca <= 'Z') ca = (char)(ca + 32);
        char cb = b[i]; if (cb >= 'A' && cb <= 'Z') cb = (char)(cb + 32);
        if (ca != cb || !ca) return (unsigned char)ca - (unsigned char)cb;
    }
    return 0;
}

static void reg_w2a(const uint16_t* w, char* a, uint32_t max) {
    uint32_t i = 0;
    if (w) {
        while (w[i] && i + 1 < max) {
            a[i] = (char)(w[i] & 0x7F);
            i++;
        }
    }
    a[i] = 0;
}

static void reg_a2w(const char* a, uint16_t* w, uint32_t max) {
    uint32_t i = 0;
    if (a) {
        while (a[i] && i + 1 < max) {
            w[i] = (uint16_t)(unsigned char)a[i];
            i++;
        }
    }
    w[i] = 0;
}

static int reg_get_path_for_hkey(void* hKey, char* out_path, uint32_t maxlen) {
    uint64_t v = (uint64_t)(uintptr_t)hKey;
    uint32_t u = (uint32_t)v;
    if (u == 0x80000000u) { win_strncpy(out_path, "HKCR", maxlen); return 2; }
    if (u == 0x80000001u) { win_strncpy(out_path, "HKCU", maxlen); return 1; }
    if (u == 0x80000002u) { win_strncpy(out_path, "HKLM", maxlen); return 0; }
    if (u == 0x80000003u) { win_strncpy(out_path, "HKU",  maxlen); return 3; }
    if (u == 0x80000005u) { win_strncpy(out_path, "HKCC", maxlen); return 4; }
    if ((u & 0xFFFF0000u) == 0x80010000u) {
        uint32_t idx = u & 0xFFFFu;
        if (idx < REG_MAX_KEYS && g_reg_keys[idx].in_use) {
            win_strncpy(out_path, g_reg_keys[idx].path, maxlen);
            return (int)idx;
        }
    }
    return -1;
}

static int reg_hkey_to_idx(void* hKey) {
    uint32_t u = (uint32_t)(uintptr_t)hKey;
    if (u == 0x80000000u) return 2;
    if (u == 0x80000001u) return 1;
    if (u == 0x80000002u) return 0;
    if (u == 0x80000003u) return 3;
    if (u == 0x80000005u) return 4;
    if ((u & 0xFFFF0000u) == 0x80010000u) {
        uint32_t idx = u & 0xFFFFu;
        if (idx < REG_MAX_KEYS && g_reg_keys[idx].in_use) return (int)idx;
    }
    return -1;
}

static void reg_resolve_path(void* hKey, const char* subKey, char* out_path, uint32_t maxlen) {
    char base[REG_KEY_NAME_MAX];
    base[0] = 0;
    reg_get_path_for_hkey(hKey, base, sizeof(base));

    if (!subKey || !subKey[0]) {
        win_strncpy(out_path, base, maxlen);
        return;
    }

    if (reg_strnicmp(subKey, "HKEY_LOCAL_MACHINE\\", 19) == 0) {
        win_strncpy(out_path, "HKLM\\", maxlen);
        win_strncat(out_path, subKey + 19, maxlen - win_strlen(out_path) - 1);
        return;
    }
    if (reg_strnicmp(subKey, "HKEY_CURRENT_USER\\", 18) == 0) {
        win_strncpy(out_path, "HKCU\\", maxlen);
        win_strncat(out_path, subKey + 18, maxlen - win_strlen(out_path) - 1);
        return;
    }
    if (reg_strnicmp(subKey, "HKEY_CLASSES_ROOT\\", 18) == 0) {
        win_strncpy(out_path, "HKCR\\", maxlen);
        win_strncat(out_path, subKey + 18, maxlen - win_strlen(out_path) - 1);
        return;
    }
    if (reg_strnicmp(subKey, "HKLM\\", 5) == 0 || reg_strnicmp(subKey, "HKCU\\", 5) == 0 ||
        reg_strnicmp(subKey, "HKCR\\", 5) == 0 || reg_strnicmp(subKey, "HKU\\", 4) == 0) {
        win_strncpy(out_path, subKey, maxlen);
        return;
    }

    while (*subKey == '\\') subKey++;
    if (!base[0]) {
        win_strncpy(out_path, subKey, maxlen);
    } else {
        win_strncpy(out_path, base, maxlen);
        uint32_t l = (uint32_t)win_strlen(out_path);
        if (l && out_path[l - 1] != '\\' && l + 1 < maxlen) {
            out_path[l] = '\\';
            out_path[l + 1] = 0;
        }
        win_strncat(out_path, subKey, maxlen - win_strlen(out_path) - 1);
    }
}

static int reg_set_val_raw(uint32_t key_idx, const char* val_name, uint32_t type, const void* data, uint32_t size) {
    if (size > REG_VAL_DATA_MAX) size = REG_VAL_DATA_MAX;
    const char* vn = val_name ? val_name : "";
    for (int i = 0; i < REG_MAX_VALS; i++) {
        if (g_reg_vals[i].in_use && g_reg_vals[i].key_idx == key_idx && reg_stricmp(g_reg_vals[i].name, vn) == 0) {
            g_reg_vals[i].type = type;
            g_reg_vals[i].size = size;
            if (size && data) win_memcpy(g_reg_vals[i].data, data, size);
            return 0;
        }
    }
    for (int i = 0; i < REG_MAX_VALS; i++) {
        if (!g_reg_vals[i].in_use) {
            g_reg_vals[i].in_use = 1;
            g_reg_vals[i].key_idx = key_idx;
            win_strncpy(g_reg_vals[i].name, vn, REG_VAL_NAME_MAX);
            g_reg_vals[i].type = type;
            g_reg_vals[i].size = size;
            if (size && data) win_memcpy(g_reg_vals[i].data, data, size);
            return 0;
        }
    }
    return -1;
}

static int reg_set_str(uint32_t key_idx, const char* val_name, const char* str) {
    uint16_t wbuf[REG_VAL_DATA_MAX / 2];
    uint32_t len = 0;
    while (str[len] && len + 1 < (REG_VAL_DATA_MAX / 2)) {
        wbuf[len] = (uint16_t)(unsigned char)str[len];
        len++;
    }
    wbuf[len++] = 0;
    return reg_set_val_raw(key_idx, val_name, REG_SZ, wbuf, len * 2);
}

static int reg_set_dword(uint32_t key_idx, const char* val_name, uint32_t val) {
    return reg_set_val_raw(key_idx, val_name, REG_DWORD, &val, 4);
}

static uint32_t reg_create_key_internal(const char* path) {
    for (uint32_t i = 0; i < REG_MAX_KEYS; i++) {
        if (g_reg_keys[i].in_use && reg_stricmp(g_reg_keys[i].path, path) == 0) return i;
    }
    for (uint32_t i = 0; i < REG_MAX_KEYS; i++) {
        if (!g_reg_keys[i].in_use) {
            g_reg_keys[i].in_use = 1;
            win_strncpy(g_reg_keys[i].path, path, REG_KEY_NAME_MAX);
            return i;
        }
    }
    return 0;
}

static void reg_init_if_needed(void) {
    if (g_reg_inited) return;
    g_reg_inited = 1;
    win_memset(g_reg_keys, 0, sizeof(g_reg_keys));
    win_memset(g_reg_vals, 0, sizeof(g_reg_vals));

    g_reg_keys[0].in_use = 1; win_strncpy(g_reg_keys[0].path, "HKLM", REG_KEY_NAME_MAX);
    g_reg_keys[1].in_use = 1; win_strncpy(g_reg_keys[1].path, "HKCU", REG_KEY_NAME_MAX);
    g_reg_keys[2].in_use = 1; win_strncpy(g_reg_keys[2].path, "HKCR", REG_KEY_NAME_MAX);
    g_reg_keys[3].in_use = 1; win_strncpy(g_reg_keys[3].path, "HKU",  REG_KEY_NAME_MAX);
    g_reg_keys[4].in_use = 1; win_strncpy(g_reg_keys[4].path, "HKCC", REG_KEY_NAME_MAX);

    uint32_t k_cv = reg_create_key_internal("HKLM\\SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion");
    reg_set_str(k_cv, "ProductName", "Amni-Core OS");
    reg_set_str(k_cv, "CurrentVersion", "10.0");
    reg_set_str(k_cv, "CurrentBuild", "19045");
    reg_set_str(k_cv, "CurrentBuildNumber", "19045");
    reg_set_str(k_cv, "ReleaseId", "22H2");
    reg_set_str(k_cv, "DisplayVersion", "22H2");
    reg_set_str(k_cv, "SystemRoot", "C:\\Windows");
    reg_set_str(k_cv, "EditionID", "Professional");
    reg_set_str(k_cv, "InstallationType", "Client");

    uint32_t k_cpu = reg_create_key_internal("HKLM\\HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0");
    reg_set_str(k_cpu, "ProcessorNameString", "Amni Septidecimal Core Processor");
    reg_set_str(k_cpu, "VendorIdentifier", "AuthenticAMD");
    reg_set_str(k_cpu, "Identifier", "AMD64 Family 25 Model 33 Stepping 0");
    reg_set_dword(k_cpu, "~MHz", 3200);

    uint32_t k_amni = reg_create_key_internal("HKCU\\Software\\Amni");
    reg_set_dword(k_amni, "Base", 17);
    reg_set_str(k_amni, "Identity", "Septidecimal");
    reg_set_dword(k_amni, "Prime", 337);

    uint32_t k_env = reg_create_key_internal("HKLM\\SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Environment");
    reg_set_str(k_env, "OS", "Windows_NT");
    reg_set_str(k_env, "PROCESSOR_ARCHITECTURE", "AMD64");
}

static long win_RegOpenKeyExA(void* hKey, const char* lpSubKey, uint32_t ulOptions, uint32_t samDesired, void* phkResult) {
    (void)ulOptions; (void)samDesired;
    reg_init_if_needed();
    if (!phkResult) return ERROR_INVALID_PARAMETER;
    *(void**)phkResult = 0;

    char target[REG_KEY_NAME_MAX];
    reg_resolve_path(hKey, lpSubKey, target, sizeof(target));

    for (uint32_t i = 0; i < REG_MAX_KEYS; i++) {
        if (g_reg_keys[i].in_use && reg_stricmp(g_reg_keys[i].path, target) == 0) {
            *(void**)phkResult = (void*)(uintptr_t)(0x80010000u + i);
            return ERROR_SUCCESS;
        }
    }
    return ERROR_FILE_NOT_FOUND;
}

static long win_RegOpenKeyExW(void* hKey, const uint16_t* lpSubKey, uint32_t ulOptions, uint32_t samDesired, void* phkResult) {
    char subA[REG_KEY_NAME_MAX];
    reg_w2a(lpSubKey, subA, sizeof(subA));
    return win_RegOpenKeyExA(hKey, subA, ulOptions, samDesired, phkResult);
}

static long win_RegOpenKeyA(void* hKey, const char* lpSubKey, void* phkResult) {
    return win_RegOpenKeyExA(hKey, lpSubKey, 0, 0, phkResult);
}

static long win_RegOpenKeyW(void* hKey, const uint16_t* lpSubKey, void* phkResult) {
    return win_RegOpenKeyExW(hKey, lpSubKey, 0, 0, phkResult);
}

static long win_RegCreateKeyExA(void* hKey, const char* lpSubKey, uint32_t Reserved, char* lpClass, uint32_t dwOptions, uint32_t samDesired, void* lpSecurityAttributes, void* phkResult, uint32_t* lpdwDisposition) {
    (void)Reserved; (void)lpClass; (void)dwOptions; (void)samDesired; (void)lpSecurityAttributes;
    reg_init_if_needed();
    if (!phkResult) return ERROR_INVALID_PARAMETER;
    *(void**)phkResult = 0;

    char target[REG_KEY_NAME_MAX];
    reg_resolve_path(hKey, lpSubKey, target, sizeof(target));

    for (uint32_t i = 0; i < REG_MAX_KEYS; i++) {
        if (g_reg_keys[i].in_use && reg_stricmp(g_reg_keys[i].path, target) == 0) {
            *(void**)phkResult = (void*)(uintptr_t)(0x80010000u + i);
            if (lpdwDisposition) *lpdwDisposition = REG_OPENED_EXISTING_KEY;
            return ERROR_SUCCESS;
        }
    }
    for (uint32_t i = 0; i < REG_MAX_KEYS; i++) {
        if (!g_reg_keys[i].in_use) {
            g_reg_keys[i].in_use = 1;
            win_strncpy(g_reg_keys[i].path, target, REG_KEY_NAME_MAX);
            *(void**)phkResult = (void*)(uintptr_t)(0x80010000u + i);
            if (lpdwDisposition) *lpdwDisposition = REG_CREATED_NEW_KEY;
            return ERROR_SUCCESS;
        }
    }
    return ERROR_ACCESS_DENIED;
}

static long win_RegCreateKeyExW(void* hKey, const uint16_t* lpSubKey, uint32_t Reserved, void* lpClass, uint32_t dwOptions, uint32_t samDesired, void* lpSecurityAttributes, void* phkResult, uint32_t* lpdwDisposition) {
    char subA[REG_KEY_NAME_MAX];
    reg_w2a(lpSubKey, subA, sizeof(subA));
    return win_RegCreateKeyExA(hKey, subA, Reserved, (char*)lpClass, dwOptions, samDesired, lpSecurityAttributes, phkResult, lpdwDisposition);
}

static long win_RegCreateKeyA(void* hKey, const char* lpSubKey, void* phkResult) {
    return win_RegCreateKeyExA(hKey, lpSubKey, 0, 0, 0, 0, 0, phkResult, 0);
}

static long win_RegCreateKeyW(void* hKey, const uint16_t* lpSubKey, void* phkResult) {
    return win_RegCreateKeyExW(hKey, lpSubKey, 0, 0, 0, 0, 0, phkResult, 0);
}

static long win_RegQueryValueExA(void* hKey, const char* lpValueName, uint32_t* lpReserved, uint32_t* lpType, uint8_t* lpData, uint32_t* lpcbData) {
    (void)lpReserved;
    reg_init_if_needed();
    int k_idx = reg_hkey_to_idx(hKey);
    if (k_idx < 0) return ERROR_INVALID_HANDLE;

    const char* vn = lpValueName ? lpValueName : "";
    for (int i = 0; i < REG_MAX_VALS; i++) {
        if (g_reg_vals[i].in_use && g_reg_vals[i].key_idx == (uint32_t)k_idx && reg_stricmp(g_reg_vals[i].name, vn) == 0) {
            amni_reg_val_t* val = &g_reg_vals[i];
            if (lpType) *lpType = val->type;

            if (val->type == REG_SZ || val->type == REG_EXPAND_SZ) {
                uint32_t wchars = val->size / 2;
                uint32_t req_bytes = wchars ? wchars : 1;
                if (!lpData) {
                    if (lpcbData) *lpcbData = req_bytes;
                    return ERROR_SUCCESS;
                }
                if (!lpcbData) return ERROR_INVALID_PARAMETER;
                if (*lpcbData < req_bytes) {
                    *lpcbData = req_bytes;
                    return ERROR_MORE_DATA;
                }
                const uint16_t* wdata = (const uint16_t*)val->data;
                for (uint32_t c = 0; c < req_bytes; c++) {
                    lpData[c] = (c < wchars) ? (uint8_t)(wdata[c] & 0x7F) : 0;
                }
                *lpcbData = req_bytes;
                return ERROR_SUCCESS;
            } else {
                if (!lpData) {
                    if (lpcbData) *lpcbData = val->size;
                    return ERROR_SUCCESS;
                }
                if (!lpcbData) return ERROR_INVALID_PARAMETER;
                if (*lpcbData < val->size) {
                    *lpcbData = val->size;
                    return ERROR_MORE_DATA;
                }
                win_memcpy(lpData, val->data, val->size);
                *lpcbData = val->size;
                return ERROR_SUCCESS;
            }
        }
    }
    return ERROR_FILE_NOT_FOUND;
}

static long win_RegQueryValueExW(void* hKey, const uint16_t* lpValueName, uint32_t* lpReserved, uint32_t* lpType, uint8_t* lpData, uint32_t* lpcbData) {
    (void)lpReserved;
    reg_init_if_needed();
    int k_idx = reg_hkey_to_idx(hKey);
    if (k_idx < 0) return ERROR_INVALID_HANDLE;

    char vnA[REG_VAL_NAME_MAX];
    reg_w2a(lpValueName, vnA, sizeof(vnA));

    for (int i = 0; i < REG_MAX_VALS; i++) {
        if (g_reg_vals[i].in_use && g_reg_vals[i].key_idx == (uint32_t)k_idx && reg_stricmp(g_reg_vals[i].name, vnA) == 0) {
            amni_reg_val_t* val = &g_reg_vals[i];
            if (lpType) *lpType = val->type;

            if (!lpData) {
                if (lpcbData) *lpcbData = val->size;
                return ERROR_SUCCESS;
            }
            if (!lpcbData) return ERROR_INVALID_PARAMETER;
            if (*lpcbData < val->size) {
                *lpcbData = val->size;
                return ERROR_MORE_DATA;
            }
            win_memcpy(lpData, val->data, val->size);
            *lpcbData = val->size;
            return ERROR_SUCCESS;
        }
    }
    return ERROR_FILE_NOT_FOUND;
}

static long win_RegSetValueExA(void* hKey, const char* lpValueName, uint32_t Reserved, uint32_t dwType, const uint8_t* lpData, uint32_t cbData) {
    (void)Reserved;
    reg_init_if_needed();
    int k_idx = reg_hkey_to_idx(hKey);
    if (k_idx < 0) return ERROR_INVALID_HANDLE;

    if (dwType == REG_SZ || dwType == REG_EXPAND_SZ) {
        uint16_t wbuf[REG_VAL_DATA_MAX / 2];
        uint32_t len = 0;
        const char* s = (const char*)lpData;
        if (s) {
            while (s[len] && (len < cbData) && len + 1 < (REG_VAL_DATA_MAX / 2)) {
                wbuf[len] = (uint16_t)(unsigned char)s[len];
                len++;
            }
        }
        wbuf[len++] = 0;
        return reg_set_val_raw((uint32_t)k_idx, lpValueName, dwType, wbuf, len * 2) == 0 ? ERROR_SUCCESS : ERROR_ACCESS_DENIED;
    } else {
        return reg_set_val_raw((uint32_t)k_idx, lpValueName, dwType, lpData, cbData) == 0 ? ERROR_SUCCESS : ERROR_ACCESS_DENIED;
    }
}

static long win_RegSetValueExW(void* hKey, const uint16_t* lpValueName, uint32_t Reserved, uint32_t dwType, const uint8_t* lpData, uint32_t cbData) {
    (void)Reserved;
    reg_init_if_needed();
    int k_idx = reg_hkey_to_idx(hKey);
    if (k_idx < 0) return ERROR_INVALID_HANDLE;

    char vnA[REG_VAL_NAME_MAX];
    reg_w2a(lpValueName, vnA, sizeof(vnA));

    return reg_set_val_raw((uint32_t)k_idx, vnA, dwType, lpData, cbData) == 0 ? ERROR_SUCCESS : ERROR_ACCESS_DENIED;
}

static long win_RegCloseKey(void* hKey) {
    (void)hKey;
    return ERROR_SUCCESS;
}

static long win_RegQueryInfoKeyA(void* hKey, char* lpClass, uint32_t* lpcchClass, uint32_t* lpReserved, uint32_t* lpcSubKeys, uint32_t* lpcbMaxSubKeyLen, uint32_t* lpcbMaxClassLen, uint32_t* lpcValues, uint32_t* lpcbMaxValueNameLen, uint32_t* lpcbMaxValueLen, uint32_t* lpcbSecurityDescriptor, void* lpftLastWriteTime) {
    (void)lpClass; (void)lpcchClass; (void)lpReserved; (void)lpcbMaxClassLen; (void)lpcbSecurityDescriptor; (void)lpftLastWriteTime;
    reg_init_if_needed();
    int k_idx = reg_hkey_to_idx(hKey);
    if (k_idx < 0) return ERROR_INVALID_HANDLE;

    const char* path = g_reg_keys[k_idx].path;
    uint32_t plen = (uint32_t)win_strlen(path);

    uint32_t nSubKeys = 0;
    uint32_t maxSubKeyLen = 0;
    for (uint32_t i = 0; i < REG_MAX_KEYS; i++) {
        if (g_reg_keys[i].in_use && (int)i != k_idx) {
            if (reg_strnicmp(g_reg_keys[i].path, path, plen) == 0 && g_reg_keys[i].path[plen] == '\\') {
                const char* child = g_reg_keys[i].path + plen + 1;
                if (!win_strchr(child, '\\')) {
                    nSubKeys++;
                    uint32_t clen = (uint32_t)win_strlen(child);
                    if (clen > maxSubKeyLen) maxSubKeyLen = clen;
                }
            }
        }
    }
    if (lpcSubKeys) *lpcSubKeys = nSubKeys;
    if (lpcbMaxSubKeyLen) *lpcbMaxSubKeyLen = maxSubKeyLen;

    uint32_t nVals = 0;
    uint32_t maxValNameLen = 0;
    uint32_t maxValDataLen = 0;
    for (uint32_t i = 0; i < REG_MAX_VALS; i++) {
        if (g_reg_vals[i].in_use && g_reg_vals[i].key_idx == (uint32_t)k_idx) {
            nVals++;
            uint32_t vnlen = (uint32_t)win_strlen(g_reg_vals[i].name);
            if (vnlen > maxValNameLen) maxValNameLen = vnlen;
            if (g_reg_vals[i].size > maxValDataLen) maxValDataLen = g_reg_vals[i].size;
        }
    }
    if (lpcValues) *lpcValues = nVals;
    if (lpcbMaxValueNameLen) *lpcbMaxValueNameLen = maxValNameLen;
    if (lpcbMaxValueLen) *lpcbMaxValueLen = maxValDataLen;
    return ERROR_SUCCESS;
}

static long win_RegQueryInfoKeyW(void* hKey, void* lpClass, uint32_t* lpcchClass, uint32_t* lpReserved, uint32_t* lpcSubKeys, uint32_t* lpcbMaxSubKeyLen, uint32_t* lpcbMaxClassLen, uint32_t* lpcValues, uint32_t* lpcbMaxValueNameLen, uint32_t* lpcbMaxValueLen, uint32_t* lpcbSecurityDescriptor, void* lpftLastWriteTime) {
    return win_RegQueryInfoKeyA(hKey, (char*)lpClass, lpcchClass, lpReserved, lpcSubKeys, lpcbMaxSubKeyLen, lpcbMaxClassLen, lpcValues, lpcbMaxValueNameLen, lpcbMaxValueLen, lpcbSecurityDescriptor, lpftLastWriteTime);
}

static long win_RegEnumValueA(void* hKey, uint32_t dwIndex, char* lpValueName, uint32_t* lpcchValueName, uint32_t* lpReserved, uint32_t* lpType, uint8_t* lpData, uint32_t* lpcbData) {
    (void)lpReserved;
    reg_init_if_needed();
    int k_idx = reg_hkey_to_idx(hKey);
    if (k_idx < 0) return ERROR_INVALID_HANDLE;

    uint32_t count = 0;
    for (uint32_t i = 0; i < REG_MAX_VALS; i++) {
        if (g_reg_vals[i].in_use && g_reg_vals[i].key_idx == (uint32_t)k_idx) {
            if (count == dwIndex) {
                amni_reg_val_t* val = &g_reg_vals[i];
                if (lpValueName && lpcchValueName) {
                    uint32_t vlen = (uint32_t)win_strlen(val->name);
                    if (*lpcchValueName <= vlen) return ERROR_MORE_DATA;
                    win_strncpy(lpValueName, val->name, *lpcchValueName);
                    *lpcchValueName = vlen;
                }
                if (lpType) *lpType = val->type;
                if (lpData && lpcbData) {
                    if (*lpcbData < val->size) return ERROR_MORE_DATA;
                    win_memcpy(lpData, val->data, val->size);
                    *lpcbData = val->size;
                } else if (lpcbData) {
                    *lpcbData = val->size;
                }
                return ERROR_SUCCESS;
            }
            count++;
        }
    }
    return ERROR_NO_MORE_ITEMS;
}

static long win_RegEnumValueW(void* hKey, uint32_t dwIndex, uint16_t* lpValueName, uint32_t* lpcchValueName, uint32_t* lpReserved, uint32_t* lpType, uint8_t* lpData, uint32_t* lpcbData) {
    (void)lpReserved;
    reg_init_if_needed();
    int k_idx = reg_hkey_to_idx(hKey);
    if (k_idx < 0) return ERROR_INVALID_HANDLE;

    uint32_t count = 0;
    for (uint32_t i = 0; i < REG_MAX_VALS; i++) {
        if (g_reg_vals[i].in_use && g_reg_vals[i].key_idx == (uint32_t)k_idx) {
            if (count == dwIndex) {
                amni_reg_val_t* val = &g_reg_vals[i];
                if (lpValueName && lpcchValueName) {
                    uint32_t vlen = (uint32_t)win_strlen(val->name);
                    if (*lpcchValueName <= vlen) return ERROR_MORE_DATA;
                    reg_a2w(val->name, lpValueName, *lpcchValueName);
                    *lpcchValueName = vlen;
                }
                if (lpType) *lpType = val->type;
                if (lpData && lpcbData) {
                    if (*lpcbData < val->size) return ERROR_MORE_DATA;
                    win_memcpy(lpData, val->data, val->size);
                    *lpcbData = val->size;
                } else if (lpcbData) {
                    *lpcbData = val->size;
                }
                return ERROR_SUCCESS;
            }
            count++;
        }
    }
    return ERROR_NO_MORE_ITEMS;
}

static long win_RegEnumKeyExA(void* hKey, uint32_t dwIndex, char* lpName, uint32_t* lpcchName, uint32_t* lpReserved, char* lpClass, uint32_t* lpcchClass, void* lpftLastWriteTime) {
    (void)lpReserved; (void)lpClass; (void)lpcchClass; (void)lpftLastWriteTime;
    reg_init_if_needed();
    int k_idx = reg_hkey_to_idx(hKey);
    if (k_idx < 0) return ERROR_INVALID_HANDLE;

    const char* path = g_reg_keys[k_idx].path;
    uint32_t plen = (uint32_t)win_strlen(path);

    uint32_t count = 0;
    for (uint32_t i = 0; i < REG_MAX_KEYS; i++) {
        if (g_reg_keys[i].in_use && (int)i != k_idx) {
            if (reg_strnicmp(g_reg_keys[i].path, path, plen) == 0 && g_reg_keys[i].path[plen] == '\\') {
                const char* child = g_reg_keys[i].path + plen + 1;
                if (!win_strchr(child, '\\')) {
                    if (count == dwIndex) {
                        uint32_t clen = (uint32_t)win_strlen(child);
                        if (lpcchName && *lpcchName <= clen) return ERROR_MORE_DATA;
                        if (lpName && lpcchName) {
                            win_strncpy(lpName, child, *lpcchName);
                            *lpcchName = clen;
                        }
                        return ERROR_SUCCESS;
                    }
                    count++;
                }
            }
        }
    }
    return ERROR_NO_MORE_ITEMS;
}

static long win_RegEnumKeyExW(void* hKey, uint32_t dwIndex, uint16_t* lpName, uint32_t* lpcchName, uint32_t* lpReserved, void* lpClass, uint32_t* lpcchClass, void* lpftLastWriteTime) {
    char nameA[REG_KEY_NAME_MAX];
    uint32_t chA = sizeof(nameA);
    long res = win_RegEnumKeyExA(hKey, dwIndex, nameA, &chA, lpReserved, (char*)lpClass, lpcchClass, lpftLastWriteTime);
    if (res == ERROR_SUCCESS) {
        if (lpcchName && *lpcchName <= chA) return ERROR_MORE_DATA;
        if (lpName && lpcchName) {
            reg_a2w(nameA, lpName, *lpcchName);
            *lpcchName = chA;
        }
    }
    return res;
}

static long win_RegDeleteKeyA(void* hKey, const char* lpSubKey) {
    reg_init_if_needed();
    char target[REG_KEY_NAME_MAX];
    reg_resolve_path(hKey, lpSubKey, target, sizeof(target));
    for (uint32_t i = 0; i < REG_MAX_KEYS; i++) {
        if (g_reg_keys[i].in_use && reg_stricmp(g_reg_keys[i].path, target) == 0) {
            g_reg_keys[i].in_use = 0;
            for (uint32_t v = 0; v < REG_MAX_VALS; v++) {
                if (g_reg_vals[v].in_use && g_reg_vals[v].key_idx == i) {
                    g_reg_vals[v].in_use = 0;
                }
            }
            return ERROR_SUCCESS;
        }
    }
    return ERROR_FILE_NOT_FOUND;
}

static long win_RegDeleteKeyW(void* hKey, const uint16_t* lpSubKey) {
    char subA[REG_KEY_NAME_MAX];
    reg_w2a(lpSubKey, subA, sizeof(subA));
    return win_RegDeleteKeyA(hKey, subA);
}

static long win_RegDeleteValueA(void* hKey, const char* lpValueName) {
    reg_init_if_needed();
    int k_idx = reg_hkey_to_idx(hKey);
    if (k_idx < 0) return ERROR_INVALID_HANDLE;

    const char* vn = lpValueName ? lpValueName : "";
    for (uint32_t i = 0; i < REG_MAX_VALS; i++) {
        if (g_reg_vals[i].in_use && g_reg_vals[i].key_idx == (uint32_t)k_idx && reg_stricmp(g_reg_vals[i].name, vn) == 0) {
            g_reg_vals[i].in_use = 0;
            return ERROR_SUCCESS;
        }
    }
    return ERROR_FILE_NOT_FOUND;
}

static long win_RegDeleteValueW(void* hKey, const uint16_t* lpValueName) {
    char vnA[REG_VAL_NAME_MAX];
    reg_w2a(lpValueName, vnA, sizeof(vnA));
    return win_RegDeleteValueA(hKey, vnA);
}

static long win_RegFlushKey(void* hKey) {
    (void)hKey;
    return ERROR_SUCCESS;
}

/* =========================================================================
 * Phase 4: Output-Buffer Filling System & Memory APIs
 * ========================================================================= */

typedef struct {
    union {
        uint32_t dwOemId;
        struct {
            uint16_t wProcessorArchitecture;
            uint16_t wReserved;
        };
    };
    uint32_t dwPageSize;
    void* lpMinimumApplicationAddress;
    void* lpMaximumApplicationAddress;
    uint64_t dwActiveProcessorMask;
    uint32_t dwNumberOfProcessors;
    uint32_t dwProcessorType;
    uint32_t dwAllocationGranularity;
    uint16_t wProcessorLevel;
    uint16_t wProcessorRevision;
} win_system_info_t;

static void win_GetSystemInfo(win_system_info_t* si) {
    if (!si) return;
    win_memset(si, 0, sizeof(*si));
    si->wProcessorArchitecture = 9; // PROCESSOR_ARCHITECTURE_AMD64
    si->wReserved = 0;
    si->dwPageSize = 4096;
    si->lpMinimumApplicationAddress = (void*)(uintptr_t)0x00010000;
    si->lpMaximumApplicationAddress = (void*)(uintptr_t)0x7FFFFFFEFFFFull;
    si->dwActiveProcessorMask = 1;
    si->dwNumberOfProcessors = 1;
    si->dwProcessorType = 8664; // PROCESSOR_AMD_X8664
    si->dwAllocationGranularity = 65536;
    si->wProcessorLevel = 25;
    si->wProcessorRevision = 0x2101;
}

static void win_GetNativeSystemInfo(win_system_info_t* si) {
    win_GetSystemInfo(si);
}

typedef struct {
    uint32_t dwLength;
    uint32_t dwMemoryLoad;
    uint64_t ullTotalPhys;
    uint64_t ullAvailPhys;
    uint64_t ullTotalPageFile;
    uint64_t ullAvailPageFile;
    uint64_t ullTotalVirtual;
    uint64_t ullAvailVirtual;
    uint64_t ullAvailExtendedVirtual;
} win_memorystatusex_t;

static int win_GlobalMemoryStatusEx(win_memorystatusex_t* ms) {
    if (!ms) return 0;
    ms->dwMemoryLoad = 17; // Creed: 17%
    ms->ullTotalPhys = 16ull * 1024 * 1024 * 1024;
    ms->ullAvailPhys = 14ull * 1024 * 1024 * 1024;
    ms->ullTotalPageFile = 32ull * 1024 * 1024 * 1024;
    ms->ullAvailPageFile = 28ull * 1024 * 1024 * 1024;
    ms->ullTotalVirtual = 0x7FFFFFFEFFFFull;
    ms->ullAvailVirtual = 0x7FFFFFFE0000ull;
    ms->ullAvailExtendedVirtual = 0;
    return 1;
}

typedef struct {
    uint32_t dwOSVersionInfoSize;
    uint32_t dwMajorVersion;
    uint32_t dwMinorVersion;
    uint32_t dwBuildNumber;
    uint32_t dwPlatformId;
    uint16_t szCSDVersion[128];
    uint16_t wServicePackMajor;
    uint16_t wServicePackMinor;
    uint16_t wSuiteMask;
    uint8_t  wProductType;
    uint8_t  wReserved;
} win_osversioninfoexw_t;

typedef struct {
    uint32_t dwOSVersionInfoSize;
    uint32_t dwMajorVersion;
    uint32_t dwMinorVersion;
    uint32_t dwBuildNumber;
    uint32_t dwPlatformId;
    char     szCSDVersion[128];
    uint16_t wServicePackMajor;
    uint16_t wServicePackMinor;
    uint16_t wSuiteMask;
    uint8_t  wProductType;
    uint8_t  wReserved;
} win_osversioninfoexa_t;

static int win_GetVersionExW(win_osversioninfoexw_t* vi) {
    if (!vi) return 0;
    vi->dwMajorVersion = 10;
    vi->dwMinorVersion = 0;
    vi->dwBuildNumber = 19045;
    vi->dwPlatformId = 2; // VER_PLATFORM_WIN32_NT
    vi->szCSDVersion[0] = 0;
    if (vi->dwOSVersionInfoSize >= sizeof(win_osversioninfoexw_t)) {
        vi->wServicePackMajor = 0;
        vi->wServicePackMinor = 0;
        vi->wSuiteMask = 0x0100; // VER_SUITE_SINGLEUSERTS
        vi->wProductType = 1; // VER_NT_WORKSTATION
    }
    return 1;
}

static int win_GetVersionExA(win_osversioninfoexa_t* vi) {
    if (!vi) return 0;
    vi->dwMajorVersion = 10;
    vi->dwMinorVersion = 0;
    vi->dwBuildNumber = 19045;
    vi->dwPlatformId = 2; // VER_PLATFORM_WIN32_NT
    vi->szCSDVersion[0] = 0;
    if (vi->dwOSVersionInfoSize >= sizeof(win_osversioninfoexa_t)) {
        vi->wServicePackMajor = 0;
        vi->wServicePackMinor = 0;
        vi->wSuiteMask = 0x0100;
        vi->wProductType = 1;
    }
    return 1;
}

typedef struct {
    uint16_t wYear;
    uint16_t wMonth;
    uint16_t wDayOfWeek;
    uint16_t wDay;
    uint16_t wHour;
    uint16_t wMinute;
    uint16_t wSecond;
    uint16_t wMilliseconds;
} win_systemtime_t;

static void win_GetSystemTime(win_systemtime_t* st) {
    if (!st) return;
    st->wYear = 2026;
    st->wMonth = 6;
    st->wDayOfWeek = 3;
    st->wDay = 17;
    st->wHour = 17;
    st->wMinute = 17;
    st->wSecond = 17;
    st->wMilliseconds = 337;
}

static void win_GetLocalTime(win_systemtime_t* st) {
    win_GetSystemTime(st);
}

static int win_is_leap(uint32_t y) {
    return ((y % 4u) == 0u && (y % 100u) != 0u) || ((y % 400u) == 0u);
}

/* 100 ns ticks since 1601-01-01 UTC. wDayOfWeek is computed, never trusted. */
static int win_SystemTimeToFileTime(const win_systemtime_t* st, uint64_t* ft) {
    if (!st || !ft) return 0;
    if (st->wYear < 1601 || st->wMonth < 1 || st->wMonth > 12) return 0;
    if (st->wHour > 23 || st->wMinute > 59 || st->wSecond > 59 || st->wMilliseconds > 999) return 0;
    static const uint8_t mdays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    static const uint16_t before[2][13] = {
        {0, 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334},
        {0, 0, 31, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335}
    };
    uint32_t dim = mdays[st->wMonth - 1u];
    if (st->wMonth == 2 && win_is_leap(st->wYear)) dim = 29;
    if (st->wDay < 1 || st->wDay > dim) return 0;
    uint32_t prev = (uint32_t)st->wYear - 1u;
    uint32_t leaps = (prev / 4u - 400u) - (prev / 100u - 16u) + (prev / 400u - 4u);
    uint64_t days = (uint64_t)(st->wYear - 1601u) * 365ull + leaps
        + before[win_is_leap(st->wYear)][st->wMonth] + (uint64_t)(st->wDay - 1u);
    uint64_t sec = days * 86400ull
        + (uint64_t)st->wHour * 3600ull
        + (uint64_t)st->wMinute * 60ull
        + (uint64_t)st->wSecond;
    *ft = sec * 10000000ull + (uint64_t)st->wMilliseconds * 10000ull;
    return 1;
}

static int win_FileTimeToSystemTime(const uint64_t* ft, win_systemtime_t* st) {
    if (!ft || !st) return 0;
    uint64_t ticks = *ft;
    uint64_t sec = ticks / 10000000ull;
    uint32_t ms = (uint32_t)((ticks / 10000ull) % 1000ull);
    uint64_t days = sec / 86400ull;
    uint32_t rem = (uint32_t)(sec % 86400ull);
    int64_t z = ((int64_t)days - 134774) + 719468;
    int64_t era = (z >= 0 ? z : z - 146096) / 146097;
    unsigned doe = (unsigned)(z - era * 146097);
    unsigned yoe = (doe - doe / 1460u + doe / 36524u - doe / 146096u) / 365u;
    int64_t y = (int64_t)yoe + era * 400;
    unsigned doy = doe - (365u * yoe + yoe / 4u - yoe / 100u);
    unsigned mp = (5u * doy + 2u) / 153u;
    unsigned d = doy - (153u * mp + 2u) / 5u + 1u;
    unsigned m = mp < 10u ? mp + 3u : mp - 9u;
    y += (m <= 2u);
    if (y < 1601 || y > 30827) return 0;
    st->wYear = (uint16_t)y;
    st->wMonth = (uint16_t)m;
    st->wDay = (uint16_t)d;
    st->wDayOfWeek = (uint16_t)((1ull + days) % 7ull);
    st->wHour = (uint16_t)(rem / 3600u);
    st->wMinute = (uint16_t)((rem % 3600u) / 60u);
    st->wSecond = (uint16_t)(rem % 60u);
    st->wMilliseconds = (uint16_t)ms;
    return 1;
}

/* GetLocalTime matches GetSystemTime, so local FILETIME is UTC. */
static int win_FileTimeToLocalFileTime(const uint64_t* utc, uint64_t* local) {
    if (!utc || !local) return 0;
    *local = *utc;
    return 1;
}

static int win_LocalFileTimeToFileTime(const uint64_t* local, uint64_t* utc) {
    if (!local || !utc) return 0;
    *utc = *local;
    return 1;
}

static int win_DuplicateHandle(void* hSrcProc, void* hSrc, void* hTgtProc, void** lpTgt, uint32_t dwAccess, int bInherit, uint32_t dwOptions) {
    (void)hSrcProc; (void)hTgtProc; (void)dwAccess; (void)bInherit; (void)dwOptions;
    if (lpTgt) *lpTgt = hSrc;
    return 1;
}

static uint32_t win_GetFileType(void* hFile) {
    uint64_t v = (uint64_t)(uintptr_t)hFile;
    if ((v & 0xFF00u) == 0x1000u) return 2u; // FILE_TYPE_CHAR
    return 1u; // FILE_TYPE_DISK
}

static int win_GetFileSizeEx(void* hFile, uint64_t* lpFileSize) {
    if (!lpFileSize) return 0;
    winfile_t* f = wf_get(hFile);
    if (f) { *lpFileSize = f->len; return 1; }
    *lpFileSize = 0;
    return 1;
}

static int win_GetExitCodeProcess(void* hProc, uint32_t* lpExitCode) {
    (void)hProc;
    if (lpExitCode) *lpExitCode = 0;
    return 1;
}

/* =========================================================================
 * Phase 8: Cooperative Guest Threading (kernel32.dll)
 * ========================================================================= */
#define WIN32_THREAD_BASE 0x57000ull
#define AMNI_MAX_THREADS  16
#define AMNI_STILL_ACTIVE 259u
#define AMNI_CREATE_SUSPENDED 0x00000004u

typedef struct {
    int in_use;
    uint32_t tid;
    uint32_t (*proc)(void*);
    void* param;
    uint32_t flags;
    uint32_t exit_code;
    int suspended;
    int terminated;
} amni_guest_thread_t;

static amni_guest_thread_t g_threads[AMNI_MAX_THREADS];
static int g_current_thread_idx = -1;

static amni_guest_thread_t* thread_get(void* h) {
    uintptr_t v = (uintptr_t)h;
    if (v < WIN32_THREAD_BASE + 1) return 0;
    uintptr_t off = v - (WIN32_THREAD_BASE + 1);
    if (off % 17 != 0) return 0;
    uint32_t idx = (uint32_t)(off / 17);
    if (idx >= AMNI_MAX_THREADS || !g_threads[idx].in_use) return 0;
    return &g_threads[idx];
}

static int thread_index(void* h) {
    uintptr_t v = (uintptr_t)h;
    if (v < WIN32_THREAD_BASE + 1) return -1;
    uintptr_t off = v - (WIN32_THREAD_BASE + 1);
    if (off % 17 != 0) return -1;
    uint32_t idx = (uint32_t)(off / 17);
    if (idx >= AMNI_MAX_THREADS || !g_threads[idx].in_use) return -1;
    return (int)idx;
}

static void* thread_handle(int idx) {
    return (void*)(uintptr_t)(WIN32_THREAD_BASE + (uint64_t)idx * 17 + 1);
}

/* Phase 14: TLS and FLS. One value row per guest thread, row 0 is the main thread.
 * 85 slots is 5*17 and above the Win32 minimum of 64. */
#define WIN_TLS_SLOTS 85
#define WIN_TLS_ROWS (AMNI_MAX_THREADS + 1)
#define WIN_TLS_NONE 0xFFFFFFFFu

typedef void (*win_fls_cb_t)(void*);

static int g_tls_used[WIN_TLS_SLOTS];
static void* g_tls_val[WIN_TLS_ROWS][WIN_TLS_SLOTS];
static int g_fls_used[WIN_TLS_SLOTS];
static win_fls_cb_t g_fls_cb[WIN_TLS_SLOTS];
static void* g_fls_val[WIN_TLS_ROWS][WIN_TLS_SLOTS];
static uint32_t g_thread_seq = 0;
void AMNI_SYSV_ABI amni_win32_proc_reset(void) { win_memset(g_threads, 0, sizeof(g_threads)); g_current_thread_idx = -1; g_thread_seq = 0; win_memset(g_tls_used, 0, sizeof(g_tls_used)); win_memset(g_tls_val, 0, sizeof(g_tls_val)); win_memset(g_fls_used, 0, sizeof(g_fls_used)); win_memset(g_fls_cb, 0, sizeof(g_fls_cb)); win_memset(g_fls_val, 0, sizeof(g_fls_val)); win_memset(g_timers, 0, sizeof(g_timers)); win_memset(g_tls, 0, sizeof(g_tls)); g_tls_n = 1; for (int i = 0; i < WIN_BMP_MAX; i++) if (g_bmps[i].live && !g_bmps[i].stock) { xfree(g_bmps[i].px); g_bmps[i].px = 0; g_bmps[i].live = 0; } for (int i = 0; i < WIN_MDC_MAX; i++) { g_mdcs[i].live = 0; g_mdcs[i].bmp = -1; } if (g_screen.live && g_screen.px) win_memset(g_screen.px, 0, (uint64_t)g_screen.w * (uint64_t)g_screen.h * 4u); }

static int tls_row(void) {
    if (g_current_thread_idx < 0 || g_current_thread_idx >= AMNI_MAX_THREADS) return 0;
    return g_current_thread_idx + 1;
}

static uint32_t win_TlsAlloc(void) {
    for (uint32_t i = 0; i < WIN_TLS_SLOTS; i++) {
        if (!g_tls_used[i]) {
            g_tls_used[i] = 1;
            for (int r = 0; r < WIN_TLS_ROWS; r++) g_tls_val[r][i] = 0;
            win_SetLastError(0);
            return i;
        }
    }
    win_SetLastError(8);
    return WIN_TLS_NONE;
}

static int win_TlsFree(uint32_t idx) {
    if (idx >= WIN_TLS_SLOTS || !g_tls_used[idx]) { win_SetLastError(87); return 0; }
    g_tls_used[idx] = 0;
    for (int r = 0; r < WIN_TLS_ROWS; r++) g_tls_val[r][idx] = 0;
    win_SetLastError(0);
    return 1;
}

static void* win_TlsGetValue(uint32_t idx) {
    if (idx >= WIN_TLS_SLOTS || !g_tls_used[idx]) { win_SetLastError(87); return 0; }
    win_SetLastError(0);
    return g_tls_val[tls_row()][idx];
}

static int win_TlsSetValue(uint32_t idx, void* val) {
    if (idx >= WIN_TLS_SLOTS || !g_tls_used[idx]) { win_SetLastError(87); return 0; }
    g_tls_val[tls_row()][idx] = val;
    win_SetLastError(0);
    return 1;
}

static void fls_clear_slot(uint32_t idx, int fire) {
    for (int r = 0; r < WIN_TLS_ROWS; r++) {
        void* v = g_fls_val[r][idx];
        g_fls_val[r][idx] = 0;
        if (fire && v && g_fls_cb[idx]) g_fls_cb[idx](v);
    }
}

static uint32_t win_FlsAlloc(void* cb) {
    for (uint32_t i = 0; i < WIN_TLS_SLOTS; i++) {
        if (!g_fls_used[i]) {
            g_fls_used[i] = 1;
            g_fls_cb[i] = (win_fls_cb_t)cb;
            for (int r = 0; r < WIN_TLS_ROWS; r++) g_fls_val[r][i] = 0;
            win_SetLastError(0);
            return i;
        }
    }
    win_SetLastError(8);
    return WIN_TLS_NONE;
}

static int win_FlsFree(uint32_t idx) {
    if (idx >= WIN_TLS_SLOTS || !g_fls_used[idx]) { win_SetLastError(87); return 0; }
    fls_clear_slot(idx, 1);
    g_fls_cb[idx] = 0;
    g_fls_used[idx] = 0;
    win_SetLastError(0);
    return 1;
}

static void* win_FlsGetValue(uint32_t idx) {
    if (idx >= WIN_TLS_SLOTS || !g_fls_used[idx]) { win_SetLastError(87); return 0; }
    win_SetLastError(0);
    return g_fls_val[tls_row()][idx];
}

static int win_FlsSetValue(uint32_t idx, void* val) {
    if (idx >= WIN_TLS_SLOTS || !g_fls_used[idx]) { win_SetLastError(87); return 0; }
    g_fls_val[tls_row()][idx] = val;
    win_SetLastError(0);
    return 1;
}

static void fls_on_thread_exit(void) {
    int row = tls_row();
    for (uint32_t i = 0; i < WIN_TLS_SLOTS; i++) {
        if (!g_fls_used[i]) continue;
        void* v = g_fls_val[row][i];
        g_fls_val[row][i] = 0;
        if (v && g_fls_cb[i]) g_fls_cb[i](v);
    }
}

static int thread_close(void* h) {
    int idx = thread_index(h);
    if (idx < 0) return 0;
    g_threads[idx].in_use = 0;
    return 1;
}

static void thread_run_cooperative(int idx) {
    if (idx < 0 || idx >= AMNI_MAX_THREADS) return;
    amni_guest_thread_t* t = &g_threads[idx];
    if (t->terminated || !t->proc) return;
    int prev_idx = g_current_thread_idx;
    g_current_thread_idx = idx;
    uint32_t ret = t->proc(t->param);
    if (t->exit_code == AMNI_STILL_ACTIVE) {
        t->exit_code = ret;
    }
    t->terminated = 1;
    fls_on_thread_exit();
    g_current_thread_idx = prev_idx;
}

static void* win_CreateThread(void* lpThreadAttributes, uint64_t dwStackSize, void* lpStartAddress, void* lpParameter, uint32_t dwCreationFlags, uint32_t* lpThreadId) {
    (void)lpThreadAttributes;
    (void)dwStackSize;
    int slot = -1;
    for (int i = 0; i < AMNI_MAX_THREADS; i++) {
        if (!g_threads[i].in_use) { slot = i; break; }
    }
    if (slot < 0) return 0;
    amni_guest_thread_t* t = &g_threads[slot];
    win_memset(t, 0, sizeof(*t));
    t->in_use = 1;
    t->tid = 0x1700u + (g_thread_seq++);
    t->proc = (uint32_t (*)(void*))lpStartAddress;
    t->param = lpParameter;
    t->flags = dwCreationFlags;
    t->exit_code = AMNI_STILL_ACTIVE;
    t->suspended = (dwCreationFlags & AMNI_CREATE_SUSPENDED) ? 1 : 0;
    t->terminated = 0;

    if (lpThreadId) *lpThreadId = t->tid;

    if (!t->suspended) {
        thread_run_cooperative(slot);
    }
    return thread_handle(slot);
}

static void win_ExitThread(uint32_t dwExitCode) {
    if (g_current_thread_idx >= 0 && g_current_thread_idx < AMNI_MAX_THREADS) {
        g_threads[g_current_thread_idx].exit_code = dwExitCode;
        g_threads[g_current_thread_idx].terminated = 1;
    }
}

static int win_GetExitCodeThread(void* hThread, uint32_t* lpExitCode) {
    amni_guest_thread_t* t = thread_get(hThread);
    if (t) {
        if (lpExitCode) *lpExitCode = t->exit_code;
        return 1;
    }
    if (lpExitCode) *lpExitCode = 0;
    return 1;
}

static uint32_t win_ResumeThread(void* hThread) {
    amni_guest_thread_t* t = thread_get(hThread);
    if (!t) return (uint32_t)-1;
    uint32_t prev = (uint32_t)t->suspended;
    if (t->suspended > 0) {
        t->suspended--;
        if (t->suspended == 0 && !t->terminated) {
            int idx = thread_index(hThread);
            thread_run_cooperative(idx);
        }
    }
    return prev;
}

static uint32_t win_SuspendThread(void* hThread) {
    amni_guest_thread_t* t = thread_get(hThread);
    if (!t) return (uint32_t)-1;
    uint32_t prev = (uint32_t)t->suspended;
    t->suspended++;
    return prev;
}

static int win_TerminateThread(void* hThread, uint32_t dwExitCode) {
    amni_guest_thread_t* t = thread_get(hThread);
    if (!t) return 0;
    t->exit_code = dwExitCode;
    t->terminated = 1;
    return 1;
}

static int win_GetConsoleMode(void* hConsole, uint32_t* lpMode) {
    (void)hConsole;
    if (lpMode) *lpMode = 0x0007u;
    return 1;
}

typedef struct {
    uint32_t MaxCharSize;
    uint8_t  DefaultChar[2];
    uint8_t  LeadByte[12];
} win_cpinfo_t;

static int win_GetCPInfo(uint32_t CodePage, win_cpinfo_t* lpCPInfo) {
    (void)CodePage;
    if (!lpCPInfo) return 0;
    lpCPInfo->MaxCharSize = 2;
    lpCPInfo->DefaultChar[0] = '?';
    lpCPInfo->DefaultChar[1] = 0;
    win_memset(lpCPInfo->LeadByte, 0, sizeof(lpCPInfo->LeadByte));
    return 1;
}

/* =========================================================================
 * Phase 4: Synchronization & Wait Primitives
 * ========================================================================= */

#define SYNC_OBJ_MAX 64
#define SYNC_TYPE_NONE      0
#define SYNC_TYPE_EVENT     1
#define SYNC_TYPE_MUTEX     2
#define SYNC_TYPE_SEMAPHORE 3

typedef struct {
    int in_use;
    int type;
    int signaled;
    int manual_reset;
    long sem_count;
    long sem_max;
} amni_sync_obj_t;

static amni_sync_obj_t g_sync_objs[SYNC_OBJ_MAX];
static int g_sync_inited = 0;

static void sync_init_if_needed(void) {
    if (g_sync_inited) return;
    g_sync_inited = 1;
    win_memset(g_sync_objs, 0, sizeof(g_sync_objs));
}

static void* sync_alloc(int type, int signaled, int manual_reset, long count, long max) {
    sync_init_if_needed();
    for (int i = 0; i < SYNC_OBJ_MAX; i++) {
        if (!g_sync_objs[i].in_use) {
            g_sync_objs[i].in_use = 1;
            g_sync_objs[i].type = type;
            g_sync_objs[i].signaled = signaled;
            g_sync_objs[i].manual_reset = manual_reset;
            g_sync_objs[i].sem_count = count;
            g_sync_objs[i].sem_max = max;
            return (void*)(uintptr_t)(0x6E000000u + (uint32_t)i);
        }
    }
    return (void*)(uintptr_t)0x6E000000u;
}

static amni_sync_obj_t* sync_get(void* h) {
    uint32_t u = (uint32_t)(uintptr_t)h;
    if ((u & 0xFFFF0000u) == 0x6E000000u) {
        uint32_t idx = u & 0xFFFFu;
        if (idx < SYNC_OBJ_MAX && g_sync_objs[idx].in_use) return &g_sync_objs[idx];
    }
    return 0;
}

static int sync_close(void* h) {
    uint32_t u = (uint32_t)(uintptr_t)h;
    if ((u & 0xFFFF0000u) == 0x6E000000u) {
        uint32_t idx = u & 0xFFFFu;
        if (idx < SYNC_OBJ_MAX && g_sync_objs[idx].in_use) {
            g_sync_objs[idx].in_use = 0;
            return 1;
        }
    }
    return 0;
}

static void* win_CreateEventA(void* sa, int bManualReset, int bInitialState, const char* lpName) {
    (void)sa; (void)lpName;
    return sync_alloc(SYNC_TYPE_EVENT, bInitialState ? 1 : 0, bManualReset ? 1 : 0, 0, 0);
}
static void* win_CreateEventW(void* sa, int bManualReset, int bInitialState, const uint16_t* lpName) {
    (void)sa; (void)lpName;
    return sync_alloc(SYNC_TYPE_EVENT, bInitialState ? 1 : 0, bManualReset ? 1 : 0, 0, 0);
}
static void* win_CreateEventExA(void* sa, const char* lpName, uint32_t dwFlags, uint32_t dwAccess) {
    (void)sa; (void)lpName; (void)dwAccess;
    return sync_alloc(SYNC_TYPE_EVENT, (dwFlags & 2) ? 1 : 0, (dwFlags & 1) ? 1 : 0, 0, 0);
}
static void* win_CreateEventExW(void* sa, const uint16_t* lpName, uint32_t dwFlags, uint32_t dwAccess) {
    (void)sa; (void)lpName; (void)dwAccess;
    return sync_alloc(SYNC_TYPE_EVENT, (dwFlags & 2) ? 1 : 0, (dwFlags & 1) ? 1 : 0, 0, 0);
}
static int win_SetEvent(void* hEvent) {
    amni_sync_obj_t* obj = sync_get(hEvent);
    if (obj) { obj->signaled = 1; return 1; }
    return 1;
}
static int win_ResetEvent(void* hEvent) {
    amni_sync_obj_t* obj = sync_get(hEvent);
    if (obj) { obj->signaled = 0; return 1; }
    return 1;
}
static int win_PulseEvent(void* hEvent) {
    amni_sync_obj_t* obj = sync_get(hEvent);
    if (obj) { obj->signaled = 0; return 1; }
    return 1;
}

static void* win_CreateMutexA(void* sa, int bInitialOwner, const char* lpName) {
    (void)sa; (void)lpName;
    return sync_alloc(SYNC_TYPE_MUTEX, bInitialOwner ? 0 : 1, 0, 0, 0);
}
static void* win_CreateMutexW(void* sa, int bInitialOwner, const uint16_t* lpName) {
    (void)sa; (void)lpName;
    return sync_alloc(SYNC_TYPE_MUTEX, bInitialOwner ? 0 : 1, 0, 0, 0);
}
static void* win_CreateMutexExA(void* sa, const char* lpName, uint32_t dwFlags, uint32_t dwAccess) {
    (void)sa; (void)lpName; (void)dwFlags; (void)dwAccess;
    return sync_alloc(SYNC_TYPE_MUTEX, (dwFlags & 1) ? 0 : 1, 0, 0, 0);
}
static void* win_CreateMutexExW(void* sa, const uint16_t* lpName, uint32_t dwFlags, uint32_t dwAccess) {
    (void)sa; (void)lpName; (void)dwFlags; (void)dwAccess;
    return sync_alloc(SYNC_TYPE_MUTEX, (dwFlags & 1) ? 0 : 1, 0, 0, 0);
}
static int win_ReleaseMutex(void* hMutex) {
    amni_sync_obj_t* obj = sync_get(hMutex);
    if (obj) { obj->signaled = 1; return 1; }
    return 1;
}

static void* win_CreateSemaphoreA(void* sa, long lInitialCount, long lMaximumCount, const char* lpName) {
    (void)sa; (void)lpName;
    return sync_alloc(SYNC_TYPE_SEMAPHORE, lInitialCount > 0 ? 1 : 0, 0, lInitialCount, lMaximumCount);
}
static void* win_CreateSemaphoreW(void* sa, long lInitialCount, long lMaximumCount, const uint16_t* lpName) {
    (void)sa; (void)lpName;
    return sync_alloc(SYNC_TYPE_SEMAPHORE, lInitialCount > 0 ? 1 : 0, 0, lInitialCount, lMaximumCount);
}
static void* win_CreateSemaphoreExA(void* sa, long lInitialCount, long lMaximumCount, const char* lpName, uint32_t dwFlags, uint32_t dwAccess) {
    (void)sa; (void)lpName; (void)dwFlags; (void)dwAccess;
    return sync_alloc(SYNC_TYPE_SEMAPHORE, lInitialCount > 0 ? 1 : 0, 0, lInitialCount, lMaximumCount);
}
static void* win_CreateSemaphoreExW(void* sa, long lInitialCount, long lMaximumCount, const uint16_t* lpName, uint32_t dwFlags, uint32_t dwAccess) {
    (void)sa; (void)lpName; (void)dwFlags; (void)dwAccess;
    return sync_alloc(SYNC_TYPE_SEMAPHORE, lInitialCount > 0 ? 1 : 0, 0, lInitialCount, lMaximumCount);
}
static int win_ReleaseSemaphore(void* hSemaphore, long lReleaseCount, long* lpPreviousCount) {
    amni_sync_obj_t* obj = sync_get(hSemaphore);
    if (obj) {
        if (lpPreviousCount) *lpPreviousCount = obj->sem_count;
        obj->sem_count += lReleaseCount;
        if (obj->sem_count > 0) obj->signaled = 1;
        return 1;
    }
    if (lpPreviousCount) *lpPreviousCount = 1;
    return 1;
}

static uint32_t win_WaitForSingleObject(void* hHandle, uint32_t dwMilliseconds) {
    (void)dwMilliseconds;
    amni_guest_thread_t* thr = thread_get(hHandle);
    if (thr) {
        return thr->terminated ? 0u : 258u;
    }
    amni_sync_obj_t* obj = sync_get(hHandle);
    if (!obj) return 0u; // WAIT_OBJECT_0 for unknown handles
    if (obj->signaled) {
        if (obj->type == SYNC_TYPE_EVENT && !obj->manual_reset) {
            obj->signaled = 0; // auto-reset
        } else if (obj->type == SYNC_TYPE_SEMAPHORE) {
            if (--obj->sem_count <= 0) obj->signaled = 0;
        }
        return 0u; // WAIT_OBJECT_0
    }
    return 258u; // WAIT_TIMEOUT
}
static uint32_t win_WaitForSingleObjectEx(void* hHandle, uint32_t dwMilliseconds, int bAlertable) {
    (void)bAlertable;
    return win_WaitForSingleObject(hHandle, dwMilliseconds);
}
static uint32_t win_WaitForMultipleObjects(uint32_t nCount, const void** lpHandles, int bWaitAll, uint32_t dwMilliseconds) {
    (void)dwMilliseconds;
    if (!nCount || !lpHandles) return 0u;
    if (bWaitAll) {
        for (uint32_t i = 0; i < nCount; i++) {
            amni_guest_thread_t* thr = thread_get((void*)(uintptr_t)lpHandles[i]);
            if (thr) {
                if (!thr->terminated) return 258u; /* WAIT_TIMEOUT */
                continue;
            }
            amni_sync_obj_t* obj = sync_get((void*)(uintptr_t)lpHandles[i]);
            if (!obj || !obj->signaled) return 258u; /* WAIT_TIMEOUT */
        }
        for (uint32_t i = 0; i < nCount; i++) {
            amni_guest_thread_t* thr = thread_get((void*)(uintptr_t)lpHandles[i]);
            if (thr) continue;
            amni_sync_obj_t* obj = sync_get((void*)(uintptr_t)lpHandles[i]);
            if (obj) {
                if (obj->type == SYNC_TYPE_EVENT && !obj->manual_reset) {
                    obj->signaled = 0;
                } else if (obj->type == SYNC_TYPE_SEMAPHORE) {
                    if (--obj->sem_count <= 0) obj->signaled = 0;
                }
            }
        }
        return 0u; /* WAIT_OBJECT_0 */
    } else {
        for (uint32_t i = 0; i < nCount; i++) {
            amni_guest_thread_t* thr = thread_get((void*)(uintptr_t)lpHandles[i]);
            if (thr && thr->terminated) return i;
            amni_sync_obj_t* obj = sync_get((void*)(uintptr_t)lpHandles[i]);
            if (obj && obj->signaled) {
                if (obj->type == SYNC_TYPE_EVENT && !obj->manual_reset) {
                    obj->signaled = 0;
                } else if (obj->type == SYNC_TYPE_SEMAPHORE) {
                    if (--obj->sem_count <= 0) obj->signaled = 0;
                }
                return i; /* WAIT_OBJECT_0 + i */
            }
        }
        return 258u; /* WAIT_TIMEOUT */
    }
}

static uint32_t win_WaitForMultipleObjectsEx(uint32_t nCount, const void** lpHandles, int bWaitAll, uint32_t dwMilliseconds, int bAlertable) {
    (void)bAlertable;
    return win_WaitForMultipleObjects(nCount, lpHandles, bWaitAll, dwMilliseconds);
}

static uint32_t win_SignalObjectAndWait(void* hObjectToSignal, void* hObjectToWaitOn, uint32_t dwMilliseconds, int bAlertable) {
    (void)bAlertable;
    amni_sync_obj_t* sig_obj = sync_get(hObjectToSignal);
    if (sig_obj) {
        if (sig_obj->type == SYNC_TYPE_EVENT) {
            win_SetEvent(hObjectToSignal);
        } else if (sig_obj->type == SYNC_TYPE_SEMAPHORE) {
            win_ReleaseSemaphore(hObjectToSignal, 1, 0);
        } else if (sig_obj->type == SYNC_TYPE_MUTEX) {
            win_ReleaseMutex(hObjectToSignal);
        }
    }
    return win_WaitForSingleObject(hObjectToWaitOn, dwMilliseconds);
}

/* =========================================================================
 * Phase 5: WinRT Strings, ETW, COM/UUID, SRW Locks & Path/String Subsystems
 * ========================================================================= */

#define HSTRING_POOL_MAX 64
#define HSTRING_LEN_MAX 256

typedef struct {
    int in_use;
    uint32_t len;
    uint16_t data[HSTRING_LEN_MAX];
} amni_hstring_t;

static amni_hstring_t g_hstrings[HSTRING_POOL_MAX];
static int g_hstrings_inited = 0;

static void hstring_init_if_needed(void) {
    if (g_hstrings_inited) return;
    g_hstrings_inited = 1;
    win_memset(g_hstrings, 0, sizeof(g_hstrings));
}

static long win_WindowsCreateString(const uint16_t* sourceString, uint32_t length, void** string) {
    hstring_init_if_needed();
    if (!string) return 0x80070057L; // E_INVALIDARG
    *string = 0;
    if (!sourceString && length > 0) return 0x80070057L;
    if (length >= HSTRING_LEN_MAX) length = HSTRING_LEN_MAX - 1;

    for (int i = 0; i < HSTRING_POOL_MAX; i++) {
        if (!g_hstrings[i].in_use) {
            g_hstrings[i].in_use = 1;
            g_hstrings[i].len = length;
            for (uint32_t j = 0; j < length; j++) {
                g_hstrings[i].data[j] = sourceString ? sourceString[j] : 0;
            }
            g_hstrings[i].data[length] = 0;
            *string = (void*)(uintptr_t)(0x77000000u + (uint32_t)i);
            return 0; // S_OK
        }
    }
    return 0x8007000EL; // E_OUTOFMEMORY
}

static long win_WindowsCreateStringReference(const uint16_t* sourceString, uint32_t length, void* hstringHeader, void** string) {
    (void)hstringHeader;
    return win_WindowsCreateString(sourceString, length, string);
}

static long win_WindowsDeleteString(void* string) {
    uint32_t u = (uint32_t)(uintptr_t)string;
    if ((u & 0xFFFF0000u) == 0x77000000u) {
        uint32_t idx = u & 0xFFFFu;
        if (idx < HSTRING_POOL_MAX) {
            g_hstrings[idx].in_use = 0;
            return 0;
        }
    }
    return 0;
}

static const uint16_t* win_WindowsGetStringRawBuffer(void* string, uint32_t* length) {
    static const uint16_t empty[1] = { 0 };
    if (!string) {
        if (length) *length = 0;
        return empty;
    }
    uint32_t u = (uint32_t)(uintptr_t)string;
    if ((u & 0xFFFF0000u) == 0x77000000u) {
        uint32_t idx = u & 0xFFFFu;
        if (idx < HSTRING_POOL_MAX && g_hstrings[idx].in_use) {
            if (length) *length = g_hstrings[idx].len;
            return g_hstrings[idx].data;
        }
    }
    if (length) *length = 0;
    return empty;
}

static long win_WindowsDuplicateString(void* string, void** newString) {
    if (!newString) return 0x80070057L;
    uint32_t len = 0;
    const uint16_t* raw = win_WindowsGetStringRawBuffer(string, &len);
    return win_WindowsCreateString(raw, len, newString);
}

static uint32_t win_WindowsGetStringLen(void* string) {
    uint32_t len = 0;
    win_WindowsGetStringRawBuffer(string, &len);
    return len;
}

static int win_WindowsIsStringEmpty(void* string) {
    return (win_WindowsGetStringLen(string) == 0) ? 1 : 0;
}

static long win_EventRegister(const void* ProviderId, void* EnableCallback, void* CallbackContext, unsigned long long* RegHandle) {
    (void)ProviderId; (void)EnableCallback; (void)CallbackContext;
    if (RegHandle) *RegHandle = 0x17000001ull;
    return 0; // ERROR_SUCCESS
}
static long win_EventUnregister(unsigned long long RegHandle) {
    (void)RegHandle;
    return 0;
}
static long win_EventWrite(unsigned long long RegHandle, const void* EventDescriptor, uint32_t UserDataCount, void* UserData) {
    (void)RegHandle; (void)EventDescriptor; (void)UserDataCount; (void)UserData;
    return 0;
}
static long win_EventWriteTransfer(unsigned long long RegHandle, const void* EventDescriptor, const void* ActivityId, const void* RelatedActivityId, uint32_t UserDataCount, void* UserData) {
    (void)RegHandle; (void)EventDescriptor; (void)ActivityId; (void)RelatedActivityId; (void)UserDataCount; (void)UserData;
    return 0;
}
static long win_EventSetInformation(unsigned long long RegHandle, int InformationClass, void* EventInformation, uint32_t InformationLength) {
    (void)RegHandle; (void)InformationClass; (void)EventInformation; (void)InformationLength;
    return 0;
}
static int win_EventEnabled(unsigned long long RegHandle, const void* EventDescriptor) {
    (void)RegHandle; (void)EventDescriptor;
    return 0;
}

typedef struct {
    uint32_t Data1;
    uint16_t Data2;
    uint16_t Data3;
    uint8_t  Data4[8];
} amni_guid_t;

static uint32_t g_guid_seq = 0;
static long win_CoCreateGuid(void* pguid) {
    if (!pguid) return 0x80070057L; // E_INVALIDARG
    amni_guid_t* g = (amni_guid_t*)pguid;
    g_guid_seq++;
    g->Data1 = 0x00000017u;                // Amni Base 17 signature
    g->Data2 = 0x0151u;                    // Prime 337
    g->Data3 = (uint16_t)(0x4000u | (g_guid_seq & 0x0FFFu)); // RFC 4122 v4
    g->Data4[0] = 0x80;                    // RFC 4122 variant
    g->Data4[1] = 0x11;                    // 17 in hex
    g->Data4[2] = 0x00;
    g->Data4[3] = 0x00;
    g->Data4[4] = 0x00;
    g->Data4[5] = 0x00;
    g->Data4[6] = 0x01;
    g->Data4[7] = 0x51;                    // 337
    return 0; // S_OK
}
static long win_CoInitializeEx(void* pvReserved, uint32_t dwCoInit) {
    (void)pvReserved; (void)dwCoInit;
    return 0; // S_OK
}
static long win_CoInitialize(void* pvReserved) {
    (void)pvReserved;
    return 0; // S_OK
}
static void win_CoUninitialize(void) {}
static long win_PropVariantClear(void* pvar) {
    if (pvar) win_memset(pvar, 0, 24);
    return 0;
}

static void win_InitializeSRWLock(void* SRWLock) {
    if (SRWLock) *(uint64_t*)SRWLock = 0;
}
static void win_AcquireSRWLockExclusive(void* SRWLock) {
    if (SRWLock) *(uint64_t*)SRWLock = 1;
}
static void win_ReleaseSRWLockExclusive(void* SRWLock) {
    if (SRWLock) *(uint64_t*)SRWLock = 0;
}
static void win_AcquireSRWLockShared(void* SRWLock) {
    if (SRWLock) (*(uint64_t*)SRWLock)++;
}
static void win_ReleaseSRWLockShared(void* SRWLock) {
    if (SRWLock && *(uint64_t*)SRWLock) (*(uint64_t*)SRWLock)--;
}
static unsigned char win_TryAcquireSRWLockExclusive(void* SRWLock) {
    if (SRWLock && !*(uint64_t*)SRWLock) {
        *(uint64_t*)SRWLock = 1;
        return 1;
    }
    return 0;
}
static unsigned char win_TryAcquireSRWLockShared(void* SRWLock) {
    if (SRWLock) {
        (*(uint64_t*)SRWLock)++;
        return 1;
    }
    return 0;
}
static void win_InitializeConditionVariable(void* cv) {
    if (cv) *(uint64_t*)cv = 0;
}
static void win_WakeConditionVariable(void* cv) { (void)cv; }
static void win_WakeAllConditionVariable(void* cv) { (void)cv; }
static int win_SleepConditionVariableCS(void* cv, void* cs, uint32_t ms) {
    (void)cv; (void)cs; (void)ms;
    return 1;
}
static int win_SleepConditionVariableSRW(void* cv, void* srw, uint32_t ms, uint32_t flags) {
    (void)cv; (void)srw; (void)ms; (void)flags;
    return 1;
}

static int win_lstrcmpiW(const uint16_t* s1, const uint16_t* s2) {
    if (!s1 && !s2) return 0;
    if (!s1) return -1;
    if (!s2) return 1;
    while (*s1 && *s2) {
        uint16_t c1 = *s1;
        uint16_t c2 = *s2;
        if (c1 >= 'a' && c1 <= 'z') c1 -= 32;
        if (c2 >= 'a' && c2 <= 'z') c2 -= 32;
        if (c1 != c2) return (int)c1 - (int)c2;
        s1++; s2++;
    }
    uint16_t c1 = *s1;
    uint16_t c2 = *s2;
    if (c1 >= 'a' && c1 <= 'z') c1 -= 32;
    if (c2 >= 'a' && c2 <= 'z') c2 -= 32;
    return (int)c1 - (int)c2;
}

static int win_lstrcmpW(const uint16_t* s1, const uint16_t* s2) {
    if (!s1 && !s2) return 0;
    if (!s1) return -1;
    if (!s2) return 1;
    while (*s1 && (*s1 == *s2)) { s1++; s2++; }
    return (int)*s1 - (int)*s2;
}

static int win_lstrlenW(const uint16_t* s) {
    if (!s) return 0;
    int n = 0;
    while (s[n]) n++;
    return n;
}

static uint16_t* win_lstrcpyW(uint16_t* dst, const uint16_t* src) {
    if (!dst || !src) return dst;
    uint16_t* p = dst;
    while (*src) { *p++ = *src++; }
    *p = 0;
    return dst;
}

static uint16_t* win_lstrcatW(uint16_t* dst, const uint16_t* src) {
    if (!dst || !src) return dst;
    uint16_t* p = dst;
    while (*p) p++;
    while (*src) { *p++ = *src++; }
    *p = 0;
    return dst;
}

static int win_CompareStringOrdinal(const uint16_t* s1, int c1, const uint16_t* s2, int c2, int bIgnoreCase) {
    if (c1 < 0) c1 = win_lstrlenW(s1);
    if (c2 < 0) c2 = win_lstrlenW(s2);
    int len = (c1 < c2) ? c1 : c2;
    for (int i = 0; i < len; i++) {
        uint16_t ch1 = s1[i];
        uint16_t ch2 = s2[i];
        if (bIgnoreCase) {
            if (ch1 >= 'a' && ch1 <= 'z') ch1 -= 32;
            if (ch2 >= 'a' && ch2 <= 'z') ch2 -= 32;
        }
        if (ch1 < ch2) return 1; // CSTR_LESS_THAN
        if (ch1 > ch2) return 3; // CSTR_GREATER_THAN
    }
    if (c1 < c2) return 1; // CSTR_LESS_THAN
    if (c1 > c2) return 3; // CSTR_GREATER_THAN
    return 2; // CSTR_EQUAL
}

static uint16_t* win_CharUpperW(uint16_t* s) {
    if (!s) return 0;
    if ((uintptr_t)s < 0x10000) {
        uint16_t c = (uint16_t)(uintptr_t)s;
        if (c >= 'a' && c <= 'z') c -= 32;
        return (uint16_t*)(uintptr_t)c;
    }
    uint16_t* p = s;
    while (*p) {
        if (*p >= 'a' && *p <= 'z') *p -= 32;
        p++;
    }
    return s;
}

static uint16_t* win_CharLowerW(uint16_t* s) {
    if (!s) return 0;
    if ((uintptr_t)s < 0x10000) {
        uint16_t c = (uint16_t)(uintptr_t)s;
        if (c >= 'A' && c <= 'Z') c += 32;
        return (uint16_t*)(uintptr_t)c;
    }
    uint16_t* p = s;
    while (*p) {
        if (*p >= 'A' && *p <= 'Z') *p += 32;
        p++;
    }
    return s;
}

static uint16_t* win_CharNextW(const uint16_t* s) {
    if (!s || !*s) return (uint16_t*)s;
    return (uint16_t*)(s + 1);
}

static uint16_t* win_CharPrevW(const uint16_t* start, const uint16_t* current) {
    if (!current || current <= start) return (uint16_t*)start;
    return (uint16_t*)(current - 1);
}

static int win_PathFileExistsA(const char* p) {
    if (!p || !*p) return 0;
    return 1;
}
static int win_PathFileExistsW(const uint16_t* p) {
    if (!p || !*p) return 0;
    return 1;
}

static const char* win_PathFindExtensionA(const char* p) {
    if (!p) return "";
    const char* dot = 0;
    while (*p) {
        if (*p == '.') dot = p;
        else if (*p == '\\' || *p == '/') dot = 0;
        p++;
    }
    return dot ? dot : p;
}

static const uint16_t* win_PathFindExtensionW(const uint16_t* p) {
    static const uint16_t empty[1] = { 0 };
    if (!p) return empty;
    const uint16_t* dot = 0;
    while (*p) {
        if (*p == '.') dot = p;
        else if (*p == '\\' || *p == '/') dot = 0;
        p++;
    }
    return dot ? dot : p;
}

static const char* win_PathFindFileNameA(const char* p) {
    if (!p) return "";
    const char* last = p;
    while (*p) {
        if (*p == '\\' || *p == '/') last = p + 1;
        p++;
    }
    return last;
}

static const uint16_t* win_PathFindFileNameW(const uint16_t* p) {
    static const uint16_t empty[1] = { 0 };
    if (!p) return empty;
    const uint16_t* last = p;
    while (*p) {
        if (*p == '\\' || *p == '/') last = p + 1;
        p++;
    }
    return last;
}

static int win_PathIsRelativeA(const char* p) {
    if (!p || !*p) return 1;
    if (p[0] == '\\' || p[0] == '/') return 0;
    if (p[0] && p[1] == ':') return 0;
    return 1;
}

static int win_PathIsRelativeW(const uint16_t* p) {
    if (!p || !*p) return 1;
    if (p[0] == '\\' || p[0] == '/') return 0;
    if (p[0] && p[1] == ':') return 0;
    return 1;
}

static int win_PathIsFileSpecA(const char* p) {
    if (!p || !*p) return 0;
    while (*p) {
        if (*p == '\\' || *p == '/' || *p == ':') return 0;
        p++;
    }
    return 1;
}

static int win_PathIsFileSpecW(const uint16_t* p) {
    if (!p || !*p) return 0;
    while (*p) {
        if (*p == '\\' || *p == '/' || *p == ':') return 0;
        p++;
    }
    return 1;
}

static char* win_PathCombineA(char* dest, const char* dir, const char* file) {
    if (!dest) return 0;
    dest[0] = 0;
    if (!dir && !file) return 0;
    if (!dir || !*dir) {
        if (file) win_strncpy(dest, file, 260);
        return dest;
    }
    if (!file || !*file) {
        win_strncpy(dest, dir, 260);
        return dest;
    }
    win_strncpy(dest, dir, 260);
    uint32_t len = (uint32_t)win_strlen(dest);
    if (len && dest[len - 1] != '\\' && dest[len - 1] != '/' && len + 1 < 260) {
        dest[len++] = '\\';
        dest[len] = 0;
    }
    while (*file == '\\' || *file == '/') file++;
    win_strncat(dest, file, 260 - len - 1);
    return dest;
}

static uint16_t* win_PathCombineW(uint16_t* dest, const uint16_t* dir, const uint16_t* file) {
    if (!dest) return 0;
    dest[0] = 0;
    if (!dir && !file) return 0;
    if (!dir || !*dir) {
        if (file) win_lstrcpyW(dest, file);
        return dest;
    }
    if (!file || !*file) {
        win_lstrcpyW(dest, dir);
        return dest;
    }
    win_lstrcpyW(dest, dir);
    int len = win_lstrlenW(dest);
    if (len && dest[len - 1] != '\\' && dest[len - 1] != '/') {
        dest[len++] = '\\';
        dest[len] = 0;
    }
    while (*file == '\\' || *file == '/') file++;
    win_lstrcatW(dest, file);
    return dest;
}

static void win_PathStripPathA(char* p) {
    if (!p) return;
    const char* fn = win_PathFindFileNameA(p);
    if (fn != p) {
        win_strncpy(p, fn, 260);
    }
}

static void win_PathStripPathW(uint16_t* p) {
    if (!p) return;
    const uint16_t* fn = win_PathFindFileNameW(p);
    if (fn != p) {
        win_lstrcpyW(p, fn);
    }
}

static long win_SHStrDupW(const uint16_t* psz, void** ppwsz) {
    if (!ppwsz) return 0x80070057L; // E_INVALIDARG
    *ppwsz = 0;
    if (!psz) return 0;
    int len = win_lstrlenW(psz);
    uint16_t* copy = (uint16_t*)k_comalloc((uint64_t)(len + 1) * 2);
    if (!copy) return 0x8007000EL; // E_OUTOFMEMORY
    win_lstrcpyW(copy, psz);
    *ppwsz = copy;
    return 0; // S_OK
}

static long win_SHStrDupA(const char* psz, void** ppwsz) {
    if (!ppwsz) return 0x80070057L;
    *ppwsz = 0;
    if (!psz) return 0;
    uint32_t len = (uint32_t)win_strlen(psz);
    uint16_t* copy = (uint16_t*)k_comalloc((uint64_t)(len + 1) * 2);
    if (!copy) return 0x8007000EL;
    for (uint32_t i = 0; i < len; i++) copy[i] = (uint16_t)(unsigned char)psz[i];
    copy[len] = 0;
    *ppwsz = copy;
    return 0;
}

static int win_IsProcessorFeaturePresent(uint32_t feature) {
    if (feature == 2 || feature == 3 || feature == 6 || feature == 7 ||
        feature == 10 || feature == 12 || feature == 13 || feature == 14 ||
        feature == 15 || feature == 16 || feature == 20 || feature == 23 ||
        feature == 24 || feature == 25 || feature == 26 || feature == 27) {
        return 1;
    }
    return 0;
}

/* =========================================================================
 * Phase 6: Memory-Mapped Files & System/Processor Telemetry Subsystem
 * ========================================================================= */
#define WIN32_MAP_BASE 0x17000ull
#define WIN32_MAP_MAX  16

typedef struct {
    int used;
    void* file_h;        /* original file handle or INVALID_HANDLE_VALUE */
    char name[64];
    uint32_t flProtect;
    uint64_t max_size;
    uint8_t* mem;
    int owns_mem;
    int is_file_backed;
} amni_file_map_t;

static amni_file_map_t g_file_maps[WIN32_MAP_MAX];

static int map_close(void* h) {
    uint64_t val = (uint64_t)(uintptr_t)h;
    if (val >= WIN32_MAP_BASE && val < WIN32_MAP_BASE + WIN32_MAP_MAX) {
        int slot = (int)(val - WIN32_MAP_BASE);
        if (g_file_maps[slot].used) {
            if (g_file_maps[slot].owns_mem && g_file_maps[slot].mem) {
                xfree(g_file_maps[slot].mem);
                g_file_maps[slot].mem = 0;
            }
            g_file_maps[slot].used = 0;
            return 1;
        }
    }
    return 0;
}

static void* win_CreateFileMappingA(void* hFile, void* lpSec, uint32_t flProtect,
                                    uint32_t dwMaxSizeHigh, uint32_t dwMaxSizeLow,
                                    const char* lpName) {
    (void)lpSec;
    if (lpName && lpName[0]) {
        for (int i = 0; i < WIN32_MAP_MAX; i++) {
            if (g_file_maps[i].used && streq(g_file_maps[i].name, lpName)) {
                win_SetLastError(183); /* ERROR_ALREADY_EXISTS */
                return (void*)(uintptr_t)(WIN32_MAP_BASE + (uint64_t)i);
            }
        }
    }

    int slot = -1;
    for (int i = 0; i < WIN32_MAP_MAX; i++) {
        if (!g_file_maps[i].used) { slot = i; break; }
    }
    if (slot < 0) {
        win_SetLastError(8); /* ERROR_NOT_ENOUGH_MEMORY */
        return 0;
    }

    uint64_t max_size = ((uint64_t)dwMaxSizeHigh << 32) | dwMaxSizeLow;
    amni_file_map_t* m = &g_file_maps[slot];
    m->used = 1;
    m->flProtect = flProtect;
    m->file_h = hFile;
    int k = 0; if (lpName) while (lpName[k] && k < 63) { m->name[k] = lpName[k]; k++; }
    m->name[k] = 0;

    int is_anon = (hFile == (void*)(uintptr_t)~0ull || hFile == (void*)(uintptr_t)0xFFFFFFFFu || hFile == 0);
    if (is_anon) {
        if (max_size == 0) max_size = 65536;
        m->max_size = max_size;
        m->mem = (uint8_t*)xmalloc(max_size);
        if (!m->mem) {
            m->used = 0;
            win_SetLastError(8);
            return 0;
        }
        for (uint64_t b = 0; b < max_size; b++) m->mem[b] = 0;
        m->owns_mem = 1;
        m->is_file_backed = 0;
    } else {
        winfile_t* f = wf_get(hFile);
        if (!f) {
            m->used = 0;
            win_SetLastError(6); /* ERROR_INVALID_HANDLE */
            return 0;
        }
        if (max_size == 0) max_size = f->len;
        if (max_size == 0) max_size = 4096;
        if (max_size > sizeof(f->buf)) max_size = sizeof(f->buf);
        if (f->len < max_size) f->len = (uint32_t)max_size;
        m->max_size = max_size;
        m->mem = f->buf;
        m->owns_mem = 0;
        m->is_file_backed = 1;
    }

    win_SetLastError(0);
    return (void*)(uintptr_t)(WIN32_MAP_BASE + (uint64_t)slot);
}

static void* win_CreateFileMappingW(void* hFile, void* lpSec, uint32_t flProtect,
                                    uint32_t dwMaxSizeHigh, uint32_t dwMaxSizeLow,
                                    const uint16_t* lpName) {
    char name_buf[64]; int i = 0;
    if (lpName) while (lpName[i] && i < 63) { name_buf[i] = (char)(lpName[i] & 0xFF); i++; }
    name_buf[i] = 0;
    return win_CreateFileMappingA(hFile, lpSec, flProtect, dwMaxSizeHigh, dwMaxSizeLow, lpName ? name_buf : 0);
}

static void* win_OpenFileMappingA(uint32_t dwDesiredAccess, int bInheritHandle, const char* lpName) {
    (void)dwDesiredAccess; (void)bInheritHandle;
    if (lpName && lpName[0]) {
        for (int i = 0; i < WIN32_MAP_MAX; i++) {
            if (g_file_maps[i].used && streq(g_file_maps[i].name, lpName)) {
                win_SetLastError(0);
                return (void*)(uintptr_t)(WIN32_MAP_BASE + (uint64_t)i);
            }
        }
    }
    win_SetLastError(2); /* ERROR_FILE_NOT_FOUND */
    return 0;
}

static void* win_OpenFileMappingW(uint32_t dwDesiredAccess, int bInheritHandle, const uint16_t* lpName) {
    char name_buf[64]; int i = 0;
    if (lpName) while (lpName[i] && i < 63) { name_buf[i] = (char)(lpName[i] & 0xFF); i++; }
    name_buf[i] = 0;
    return win_OpenFileMappingA(dwDesiredAccess, bInheritHandle, lpName ? name_buf : 0);
}

static void* win_MapViewOfFile(void* hFileMappingObject, uint32_t dwDesiredAccess,
                               uint32_t dwFileOffsetHigh, uint32_t dwFileOffsetLow,
                               uint64_t dwNumberOfBytesToMap) {
    (void)dwDesiredAccess; (void)dwNumberOfBytesToMap;
    uint64_t val = (uint64_t)(uintptr_t)hFileMappingObject;
    if (val < WIN32_MAP_BASE || val >= WIN32_MAP_BASE + WIN32_MAP_MAX) {
        win_SetLastError(6);
        return 0;
    }
    int slot = (int)(val - WIN32_MAP_BASE);
    if (!g_file_maps[slot].used || !g_file_maps[slot].mem) {
        win_SetLastError(6);
        return 0;
    }
    uint64_t offset = ((uint64_t)dwFileOffsetHigh << 32) | dwFileOffsetLow;
    if (offset >= g_file_maps[slot].max_size) {
        win_SetLastError(87);
        return 0;
    }
    win_SetLastError(0);
    return (void*)(g_file_maps[slot].mem + offset);
}

static void* win_MapViewOfFileEx(void* hFileMappingObject, uint32_t dwDesiredAccess,
                                 uint32_t dwFileOffsetHigh, uint32_t dwFileOffsetLow,
                                 uint64_t dwNumberOfBytesToMap, void* lpBaseAddress) {
    (void)lpBaseAddress;
    return win_MapViewOfFile(hFileMappingObject, dwDesiredAccess, dwFileOffsetHigh, dwFileOffsetLow, dwNumberOfBytesToMap);
}

static int win_UnmapViewOfFile(const void* lpBaseAddress) {
    (void)lpBaseAddress;
    return 1;
}

static int win_FlushViewOfFile(const void* lpBaseAddress, uint64_t dwNumberOfBytesToFlush) {
    (void)lpBaseAddress; (void)dwNumberOfBytesToFlush;
    return 1;
}

static int win_GetProcessTimes(void* hProcess, uint64_t* lpCreationTime, uint64_t* lpExitTime,
                               uint64_t* lpKernelTime, uint64_t* lpUserTime) {
    (void)hProcess;
    if (lpCreationTime) *lpCreationTime = 0x01D0000000000000ull;
    if (lpExitTime) *lpExitTime = 0;
    if (lpKernelTime) *lpKernelTime = 170000ull;
    if (lpUserTime) *lpUserTime = 337000ull;
    return 1;
}

static int win_GetThreadTimes(void* hThread, uint64_t* lpCreationTime, uint64_t* lpExitTime,
                              uint64_t* lpKernelTime, uint64_t* lpUserTime) {
    (void)hThread;
    if (lpCreationTime) *lpCreationTime = 0x01D0000000000000ull;
    if (lpExitTime) *lpExitTime = 0;
    if (lpKernelTime) *lpKernelTime = 170000ull;
    if (lpUserTime) *lpUserTime = 337000ull;
    return 1;
}

static uint32_t win_GetCurrentProcessorNumber(void) {
    return 0;
}

static int win_GetLogicalProcessorInformation(void* Buffer, uint32_t* ReturnedLength) {
    if (!ReturnedLength) { win_SetLastError(87); return 0; }
    uint32_t needed = 32;
    if (!Buffer || *ReturnedLength < needed) {
        *ReturnedLength = needed;
        win_SetLastError(122); /* ERROR_INSUFFICIENT_BUFFER */
        return 0;
    }
    uint8_t* p = (uint8_t*)Buffer;
    for (uint32_t i = 0; i < needed; i++) p[i] = 0;
    *(uint64_t*)(p + 0) = 1ull;
    *(uint32_t*)(p + 8) = 0;
    *ReturnedLength = needed;
    return 1;
}

/* =========================================================================
 * Phase 7: Winsock 2 Subsystem (ws2_32.dll / wsock32.dll)
 * ========================================================================= */
#define WIN32_SOCK_BASE 0x27000ull
#define AMNI_MAX_SOCKETS 32
#define AMNI_SOCK_BUF_SIZE 4096

#define AMNI_AF_UNSPEC 0
#define AMNI_AF_INET   2
#define AMNI_AF_INET6  23

#define AMNI_SOCK_STREAM 1
#define AMNI_SOCK_DGRAM  2

#define AMNI_IPPROTO_TCP 6
#define AMNI_IPPROTO_UDP 17

#define AMNI_SOCK_STATE_CLOSED     0
#define AMNI_SOCK_STATE_BOUND      1
#define AMNI_SOCK_STATE_LISTENING  2
#define AMNI_SOCK_STATE_CONNECTED  3

typedef struct {
    int in_use;
    int af;
    int type;
    int protocol;
    int state;
    uint32_t bind_ip;
    uint16_t bind_port;
    uint32_t peer_ip;
    uint16_t peer_port;
    int peer_sock_idx;
    int nonblocking;
    amni_sync_obj_t* event_obj;
    uint8_t rx_buf[AMNI_SOCK_BUF_SIZE];
    uint32_t rx_head;
    uint32_t rx_tail;
    uint32_t rx_len;
    int backlog[8];
    int backlog_count;
} amni_socket_t;

static amni_socket_t g_socks[AMNI_MAX_SOCKETS];
static int g_socks_inited = 0;
static int g_wsa_last_error = 0;

static void socks_init_if_needed(void) {
    if (g_socks_inited) return;
    g_socks_inited = 1;
    win_memset(g_socks, 0, sizeof(g_socks));
    for (int i = 0; i < AMNI_MAX_SOCKETS; i++) {
        g_socks[i].peer_sock_idx = -1;
    }
}

static amni_socket_t* sock_get(void* h) {
    uintptr_t v = (uintptr_t)h;
    if (v < WIN32_SOCK_BASE + 1) return 0;
    uintptr_t off = v - (WIN32_SOCK_BASE + 1);
    if (off % 17 != 0) return 0;
    uint32_t idx = (uint32_t)(off / 17);
    if (idx >= AMNI_MAX_SOCKETS || !g_socks[idx].in_use) return 0;
    return &g_socks[idx];
}

static int sock_index(void* h) {
    uintptr_t v = (uintptr_t)h;
    if (v < WIN32_SOCK_BASE + 1) return -1;
    uintptr_t off = v - (WIN32_SOCK_BASE + 1);
    if (off % 17 != 0) return -1;
    uint32_t idx = (uint32_t)(off / 17);
    if (idx >= AMNI_MAX_SOCKETS || !g_socks[idx].in_use) return -1;
    return (int)idx;
}

static void* sock_handle(int idx) {
    return (void*)(uintptr_t)(WIN32_SOCK_BASE + (uint64_t)idx * 17 + 1);
}

static int sock_close(void* h) {
    int idx = sock_index(h);
    if (idx < 0) return 0;
    amni_socket_t* s = &g_socks[idx];
    if (s->peer_sock_idx >= 0 && s->peer_sock_idx < AMNI_MAX_SOCKETS) {
        g_socks[s->peer_sock_idx].peer_sock_idx = -1;
    }
    s->in_use = 0;
    return 1;
}

static int win_WSAStartup(uint16_t wVersionRequired, void* lpWSAData) {
    (void)wVersionRequired;
    socks_init_if_needed();
    if (lpWSAData) {
        uint8_t* p = (uint8_t*)lpWSAData;
        win_memset(p, 0, 400);
        *(uint16_t*)(p + 0) = 0x0202; /* Version 2.2 */
        *(uint16_t*)(p + 2) = 0x0202; /* HighVersion 2.2 */
        const char* desc = "Amni Winsock 2.2 Subsystem";
        int i = 0; while (desc[i] && i < 256) { p[4 + i] = (uint8_t)desc[i]; i++; } p[4 + i] = 0;
        const char* status = "Running";
        i = 0; while (status[i] && i < 128) { p[261 + i] = (uint8_t)status[i]; i++; } p[261 + i] = 0;
    }
    g_wsa_last_error = 0;
    return 0;
}

static int win_WSACleanup(void) {
    return 0;
}

static int win_WSAGetLastError(void) {
    return g_wsa_last_error;
}

static void win_WSASetLastError(int iError) {
    g_wsa_last_error = iError;
}

static void* win_socket(int af, int type, int protocol) {
    socks_init_if_needed();
    int slot = -1;
    for (int i = 0; i < AMNI_MAX_SOCKETS; i++) {
        if (!g_socks[i].in_use) { slot = i; break; }
    }
    if (slot < 0) {
        g_wsa_last_error = 10055; /* WSAENOBUFS */
        return (void*)(uintptr_t)(~0ull);
    }
    amni_socket_t* s = &g_socks[slot];
    win_memset(s, 0, sizeof(*s));
    s->in_use = 1;
    s->af = af;
    s->type = type;
    s->protocol = protocol;
    s->state = AMNI_SOCK_STATE_CLOSED;
    s->peer_sock_idx = -1;
    return sock_handle(slot);
}

static int win_closesocket(void* s) {
    if (!sock_close(s)) {
        g_wsa_last_error = 10038; /* WSAENOTSOCK */
        return -1;
    }
    return 0;
}

static int win_bind(void* s, const void* name, int namelen) {
    (void)namelen;
    amni_socket_t* sk = sock_get(s);
    if (!sk) { g_wsa_last_error = 10038; return -1; }
    if (name) {
        const uint8_t* p = (const uint8_t*)name;
        sk->bind_port = *(const uint16_t*)(p + 2);
        sk->bind_ip = *(const uint32_t*)(p + 4);
    }
    sk->state = AMNI_SOCK_STATE_BOUND;
    return 0;
}

static int win_listen(void* s, int backlog) {
    (void)backlog;
    amni_socket_t* sk = sock_get(s);
    if (!sk) { g_wsa_last_error = 10038; return -1; }
    sk->state = AMNI_SOCK_STATE_LISTENING;
    sk->backlog_count = 0;
    return 0;
}

static int win_connect(void* s, const void* name, int namelen) {
    (void)namelen;
    amni_socket_t* cli = sock_get(s);
    if (!cli) { g_wsa_last_error = 10038; return -1; }
    if (!name) { g_wsa_last_error = 10014; return -1; }
    const uint8_t* p = (const uint8_t*)name;
    uint16_t target_port = *(const uint16_t*)(p + 2);
    uint32_t target_ip = *(const uint32_t*)(p + 4);

    int srv_idx = -1;
    for (int i = 0; i < AMNI_MAX_SOCKETS; i++) {
        if (g_socks[i].in_use && g_socks[i].state == AMNI_SOCK_STATE_LISTENING && g_socks[i].bind_port == target_port) {
            srv_idx = i;
            break;
        }
    }
    if (srv_idx < 0) {
        for (int i = 0; i < AMNI_MAX_SOCKETS; i++) {
            if (g_socks[i].in_use && g_socks[i].state == AMNI_SOCK_STATE_LISTENING) {
                srv_idx = i;
                break;
            }
        }
    }
    if (srv_idx < 0) {
        g_wsa_last_error = 10061; /* WSAECONNREFUSED */
        return -1;
    }

    int srv_conn_idx = -1;
    for (int i = 0; i < AMNI_MAX_SOCKETS; i++) {
        if (!g_socks[i].in_use) { srv_conn_idx = i; break; }
    }
    if (srv_conn_idx < 0) {
        g_wsa_last_error = 10055;
        return -1;
    }

    int cli_idx = sock_index(s);
    amni_socket_t* srv_conn = &g_socks[srv_conn_idx];
    win_memset(srv_conn, 0, sizeof(*srv_conn));
    srv_conn->in_use = 1;
    srv_conn->af = cli->af;
    srv_conn->type = cli->type;
    srv_conn->protocol = cli->protocol;
    srv_conn->state = AMNI_SOCK_STATE_CONNECTED;
    srv_conn->bind_ip = g_socks[srv_idx].bind_ip;
    srv_conn->bind_port = g_socks[srv_idx].bind_port;
    srv_conn->peer_ip = cli->bind_ip ? cli->bind_ip : 0x0100007f;
    srv_conn->peer_port = cli->bind_port ? cli->bind_port : 0x1717;
    srv_conn->peer_sock_idx = cli_idx;

    cli->state = AMNI_SOCK_STATE_CONNECTED;
    cli->peer_ip = target_ip;
    cli->peer_port = target_port;
    cli->peer_sock_idx = srv_conn_idx;

    amni_socket_t* srv = &g_socks[srv_idx];
    if (srv->backlog_count < 8) {
        srv->backlog[srv->backlog_count++] = srv_conn_idx;
    }
    if (srv->event_obj) {
        srv->event_obj->signaled = 1;
    }

    g_wsa_last_error = 0;
    return 0;
}

static void* win_accept(void* s, void* addr, int* addrlen) {
    amni_socket_t* srv = sock_get(s);
    if (!srv) { g_wsa_last_error = 10038; return (void*)(uintptr_t)(~0ull); }
    if (srv->backlog_count == 0) {
        g_wsa_last_error = 10035; /* WSAEWOULDBLOCK */
        return (void*)(uintptr_t)(~0ull);
    }
    int conn_idx = srv->backlog[0];
    for (int i = 0; i < srv->backlog_count - 1; i++) {
        srv->backlog[i] = srv->backlog[i + 1];
    }
    srv->backlog_count--;

    if (addr && addrlen && *addrlen >= 16) {
        uint8_t* p = (uint8_t*)addr;
        win_memset(p, 0, 16);
        *(uint16_t*)(p + 0) = (uint16_t)g_socks[conn_idx].af;
        *(uint16_t*)(p + 2) = g_socks[conn_idx].peer_port;
        *(uint32_t*)(p + 4) = g_socks[conn_idx].peer_ip;
        *addrlen = 16;
    }
    g_wsa_last_error = 0;
    return sock_handle(conn_idx);
}

static int win_send(void* s, const char* buf, int len, int flags) {
    (void)flags;
    amni_socket_t* sk = sock_get(s);
    if (!sk) { g_wsa_last_error = 10038; return -1; }
    if (sk->peer_sock_idx < 0 || !g_socks[sk->peer_sock_idx].in_use) {
        g_wsa_last_error = 10057; /* WSAENOTCONN */
        return -1;
    }
    amni_socket_t* peer = &g_socks[sk->peer_sock_idx];
    int written = 0;
    while (written < len && peer->rx_len < AMNI_SOCK_BUF_SIZE) {
        peer->rx_buf[peer->rx_head] = (uint8_t)buf[written++];
        peer->rx_head = (peer->rx_head + 1) % AMNI_SOCK_BUF_SIZE;
        peer->rx_len++;
    }
    if (peer->event_obj) {
        peer->event_obj->signaled = 1;
    }
    return written;
}

static int win_recv(void* s, char* buf, int len, int flags) {
    (void)flags;
    amni_socket_t* sk = sock_get(s);
    if (!sk) { g_wsa_last_error = 10038; return -1; }
    if (sk->rx_len == 0) {
        if (sk->peer_sock_idx < 0 || !g_socks[sk->peer_sock_idx].in_use) {
            return 0; /* EOF */
        }
        if (sk->nonblocking) {
            g_wsa_last_error = 10035; /* WSAEWOULDBLOCK */
            return -1;
        }
        return 0;
    }
    int read_bytes = 0;
    while (read_bytes < len && sk->rx_len > 0) {
        buf[read_bytes++] = (char)sk->rx_buf[sk->rx_tail];
        sk->rx_tail = (sk->rx_tail + 1) % AMNI_SOCK_BUF_SIZE;
        sk->rx_len--;
    }
    return read_bytes;
}

static int win_sendto(void* s, const char* buf, int len, int flags, const void* to, int tolen) {
    (void)to; (void)tolen;
    return win_send(s, buf, len, flags);
}

static int win_recvfrom(void* s, char* buf, int len, int flags, void* from, int* fromlen) {
    int ret = win_recv(s, buf, len, flags);
    if (ret >= 0 && from && fromlen && *fromlen >= 16) {
        amni_socket_t* sk = sock_get(s);
        uint8_t* p = (uint8_t*)from;
        win_memset(p, 0, 16);
        if (sk) {
            *(uint16_t*)(p + 0) = (uint16_t)sk->af;
            *(uint16_t*)(p + 2) = sk->peer_port;
            *(uint32_t*)(p + 4) = sk->peer_ip;
        }
        *fromlen = 16;
    }
    return ret;
}

typedef struct {
    uint32_t fd_count;
    void* fd_array[64];
} win_fd_set_t;

static int win_select(int nfds, void* readfds, void* writefds, void* exceptfds, const void* timeout) {
    (void)nfds; (void)timeout;
    int total_ready = 0;
    if (readfds) {
        win_fd_set_t* rf = (win_fd_set_t*)readfds;
        uint32_t out_count = 0;
        for (uint32_t i = 0; i < rf->fd_count; i++) {
            amni_socket_t* sk = sock_get(rf->fd_array[i]);
            if (sk) {
                int ready = 0;
                if (sk->state == AMNI_SOCK_STATE_LISTENING) {
                    if (sk->backlog_count > 0) ready = 1;
                } else {
                    if (sk->rx_len > 0 || (sk->peer_sock_idx >= 0 && !g_socks[sk->peer_sock_idx].in_use)) ready = 1;
                }
                if (ready) {
                    rf->fd_array[out_count++] = rf->fd_array[i];
                }
            }
        }
        rf->fd_count = out_count;
        total_ready += (int)out_count;
    }
    if (writefds) {
        win_fd_set_t* wf = (win_fd_set_t*)writefds;
        uint32_t out_count = 0;
        for (uint32_t i = 0; i < wf->fd_count; i++) {
            amni_socket_t* sk = sock_get(wf->fd_array[i]);
            if (sk && (sk->state == AMNI_SOCK_STATE_CONNECTED || sk->state == AMNI_SOCK_STATE_BOUND)) {
                wf->fd_array[out_count++] = wf->fd_array[i];
            }
        }
        wf->fd_count = out_count;
        total_ready += (int)out_count;
    }
    if (exceptfds) {
        win_fd_set_t* ef = (win_fd_set_t*)exceptfds;
        ef->fd_count = 0;
    }
    return total_ready;
}

static int win_ioctlsocket(void* s, long cmd, uint32_t* argp) {
    amni_socket_t* sk = sock_get(s);
    if (!sk) { g_wsa_last_error = 10038; return -1; }
    if (!argp) { g_wsa_last_error = 10014; return -1; }
    if (cmd == (long)0x8004667e || cmd == (long)0x8004667eUL) { /* FIONBIO */
        sk->nonblocking = (*argp != 0);
        return 0;
    }
    if (cmd == (long)0x4004667f || cmd == (long)0x4004667fUL) { /* FIONREAD */
        *argp = sk->rx_len;
        return 0;
    }
    return 0;
}

static int win_setsockopt(void* s, int level, int optname, const char* optval, int optlen) {
    (void)s; (void)level; (void)optname; (void)optval; (void)optlen;
    return 0;
}

static int win_getsockopt(void* s, int level, int optname, char* optval, int* optlen) {
    (void)s; (void)level; (void)optname;
    if (optval && optlen && *optlen >= 4) {
        *(uint32_t*)optval = 1;
        *optlen = 4;
    }
    return 0;
}

static int win_getsockname(void* s, void* name, int* namelen) {
    amni_socket_t* sk = sock_get(s);
    if (!sk) { g_wsa_last_error = 10038; return -1; }
    if (name && namelen && *namelen >= 16) {
        uint8_t* p = (uint8_t*)name;
        win_memset(p, 0, 16);
        *(uint16_t*)(p + 0) = (uint16_t)sk->af;
        *(uint16_t*)(p + 2) = sk->bind_port;
        *(uint32_t*)(p + 4) = sk->bind_ip;
        *namelen = 16;
    }
    return 0;
}

static int win_getpeername(void* s, void* name, int* namelen) {
    amni_socket_t* sk = sock_get(s);
    if (!sk) { g_wsa_last_error = 10038; return -1; }
    if (name && namelen && *namelen >= 16) {
        uint8_t* p = (uint8_t*)name;
        win_memset(p, 0, 16);
        *(uint16_t*)(p + 0) = (uint16_t)sk->af;
        *(uint16_t*)(p + 2) = sk->peer_port;
        *(uint32_t*)(p + 4) = sk->peer_ip;
        *namelen = 16;
    }
    return 0;
}

static uint16_t win_htons(uint16_t x) {
    return (uint16_t)((x << 8) | (x >> 8));
}
static uint16_t win_ntohs(uint16_t x) {
    return (uint16_t)((x << 8) | (x >> 8));
}
static uint32_t win_htonl(uint32_t x) {
    return (((x & 0xFF000000u) >> 24) | ((x & 0x00FF0000u) >> 8) |
            ((x & 0x0000FF00u) << 8)  | ((x & 0x000000FFu) << 24));
}
static uint32_t win_ntohl(uint32_t x) {
    return win_htonl(x);
}

static uint32_t win_inet_addr(const char* cp) {
    if (!cp) return 0xFFFFFFFFu;
    uint32_t parts[4] = {0, 0, 0, 0};
    int part_idx = 0;
    while (*cp) {
        if (*cp >= '0' && *cp <= '9') {
            parts[part_idx] = parts[part_idx] * 10 + (uint32_t)(*cp - '0');
            if (parts[part_idx] > 255) return 0xFFFFFFFFu;
        } else if (*cp == '.') {
            part_idx++;
            if (part_idx > 3) return 0xFFFFFFFFu;
        } else {
            return 0xFFFFFFFFu;
        }
        cp++;
    }
    if (part_idx != 3) return 0xFFFFFFFFu;
    return (parts[0] & 0xFF) | ((parts[1] & 0xFF) << 8) | ((parts[2] & 0xFF) << 16) | ((parts[3] & 0xFF) << 24);
}

static char g_inet_ntoa_buf[32];
static char* win_inet_ntoa(uint32_t in) {
    uint8_t octets[4];
    octets[0] = (uint8_t)(in & 0xFF);
    octets[1] = (uint8_t)((in >> 8) & 0xFF);
    octets[2] = (uint8_t)((in >> 16) & 0xFF);
    octets[3] = (uint8_t)((in >> 24) & 0xFF);
    char* p = g_inet_ntoa_buf;
    for (int i = 0; i < 4; i++) {
        uint8_t val = octets[i];
        if (val >= 100) { *p++ = (char)('0' + (val / 100)); val %= 100; *p++ = (char)('0' + (val / 10)); val %= 10; }
        else if (val >= 10) { *p++ = (char)('0' + (val / 10)); val %= 10; }
        *p++ = (char)('0' + val);
        if (i < 3) *p++ = '.';
    }
    *p = 0;
    return g_inet_ntoa_buf;
}

static struct {
    char* h_name;
    char** h_aliases;
    int16_t h_addrtype;
    int16_t h_length;
    char** h_addr_list;
    char* h_addrs[2];
    uint32_t addr;
    char name_buf[64];
} g_hostent_data;

static void* win_gethostbyname(const char* name) {
    g_hostent_data.h_name = g_hostent_data.name_buf;
    g_hostent_data.h_aliases = 0;
    g_hostent_data.h_addrtype = 2; /* AF_INET */
    g_hostent_data.h_length = 4;
    g_hostent_data.h_addr_list = g_hostent_data.h_addrs;
    g_hostent_data.h_addrs[0] = (char*)&g_hostent_data.addr;
    g_hostent_data.h_addrs[1] = 0;

    int k = 0;
    if (name) while (name[k] && k < 63) { g_hostent_data.name_buf[k] = name[k]; k++; }
    g_hostent_data.name_buf[k] = 0;

    if (name && (streq(name, "amni") || streq(name, "creed") || streq(name, "amni.org"))) {
        /* Creed Base-17 IP: 17.17.17.17 */
        g_hostent_data.addr = 0x11111111u;
    } else if (!name || streq(name, "localhost") || streq(name, "127.0.0.1") || streq(name, "loopback")) {
        g_hostent_data.addr = 0x0100007fu; /* 127.0.0.1 */
    } else {
        uint32_t a = win_inet_addr(name);
        g_hostent_data.addr = (a != 0xFFFFFFFFu) ? a : 0x0100007fu;
    }
    return &g_hostent_data;
}

typedef struct win_addrinfo_internal {
    int ai_flags;
    int ai_family;
    int ai_socktype;
    int ai_protocol;
    uint64_t ai_addrlen;
    char* ai_canonname;
    void* ai_addr;
    struct win_addrinfo_internal* ai_next;
    uint8_t sockaddr_storage[16];
} win_addrinfo_internal_t;

static win_addrinfo_internal_t g_ai_node;

static int win_getaddrinfo(const char* pNodeName, const char* pServiceName,
                           const void* pHints, void** ppResult) {
    (void)pHints;
    if (!ppResult) return 10014;
    win_memset(&g_ai_node, 0, sizeof(g_ai_node));
    g_ai_node.ai_family = 2; /* AF_INET */
    g_ai_node.ai_socktype = 1; /* SOCK_STREAM */
    g_ai_node.ai_protocol = 6; /* IPPROTO_TCP */
    g_ai_node.ai_addrlen = 16;
    g_ai_node.ai_addr = g_ai_node.sockaddr_storage;
    g_ai_node.ai_next = 0;

    uint16_t port = 0;
    if (pServiceName) {
        uint32_t p = 0;
        const char* s = pServiceName;
        while (*s >= '0' && *s <= '9') { p = p * 10 + (uint32_t)(*s - '0'); s++; }
        port = win_htons((uint16_t)p);
    }

    uint32_t ip = 0x0100007fu; /* 127.0.0.1 */
    if (pNodeName) {
        if (streq(pNodeName, "amni") || streq(pNodeName, "creed") || streq(pNodeName, "amni.org")) {
            ip = 0x11111111u; /* 17.17.17.17 */
        } else {
            uint32_t parsed = win_inet_addr(pNodeName);
            if (parsed != 0xFFFFFFFFu) ip = parsed;
        }
    }

    uint8_t* sa = g_ai_node.sockaddr_storage;
    *(uint16_t*)(sa + 0) = 2; /* AF_INET */
    *(uint16_t*)(sa + 2) = port;
    *(uint32_t*)(sa + 4) = ip;

    *ppResult = &g_ai_node;
    return 0;
}

static void win_freeaddrinfo(void* ai) {
    (void)ai;
}

static int win_shutdown(void* s, int how) {
    (void)s; (void)how;
    return 0;
}

static void* win_WSACreateEvent(void) {
    return win_CreateEventA(0, 1, 0, 0);
}
static int win_WSACloseEvent(void* hEvent) {
    return win_CloseHandle(hEvent);
}
static int win_WSASetEvent(void* hEvent) {
    return win_SetEvent(hEvent);
}
static int win_WSAResetEvent(void* hEvent) {
    return win_ResetEvent(hEvent);
}
static uint32_t win_WSAWaitForMultipleEvents(uint32_t cEvents, const void** lphEvents, int fWaitAll, uint32_t dwTimeout, int fAlertable) {
    return win_WaitForMultipleObjectsEx(cEvents, lphEvents, fWaitAll, dwTimeout, fAlertable);
}
static int win_WSAEventSelect(void* s, void* hEventObject, long lNetworkEvents) {
    (void)lNetworkEvents;
    amni_socket_t* sk = sock_get(s);
    if (!sk) { g_wsa_last_error = 10038; return -1; }
    sk->event_obj = sync_get(hEventObject);
    return 0;
}

/* =========================================================================
 * Phase 7: NTDLL Native Subsystem (ntdll.dll)
 * ========================================================================= */
typedef struct {
    uint16_t Length;
    uint16_t MaximumLength;
    uint16_t* Buffer;
} win_UNICODE_STRING;

typedef struct {
    uint16_t Length;
    uint16_t MaximumLength;
    char* Buffer;
} win_ANSI_STRING;

static void win_RtlInitUnicodeString(win_UNICODE_STRING* DestinationString, const uint16_t* SourceString) {
    if (!DestinationString) return;
    DestinationString->Buffer = (uint16_t*)SourceString;
    if (!SourceString) {
        DestinationString->Length = 0;
        DestinationString->MaximumLength = 0;
    } else {
        uint16_t len = 0;
        while (SourceString[len]) len++;
        DestinationString->Length = (uint16_t)(len * 2);
        DestinationString->MaximumLength = (uint16_t)((len + 1) * 2);
    }
}

static void win_RtlInitAnsiString(win_ANSI_STRING* DestinationString, const char* SourceString) {
    if (!DestinationString) return;
    DestinationString->Buffer = (char*)SourceString;
    if (!SourceString) {
        DestinationString->Length = 0;
        DestinationString->MaximumLength = 0;
    } else {
        uint16_t len = 0;
        while (SourceString[len]) len++;
        DestinationString->Length = len;
        DestinationString->MaximumLength = (uint16_t)(len + 1);
    }
}

static void win_RtlFreeUnicodeString(win_UNICODE_STRING* UnicodeString) {
    (void)UnicodeString;
}

static void win_RtlFreeAnsiString(win_ANSI_STRING* AnsiString) {
    (void)AnsiString;
}

static int32_t win_NtQuerySystemInformation(uint32_t SystemInformationClass, void* SystemInformation, uint32_t SystemInformationLength, uint32_t* ReturnLength) {
    (void)SystemInformationClass;
    if (SystemInformation && SystemInformationLength) {
        win_memset(SystemInformation, 0, SystemInformationLength);
    }
    if (ReturnLength) *ReturnLength = SystemInformationLength;
    return 0; /* STATUS_SUCCESS */
}

static int32_t win_NtQueryInformationProcess(void* ProcessHandle, uint32_t ProcessInformationClass, void* ProcessInformation, uint32_t ProcessInformationLength, uint32_t* ReturnLength) {
    (void)ProcessHandle; (void)ProcessInformationClass;
    if (ProcessInformation && ProcessInformationLength) {
        win_memset(ProcessInformation, 0, ProcessInformationLength);
    }
    if (ReturnLength) *ReturnLength = ProcessInformationLength;
    return 0; /* STATUS_SUCCESS */
}

static int32_t win_NtAllocateVirtualMemory(void* ProcessHandle, void** BaseAddress, uintptr_t ZeroBits, uint64_t* RegionSize, uint32_t AllocationType, uint32_t Protect) {
    (void)ProcessHandle; (void)ZeroBits;
    if (!BaseAddress || !RegionSize) return (int32_t)0xC000000D; /* STATUS_INVALID_PARAMETER */
    void* p = win_VirtualAlloc(*BaseAddress, *RegionSize ? *RegionSize : 4096, AllocationType, Protect);
    if (!p) return (int32_t)0xC0000017; /* STATUS_NO_MEMORY */
    *BaseAddress = p;
    return 0; /* STATUS_SUCCESS */
}

static int32_t win_NtFreeVirtualMemory(void* ProcessHandle, void** BaseAddress, uint64_t* RegionSize, uint32_t FreeType) {
    (void)ProcessHandle;
    if (!BaseAddress) return (int32_t)0xC000000D;
    win_VirtualFree(*BaseAddress, RegionSize ? *RegionSize : 0, FreeType);
    return 0;
}

static int32_t win_RtlGetVersion(void* lpVersionInformation) {
    return win_GetVersionExW(lpVersionInformation) ? 0 : (int32_t)0xC0000001;
}

static uint32_t win_RtlRandomEx(uint32_t* Seed) {
    static uint32_t s_seed = 0x17171717u;
    uint32_t* s = Seed ? Seed : &s_seed;
    *s = (*s * 1103515245u + 12345u) ^ 0x17171717u;
    return *s;
}

/* =========================================================================
 * Phase 8: WinINet Subsystem (wininet.dll)
 * ========================================================================= */
#define WIN32_INET_BASE 0x37000ull
#define AMNI_MAX_INET   16

#define AMNI_INET_TYPE_NONE    0
#define AMNI_INET_TYPE_SESSION 1
#define AMNI_INET_TYPE_CONNECT 2
#define AMNI_INET_TYPE_REQUEST 3

#define HTTP_QUERY_CONTENT_LENGTH     5
#define HTTP_QUERY_STATUS_CODE        19
#define HTTP_QUERY_RAW_HEADERS_CRLF   22
#define HTTP_QUERY_FLAG_NUMBER        0x20000000u

#define INTERNET_CONNECTION_LAN       0x02

typedef struct {
    int in_use;
    int type;
    char agent[128];
    char server_name[128];
    uint16_t port;
    char verb[16];
    char object_name[256];
    char full_url[256];
    uint32_t status_code;
    uint8_t buffer[4096];
    uint32_t content_len;
    uint32_t read_pos;
} amni_inet_t;

static amni_inet_t g_inet[AMNI_MAX_INET];

static amni_inet_t* inet_get(void* h) {
    uintptr_t v = (uintptr_t)h;
    if (v < WIN32_INET_BASE + 1) return 0;
    uintptr_t off = v - (WIN32_INET_BASE + 1);
    if (off % 17 != 0) return 0;
    uint32_t idx = (uint32_t)(off / 17);
    if (idx >= AMNI_MAX_INET || !g_inet[idx].in_use) return 0;
    return &g_inet[idx];
}

static int inet_index(void* h) {
    uintptr_t v = (uintptr_t)h;
    if (v < WIN32_INET_BASE + 1) return -1;
    uintptr_t off = v - (WIN32_INET_BASE + 1);
    if (off % 17 != 0) return -1;
    uint32_t idx = (uint32_t)(off / 17);
    if (idx >= AMNI_MAX_INET || !g_inet[idx].in_use) return -1;
    return (int)idx;
}

static void* inet_handle(int idx) {
    return (void*)(uintptr_t)(WIN32_INET_BASE + (uint64_t)idx * 17 + 1);
}

static int wininet_close(void* h) {
    int idx = inet_index(h);
    if (idx < 0) return 0;
    g_inet[idx].in_use = 0;
    return 1;
}

static void* win_InternetCloseHandle(void* h) {
    return wininet_close(h) ? (void*)1 : (void*)0;
}

static void* win_InternetOpenA(const char* lpszAgent, uint32_t dwAccessType, const char* lpszProxy, const char* lpszProxyBypass, uint32_t dwFlags) {
    (void)dwAccessType; (void)lpszProxy; (void)lpszProxyBypass; (void)dwFlags;
    int slot = -1;
    for (int i = 0; i < AMNI_MAX_INET; i++) {
        if (!g_inet[i].in_use) { slot = i; break; }
    }
    if (slot < 0) return 0;
    amni_inet_t* it = &g_inet[slot];
    win_memset(it, 0, sizeof(*it));
    it->in_use = 1;
    it->type = AMNI_INET_TYPE_SESSION;
    if (lpszAgent) {
        int i = 0; while (lpszAgent[i] && i < 127) { it->agent[i] = lpszAgent[i]; i++; }
        it->agent[i] = 0;
    }
    return inet_handle(slot);
}

static void* win_InternetOpenW(const uint16_t* lpszAgent, uint32_t dwAccessType, const uint16_t* lpszProxy, const uint16_t* lpszProxyBypass, uint32_t dwFlags) {
    (void)dwAccessType; (void)lpszProxy; (void)lpszProxyBypass; (void)dwFlags;
    int slot = -1;
    for (int i = 0; i < AMNI_MAX_INET; i++) {
        if (!g_inet[i].in_use) { slot = i; break; }
    }
    if (slot < 0) return 0;
    amni_inet_t* it = &g_inet[slot];
    win_memset(it, 0, sizeof(*it));
    it->in_use = 1;
    it->type = AMNI_INET_TYPE_SESSION;
    if (lpszAgent) {
        int i = 0; while (lpszAgent[i] && i < 127) { it->agent[i] = (char)(lpszAgent[i] & 0xFF); i++; }
        it->agent[i] = 0;
    }
    return inet_handle(slot);
}

static void* win_InternetConnectA(void* hInternet, const char* lpszServerName, uint16_t nServerPort, const char* lpszUserName, const char* lpszPassword, uint32_t dwService, uint32_t dwFlags, uint64_t dwContext) {
    (void)lpszUserName; (void)lpszPassword; (void)dwService; (void)dwFlags; (void)dwContext;
    amni_inet_t* session = inet_get(hInternet);
    if (!session) return 0;
    int slot = -1;
    for (int i = 0; i < AMNI_MAX_INET; i++) {
        if (!g_inet[i].in_use) { slot = i; break; }
    }
    if (slot < 0) return 0;
    amni_inet_t* conn = &g_inet[slot];
    win_memset(conn, 0, sizeof(*conn));
    conn->in_use = 1;
    conn->type = AMNI_INET_TYPE_CONNECT;
    conn->port = nServerPort ? nServerPort : 80;
    if (lpszServerName) {
        int i = 0; while (lpszServerName[i] && i < 127) { conn->server_name[i] = lpszServerName[i]; i++; }
        conn->server_name[i] = 0;
    }
    return inet_handle(slot);
}

static void* win_InternetConnectW(void* hInternet, const uint16_t* lpszServerName, uint16_t nServerPort, const uint16_t* lpszUserName, const uint16_t* lpszPassword, uint32_t dwService, uint32_t dwFlags, uint64_t dwContext) {
    (void)lpszUserName; (void)lpszPassword; (void)dwService; (void)dwFlags; (void)dwContext;
    amni_inet_t* session = inet_get(hInternet);
    if (!session) return 0;
    int slot = -1;
    for (int i = 0; i < AMNI_MAX_INET; i++) {
        if (!g_inet[i].in_use) { slot = i; break; }
    }
    if (slot < 0) return 0;
    amni_inet_t* conn = &g_inet[slot];
    win_memset(conn, 0, sizeof(*conn));
    conn->in_use = 1;
    conn->type = AMNI_INET_TYPE_CONNECT;
    conn->port = nServerPort ? nServerPort : 80;
    if (lpszServerName) {
        int i = 0; while (lpszServerName[i] && i < 127) { conn->server_name[i] = (char)(lpszServerName[i] & 0xFF); i++; }
        conn->server_name[i] = 0;
    }
    return inet_handle(slot);
}

static void* win_HttpOpenRequestA(void* hConnect, const char* lpszVerb, const char* lpszObjectName, const char* lpszVersion, const char* lpszReferrer, const char** lplpszAcceptTypes, uint32_t dwFlags, uint64_t dwContext) {
    (void)lpszVersion; (void)lpszReferrer; (void)lplpszAcceptTypes; (void)dwFlags; (void)dwContext;
    amni_inet_t* conn = inet_get(hConnect);
    if (!conn) return 0;
    int slot = -1;
    for (int i = 0; i < AMNI_MAX_INET; i++) {
        if (!g_inet[i].in_use) { slot = i; break; }
    }
    if (slot < 0) return 0;
    amni_inet_t* req = &g_inet[slot];
    win_memset(req, 0, sizeof(*req));
    req->in_use = 1;
    req->type = AMNI_INET_TYPE_REQUEST;
    int i = 0; while (conn->server_name[i] && i < 127) { req->server_name[i] = conn->server_name[i]; i++; } req->server_name[i] = 0;
    req->port = conn->port;
    if (lpszVerb && lpszVerb[0]) {
        i = 0; while (lpszVerb[i] && i < 15) { req->verb[i] = lpszVerb[i]; i++; } req->verb[i] = 0;
    } else {
        req->verb[0] = 'G'; req->verb[1] = 'E'; req->verb[2] = 'T'; req->verb[3] = 0;
    }
    if (lpszObjectName) {
        i = 0; while (lpszObjectName[i] && i < 255) { req->object_name[i] = lpszObjectName[i]; i++; } req->object_name[i] = 0;
    }
    return inet_handle(slot);
}

static void* win_HttpOpenRequestW(void* hConnect, const uint16_t* lpszVerb, const uint16_t* lpszObjectName, const uint16_t* lpszVersion, const uint16_t* lpszReferrer, const uint16_t** lplpszAcceptTypes, uint32_t dwFlags, uint64_t dwContext) {
    (void)lpszVersion; (void)lpszReferrer; (void)lplpszAcceptTypes; (void)dwFlags; (void)dwContext;
    amni_inet_t* conn = inet_get(hConnect);
    if (!conn) return 0;
    int slot = -1;
    for (int i = 0; i < AMNI_MAX_INET; i++) {
        if (!g_inet[i].in_use) { slot = i; break; }
    }
    if (slot < 0) return 0;
    amni_inet_t* req = &g_inet[slot];
    win_memset(req, 0, sizeof(*req));
    req->in_use = 1;
    req->type = AMNI_INET_TYPE_REQUEST;
    int i = 0; while (conn->server_name[i] && i < 127) { req->server_name[i] = conn->server_name[i]; i++; } req->server_name[i] = 0;
    req->port = conn->port;
    if (lpszVerb && lpszVerb[0]) {
        i = 0; while (lpszVerb[i] && i < 15) { req->verb[i] = (char)(lpszVerb[i] & 0xFF); i++; } req->verb[i] = 0;
    } else {
        req->verb[0] = 'G'; req->verb[1] = 'E'; req->verb[2] = 'T'; req->verb[3] = 0;
    }
    if (lpszObjectName) {
        i = 0; while (lpszObjectName[i] && i < 255) { req->object_name[i] = (char)(lpszObjectName[i] & 0xFF); i++; } req->object_name[i] = 0;
    }
    return inet_handle(slot);
}

static int win_HttpSendRequestA(void* hRequest, const char* lpszHeaders, uint32_t dwHeadersLength, void* lpOptional, uint32_t dwOptionalLength) {
    (void)lpszHeaders; (void)dwHeadersLength; (void)lpOptional; (void)dwOptionalLength;
    amni_inet_t* req = inet_get(hRequest);
    if (!req) return 0;
    req->status_code = 200;
    const char* default_payload = "AMNI_HTTP_PAYLOAD_17\r\n";
    uint32_t len = 0; while (default_payload[len]) len++;
    req->content_len = len;
    req->read_pos = 0;
    for (uint32_t i = 0; i < len && i < sizeof(req->buffer); i++) {
        req->buffer[i] = (uint8_t)default_payload[i];
    }
    return 1;
}

static int win_HttpSendRequestW(void* hRequest, const uint16_t* lpszHeaders, uint32_t dwHeadersLength, void* lpOptional, uint32_t dwOptionalLength) {
    (void)lpszHeaders; (void)dwHeadersLength; (void)lpOptional; (void)dwOptionalLength;
    amni_inet_t* req = inet_get(hRequest);
    if (!req) return 0;
    req->status_code = 200;
    const char* default_payload = "AMNI_HTTP_PAYLOAD_17\r\n";
    uint32_t len = 0; while (default_payload[len]) len++;
    req->content_len = len;
    req->read_pos = 0;
    for (uint32_t i = 0; i < len && i < sizeof(req->buffer); i++) {
        req->buffer[i] = (uint8_t)default_payload[i];
    }
    return 1;
}

static void* win_InternetOpenUrlA(void* hInternet, const char* lpszUrl, const char* lpszHeaders, uint32_t dwHeadersLength, uint32_t dwFlags, uint64_t dwContext) {
    (void)lpszHeaders; (void)dwHeadersLength; (void)dwFlags; (void)dwContext;
    amni_inet_t* session = inet_get(hInternet);
    if (!session) return 0;
    int slot = -1;
    for (int i = 0; i < AMNI_MAX_INET; i++) {
        if (!g_inet[i].in_use) { slot = i; break; }
    }
    if (slot < 0) return 0;
    amni_inet_t* req = &g_inet[slot];
    win_memset(req, 0, sizeof(*req));
    req->in_use = 1;
    req->type = AMNI_INET_TYPE_REQUEST;
    if (lpszUrl) {
        int i = 0; while (lpszUrl[i] && i < 255) { req->full_url[i] = lpszUrl[i]; i++; } req->full_url[i] = 0;
    }
    req->status_code = 200;
    const char* default_payload = "AMNI_HTTP_PAYLOAD_17\r\n";
    uint32_t len = 0; while (default_payload[len]) len++;
    req->content_len = len;
    req->read_pos = 0;
    for (uint32_t i = 0; i < len && i < sizeof(req->buffer); i++) {
        req->buffer[i] = (uint8_t)default_payload[i];
    }
    return inet_handle(slot);
}

static void* win_InternetOpenUrlW(void* hInternet, const uint16_t* lpszUrl, const uint16_t* lpszHeaders, uint32_t dwHeadersLength, uint32_t dwFlags, uint64_t dwContext) {
    (void)lpszHeaders; (void)dwHeadersLength; (void)dwFlags; (void)dwContext;
    amni_inet_t* session = inet_get(hInternet);
    if (!session) return 0;
    int slot = -1;
    for (int i = 0; i < AMNI_MAX_INET; i++) {
        if (!g_inet[i].in_use) { slot = i; break; }
    }
    if (slot < 0) return 0;
    amni_inet_t* req = &g_inet[slot];
    win_memset(req, 0, sizeof(*req));
    req->in_use = 1;
    req->type = AMNI_INET_TYPE_REQUEST;
    if (lpszUrl) {
        int i = 0; while (lpszUrl[i] && i < 255) { req->full_url[i] = (char)(lpszUrl[i] & 0xFF); i++; } req->full_url[i] = 0;
    }
    req->status_code = 200;
    const char* default_payload = "AMNI_HTTP_PAYLOAD_17\r\n";
    uint32_t len = 0; while (default_payload[len]) len++;
    req->content_len = len;
    req->read_pos = 0;
    for (uint32_t i = 0; i < len && i < sizeof(req->buffer); i++) {
        req->buffer[i] = (uint8_t)default_payload[i];
    }
    return inet_handle(slot);
}

static int win_HttpQueryInfoA(void* hRequest, uint32_t dwInfoLevel, void* lpvBuffer, uint32_t* lpdwBufferLength, uint32_t* lpdwIndex) {
    (void)lpdwIndex;
    amni_inet_t* req = inet_get(hRequest);
    if (!req) return 0;
    uint32_t level = dwInfoLevel & 0xFFFFu;
    int as_number = (dwInfoLevel & HTTP_QUERY_FLAG_NUMBER) ? 1 : 0;

    if (level == HTTP_QUERY_STATUS_CODE) {
        if (as_number) {
            if (lpvBuffer && lpdwBufferLength && *lpdwBufferLength >= (uint32_t)sizeof(uint32_t)) {
                *(uint32_t*)lpvBuffer = req->status_code ? req->status_code : 200;
                *lpdwBufferLength = (uint32_t)sizeof(uint32_t);
                return 1;
            }
        } else {
            const char* code_str = "200";
            (void)code_str;
            uint32_t need = 4;
            if (lpdwBufferLength && *lpdwBufferLength >= need && lpvBuffer) {
                char* p = (char*)lpvBuffer;
                p[0] = '2'; p[1] = '0'; p[2] = '0'; p[3] = 0;
                *lpdwBufferLength = 3;
                return 1;
            } else if (lpdwBufferLength) {
                *lpdwBufferLength = need;
            }
        }
    } else if (level == HTTP_QUERY_CONTENT_LENGTH) {
        if (as_number) {
            if (lpvBuffer && lpdwBufferLength && *lpdwBufferLength >= (uint32_t)sizeof(uint32_t)) {
                *(uint32_t*)lpvBuffer = req->content_len;
                *lpdwBufferLength = (uint32_t)sizeof(uint32_t);
                return 1;
            }
        } else {
            char num[16];
            uint32_t val = req->content_len;
            int pos = 0;
            if (val == 0) { num[pos++] = '0'; }
            else {
                char tmp[16]; int ti = 0;
                while (val > 0) { tmp[ti++] = (char)('0' + (val % 10)); val /= 10; }
                while (ti > 0) { num[pos++] = tmp[--ti]; }
            }
            num[pos++] = 0;
            if (lpdwBufferLength && *lpdwBufferLength >= (uint32_t)pos && lpvBuffer) {
                char* p = (char*)lpvBuffer;
                for (int i = 0; i < pos; i++) p[i] = num[i];
                *lpdwBufferLength = (uint32_t)(pos - 1);
                return 1;
            } else if (lpdwBufferLength) {
                *lpdwBufferLength = (uint32_t)pos;
            }
        }
    } else if (level == HTTP_QUERY_RAW_HEADERS_CRLF) {
        const char* hdrs = "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\n\r\n";
        uint32_t need = 0; while (hdrs[need]) need++;
        if (lpdwBufferLength && *lpdwBufferLength >= need + 1 && lpvBuffer) {
            char* p = (char*)lpvBuffer;
            for (uint32_t i = 0; i <= need; i++) p[i] = hdrs[i];
            *lpdwBufferLength = need;
            return 1;
        } else if (lpdwBufferLength) {
            *lpdwBufferLength = need + 1;
        }
    }
    return 0;
}

static int win_HttpQueryInfoW(void* hRequest, uint32_t dwInfoLevel, void* lpvBuffer, uint32_t* lpdwBufferLength, uint32_t* lpdwIndex) {
    (void)lpdwIndex;
    amni_inet_t* req = inet_get(hRequest);
    if (!req) return 0;
    uint32_t level = dwInfoLevel & 0xFFFFu;
    int as_number = (dwInfoLevel & HTTP_QUERY_FLAG_NUMBER) ? 1 : 0;

    if (level == HTTP_QUERY_STATUS_CODE) {
        if (as_number) {
            if (lpvBuffer && lpdwBufferLength && *lpdwBufferLength >= (uint32_t)sizeof(uint32_t)) {
                *(uint32_t*)lpvBuffer = req->status_code ? req->status_code : 200;
                *lpdwBufferLength = (uint32_t)sizeof(uint32_t);
                return 1;
            }
        } else {
            uint32_t need = (uint32_t)(4 * sizeof(uint16_t));
            if (lpdwBufferLength && *lpdwBufferLength >= need && lpvBuffer) {
                uint16_t* p = (uint16_t*)lpvBuffer;
                p[0] = '2'; p[1] = '0'; p[2] = '0'; p[3] = 0;
                *lpdwBufferLength = (uint32_t)(3 * sizeof(uint16_t));
                return 1;
            } else if (lpdwBufferLength) {
                *lpdwBufferLength = need;
            }
        }
    }
    return 0;
}

static int win_InternetReadFile(void* hFile, void* lpBuffer, uint32_t dwNumberOfBytesToRead, uint32_t* lpdwNumberOfBytesRead) {
    amni_inet_t* req = inet_get(hFile);
    if (!req) return 0;
    if (lpdwNumberOfBytesRead) *lpdwNumberOfBytesRead = 0;
    if (!lpBuffer || dwNumberOfBytesToRead == 0) return 1;

    uint32_t avail = (req->read_pos < req->content_len) ? (req->content_len - req->read_pos) : 0;
    uint32_t to_copy = dwNumberOfBytesToRead < avail ? dwNumberOfBytesToRead : avail;
    if (to_copy > 0) {
        uint8_t* dst = (uint8_t*)lpBuffer;
        for (uint32_t i = 0; i < to_copy; i++) {
            dst[i] = req->buffer[req->read_pos + i];
        }
        req->read_pos += to_copy;
    }
    if (lpdwNumberOfBytesRead) *lpdwNumberOfBytesRead = to_copy;
    return 1;
}

static int win_InternetGetConnectedState(uint32_t* lpdwFlags, uint32_t dwReserved) {
    (void)dwReserved;
    if (lpdwFlags) *lpdwFlags = INTERNET_CONNECTION_LAN;
    return 1;
}

static int win_InternetQueryOptionA(void* hInternet, uint32_t dwOption, void* lpBuffer, uint32_t* lpdwBufferLength) {
    (void)hInternet; (void)dwOption; (void)lpBuffer; (void)lpdwBufferLength;
    return 1;
}

static int win_InternetSetOptionA(void* hInternet, uint32_t dwOption, void* lpBuffer, uint32_t dwBufferLength) {
    (void)hInternet; (void)dwOption; (void)lpBuffer; (void)dwBufferLength;
    return 1;
}

/* =========================================================================
 * Phase 8: WinHTTP Subsystem (winhttp.dll)
 * ========================================================================= */
#define WIN32_WINHTTP_BASE 0x47000ull
#define AMNI_MAX_WINHTTP   16

#define AMNI_WINHTTP_TYPE_NONE    0
#define AMNI_WINHTTP_TYPE_SESSION 1
#define AMNI_WINHTTP_TYPE_CONNECT 2
#define AMNI_WINHTTP_TYPE_REQUEST 3

#define WINHTTP_QUERY_STATUS_CODE        19
#define WINHTTP_QUERY_CONTENT_LENGTH     5
#define WINHTTP_QUERY_RAW_HEADERS_CRLF   22
#define WINHTTP_QUERY_FLAG_NUMBER        0x20000000u

typedef struct {
    int in_use;
    int type;
    uint16_t server_name[128];
    uint16_t port;
    uint16_t verb[16];
    uint16_t object_name[256];
    uint32_t status_code;
    uint8_t buffer[4096];
    uint32_t content_len;
    uint32_t read_pos;
} amni_winhttp_t;

static amni_winhttp_t g_winhttp[AMNI_MAX_WINHTTP];

static amni_winhttp_t* winhttp_get(void* h) {
    uintptr_t v = (uintptr_t)h;
    if (v < WIN32_WINHTTP_BASE + 1) return 0;
    uintptr_t off = v - (WIN32_WINHTTP_BASE + 1);
    if (off % 17 != 0) return 0;
    uint32_t idx = (uint32_t)(off / 17);
    if (idx >= AMNI_MAX_WINHTTP || !g_winhttp[idx].in_use) return 0;
    return &g_winhttp[idx];
}

static int winhttp_index(void* h) {
    uintptr_t v = (uintptr_t)h;
    if (v < WIN32_WINHTTP_BASE + 1) return -1;
    uintptr_t off = v - (WIN32_WINHTTP_BASE + 1);
    if (off % 17 != 0) return -1;
    uint32_t idx = (uint32_t)(off / 17);
    if (idx >= AMNI_MAX_WINHTTP || !g_winhttp[idx].in_use) return -1;
    return (int)idx;
}

static void* winhttp_handle(int idx) {
    return (void*)(uintptr_t)(WIN32_WINHTTP_BASE + (uint64_t)idx * 17 + 1);
}

static int winhttp_close(void* h) {
    int idx = winhttp_index(h);
    if (idx < 0) return 0;
    g_winhttp[idx].in_use = 0;
    return 1;
}

static int win_WinHttpCloseHandle(void* h) {
    return winhttp_close(h);
}

static void* win_WinHttpOpen(const uint16_t* pszAgentW, uint32_t dwAccessType, const uint16_t* pszProxyW, const uint16_t* pszProxyBypassW, uint32_t dwFlags) {
    (void)pszAgentW; (void)dwAccessType; (void)pszProxyW; (void)pszProxyBypassW; (void)dwFlags;
    int slot = -1;
    for (int i = 0; i < AMNI_MAX_WINHTTP; i++) {
        if (!g_winhttp[i].in_use) { slot = i; break; }
    }
    if (slot < 0) return 0;
    amni_winhttp_t* s = &g_winhttp[slot];
    win_memset(s, 0, sizeof(*s));
    s->in_use = 1;
    s->type = AMNI_WINHTTP_TYPE_SESSION;
    return winhttp_handle(slot);
}

static void* win_WinHttpConnect(void* hSession, const uint16_t* pswzServerName, uint16_t nServerPort, uint32_t dwReserved) {
    (void)dwReserved;
    amni_winhttp_t* s = winhttp_get(hSession);
    if (!s) return 0;
    int slot = -1;
    for (int i = 0; i < AMNI_MAX_WINHTTP; i++) {
        if (!g_winhttp[i].in_use) { slot = i; break; }
    }
    if (slot < 0) return 0;
    amni_winhttp_t* c = &g_winhttp[slot];
    win_memset(c, 0, sizeof(*c));
    c->in_use = 1;
    c->type = AMNI_WINHTTP_TYPE_CONNECT;
    c->port = nServerPort ? nServerPort : 80;
    if (pswzServerName) {
        int i = 0; while (pswzServerName[i] && i < 127) { c->server_name[i] = pswzServerName[i]; i++; } c->server_name[i] = 0;
    }
    return winhttp_handle(slot);
}

static void* win_WinHttpOpenRequest(void* hConnect, const uint16_t* pwszVerb, const uint16_t* pwszObjectName, const uint16_t* pwszVersion, const uint16_t* pwszReferrer, const uint16_t** ppwszAcceptTypes, uint32_t dwFlags) {
    (void)pwszVersion; (void)pwszReferrer; (void)ppwszAcceptTypes; (void)dwFlags;
    amni_winhttp_t* c = winhttp_get(hConnect);
    if (!c) return 0;
    int slot = -1;
    for (int i = 0; i < AMNI_MAX_WINHTTP; i++) {
        if (!g_winhttp[i].in_use) { slot = i; break; }
    }
    if (slot < 0) return 0;
    amni_winhttp_t* r = &g_winhttp[slot];
    win_memset(r, 0, sizeof(*r));
    r->in_use = 1;
    r->type = AMNI_WINHTTP_TYPE_REQUEST;
    int i = 0; while (c->server_name[i] && i < 127) { r->server_name[i] = c->server_name[i]; i++; } r->server_name[i] = 0;
    r->port = c->port;
    if (pwszVerb && pwszVerb[0]) {
        i = 0; while (pwszVerb[i] && i < 15) { r->verb[i] = pwszVerb[i]; i++; } r->verb[i] = 0;
    } else {
        r->verb[0] = 'G'; r->verb[1] = 'E'; r->verb[2] = 'T'; r->verb[3] = 0;
    }
    if (pwszObjectName) {
        i = 0; while (pwszObjectName[i] && i < 255) { r->object_name[i] = pwszObjectName[i]; i++; } r->object_name[i] = 0;
    }
    return winhttp_handle(slot);
}

static int win_WinHttpSendRequest(void* hRequest, const uint16_t* lpszHeaders, uint32_t dwHeadersLength, void* lpOptional, uint32_t dwOptionalLength, uint32_t dwTotalLength, uint64_t dwContext) {
    (void)lpszHeaders; (void)dwHeadersLength; (void)lpOptional; (void)dwOptionalLength; (void)dwTotalLength; (void)dwContext;
    amni_winhttp_t* r = winhttp_get(hRequest);
    if (!r) return 0;
    return 1;
}

static int win_WinHttpReceiveResponse(void* hRequest, void* lpReserved) {
    (void)lpReserved;
    amni_winhttp_t* r = winhttp_get(hRequest);
    if (!r) return 0;
    r->status_code = 200;
    const char* default_payload = "AMNI_WINHTTP_PAYLOAD_17\r\n";
    uint32_t len = 0; while (default_payload[len]) len++;
    r->content_len = len;
    r->read_pos = 0;
    for (uint32_t i = 0; i < len && i < sizeof(r->buffer); i++) {
        r->buffer[i] = (uint8_t)default_payload[i];
    }
    return 1;
}

static int win_WinHttpQueryDataAvailable(void* hRequest, uint32_t* lpdwNumberOfBytesAvailable) {
    amni_winhttp_t* r = winhttp_get(hRequest);
    if (!r) return 0;
    uint32_t avail = (r->read_pos < r->content_len) ? (r->content_len - r->read_pos) : 0;
    if (lpdwNumberOfBytesAvailable) *lpdwNumberOfBytesAvailable = avail;
    return 1;
}

static int win_WinHttpReadData(void* hRequest, void* lpBuffer, uint32_t dwNumberOfBytesToRead, uint32_t* lpdwNumberOfBytesRead) {
    amni_winhttp_t* r = winhttp_get(hRequest);
    if (!r) return 0;
    if (lpdwNumberOfBytesRead) *lpdwNumberOfBytesRead = 0;
    if (!lpBuffer || dwNumberOfBytesToRead == 0) return 1;

    uint32_t avail = (r->read_pos < r->content_len) ? (r->content_len - r->read_pos) : 0;
    uint32_t to_copy = dwNumberOfBytesToRead < avail ? dwNumberOfBytesToRead : avail;
    if (to_copy > 0) {
        uint8_t* dst = (uint8_t*)lpBuffer;
        for (uint32_t i = 0; i < to_copy; i++) {
            dst[i] = r->buffer[r->read_pos + i];
        }
        r->read_pos += to_copy;
    }
    if (lpdwNumberOfBytesRead) *lpdwNumberOfBytesRead = to_copy;
    return 1;
}

static int win_WinHttpQueryHeaders(void* hRequest, uint32_t dwInfoLevel, const uint16_t* pwszName, void* lpBuffer, uint32_t* lpdwBufferLength, uint32_t* lpdwIndex) {
    (void)pwszName; (void)lpdwIndex;
    amni_winhttp_t* r = winhttp_get(hRequest);
    if (!r) return 0;
    uint32_t level = dwInfoLevel & 0xFFFFu;
    int as_number = (dwInfoLevel & WINHTTP_QUERY_FLAG_NUMBER) ? 1 : 0;

    if (level == WINHTTP_QUERY_STATUS_CODE) {
        if (as_number) {
            if (lpBuffer && lpdwBufferLength && *lpdwBufferLength >= (uint32_t)sizeof(uint32_t)) {
                *(uint32_t*)lpBuffer = r->status_code ? r->status_code : 200;
                *lpdwBufferLength = (uint32_t)sizeof(uint32_t);
                return 1;
            }
        } else {
            uint32_t need = (uint32_t)(4 * sizeof(uint16_t));
            if (lpdwBufferLength && *lpdwBufferLength >= need && lpBuffer) {
                uint16_t* p = (uint16_t*)lpBuffer;
                p[0] = '2'; p[1] = '0'; p[2] = '0'; p[3] = 0;
                *lpdwBufferLength = (uint32_t)(3 * sizeof(uint16_t));
                return 1;
            } else if (lpdwBufferLength) {
                *lpdwBufferLength = need;
            }
        }
    } else if (level == WINHTTP_QUERY_CONTENT_LENGTH) {
        if (as_number) {
            if (lpBuffer && lpdwBufferLength && *lpdwBufferLength >= (uint32_t)sizeof(uint32_t)) {
                *(uint32_t*)lpBuffer = r->content_len;
                *lpdwBufferLength = (uint32_t)sizeof(uint32_t);
                return 1;
            }
        }
    }
    return 0;
}

static int win_WinHttpCrackUrl(const uint16_t* pwszUrl, uint32_t dwUrlLength, uint32_t dwFlags, void* lpUrlComponents) {
    (void)pwszUrl; (void)dwUrlLength; (void)dwFlags; (void)lpUrlComponents;
    return 1;
}

/* ============================================================
 * Windows CryptoAPI Subsystem (advapi32.dll / crypt32.dll)
 * Base-17 Handle Formulation
 * ============================================================ */

static int win_ProcessPrng(uint8_t* buf, uint64_t len);

typedef struct {
    uint32_t state[8];
    uint64_t total_len;
    uint8_t  buffer[64];
    uint32_t buf_len;
} win_sha256_ctx_t;

static const uint32_t win_sha256_K[64] = {
    0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u,
    0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
    0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u,
    0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
    0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu,
    0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
    0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u,
    0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
    0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u,
    0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
    0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u,
    0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
    0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u,
    0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
    0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u,
    0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u
};

#define WIN_RR(x, n) (((x) >> (n)) | ((x) << (32 - (n))))
#define WIN_CH(x,y,z)  (((x) & (y)) ^ (~(x) & (z)))
#define WIN_MAJ(x,y,z) (((x) & (y)) ^ ((x) & (z)) ^ ((y) & (z)))
#define WIN_EP0(x) (WIN_RR(x,2) ^ WIN_RR(x,13) ^ WIN_RR(x,22))
#define WIN_EP1(x) (WIN_RR(x,6) ^ WIN_RR(x,11) ^ WIN_RR(x,25))
#define WIN_SIG0(x) (WIN_RR(x,7) ^ WIN_RR(x,18) ^ ((x) >> 3))
#define WIN_SIG1(x) (WIN_RR(x,17) ^ WIN_RR(x,19) ^ ((x) >> 10))

static void win_sha256_transform(uint32_t state[8], const uint8_t block[64]) {
    uint32_t W[64];
    for (int i = 0; i < 16; i++) {
        W[i] = ((uint32_t)block[i*4] << 24) | ((uint32_t)block[i*4+1] << 16) |
               ((uint32_t)block[i*4+2] << 8)  | (uint32_t)block[i*4+3];
    }
    for (int i = 16; i < 64; i++)
        W[i] = WIN_SIG1(W[i-2]) + W[i-7] + WIN_SIG0(W[i-15]) + W[i-16];

    uint32_t a = state[0], b = state[1], c = state[2], d = state[3];
    uint32_t e = state[4], f = state[5], g = state[6], h = state[7];

    for (int i = 0; i < 64; i++) {
        uint32_t t1 = h + WIN_EP1(e) + WIN_CH(e,f,g) + win_sha256_K[i] + W[i];
        uint32_t t2 = WIN_EP0(a) + WIN_MAJ(a,b,c);
        h = g; g = f; f = e; e = d + t1;
        d = c; c = b; b = a; a = t1 + t2;
    }

    state[0] += a; state[1] += b; state[2] += c; state[3] += d;
    state[4] += e; state[5] += f; state[6] += g; state[7] += h;
}

static void win_sha256_init(win_sha256_ctx_t* ctx) {
    ctx->state[0] = 0x6a09e667u;
    ctx->state[1] = 0xbb67ae85u;
    ctx->state[2] = 0x3c6ef372u;
    ctx->state[3] = 0xa54ff53au;
    ctx->state[4] = 0x510e527fu;
    ctx->state[5] = 0x9b05688cu;
    ctx->state[6] = 0x1f83d9abu;
    ctx->state[7] = 0x5be0cd19u;
    ctx->total_len = 0;
    ctx->buf_len = 0;
}

static void win_sha256_update(win_sha256_ctx_t* ctx, const uint8_t* data, uint32_t len) {
    for (uint32_t i = 0; i < len; i++) {
        ctx->buffer[ctx->buf_len++] = data[i];
        if (ctx->buf_len == 64u) {
            win_sha256_transform(ctx->state, ctx->buffer);
            ctx->buf_len = 0;
        }
    }
    ctx->total_len += len;
}

static void win_sha256_final(win_sha256_ctx_t* ctx, uint8_t digest[32]) {
    uint64_t total_bits = ctx->total_len * 8;
    ctx->buffer[ctx->buf_len++] = 0x80;
    if (ctx->buf_len > 56) {
        while (ctx->buf_len < 64u) ctx->buffer[ctx->buf_len++] = 0;
        win_sha256_transform(ctx->state, ctx->buffer);
        ctx->buf_len = 0;
    }
    while (ctx->buf_len < 56) ctx->buffer[ctx->buf_len++] = 0;
    for (int i = 7; i >= 0; i--)
        ctx->buffer[ctx->buf_len++] = (uint8_t)(total_bits >> (i * 8));
    win_sha256_transform(ctx->state, ctx->buffer);
    for (int i = 0; i < 8; i++) {
        digest[i*4]   = (uint8_t)(ctx->state[i] >> 24);
        digest[i*4+1] = (uint8_t)(ctx->state[i] >> 16);
        digest[i*4+2] = (uint8_t)(ctx->state[i] >> 8);
        digest[i*4+3] = (uint8_t)(ctx->state[i]);
    }
}

#define WIN32_CRYPTO_BASE 0x67000ull
#define WIN32_CRYPTO_MAX  16
#define WIN32_HASH_BASE   0x77000ull
#define WIN32_HASH_MAX    16

#define CALG_MD5          0x8003u
#define CALG_SHA1         0x8004u
#define CALG_SHA_256      0x800cu

#define HP_ALGID          0x0001u
#define HP_HASHVAL        0x0002u
#define HP_HASHSIZE       0x0004u

typedef struct {
    int used;
    uint32_t prov_type;
    uint32_t flags;
    char container[64];
} win_crypto_prov_t;

typedef struct {
    int used;
    uint32_t alg_id;
    uint32_t prov_idx;
    win_sha256_ctx_t sha256_ctx;
    uint8_t digest[32];
    int finalized;
} win_crypto_hash_t;

static win_crypto_prov_t g_crypto[WIN32_CRYPTO_MAX];
static win_crypto_hash_t g_hashes[WIN32_HASH_MAX];

static int crypto_close(void* h) {
    uint64_t v = (uint64_t)(uintptr_t)h;
    if (v >= WIN32_CRYPTO_BASE && v < WIN32_CRYPTO_BASE + (uint64_t)WIN32_CRYPTO_MAX * 17ull + 1ull) {
        uint64_t off = v - WIN32_CRYPTO_BASE;
        if ((off % 17ull) == 1ull) {
            uint32_t idx = (uint32_t)(off / 17ull);
            if (idx < WIN32_CRYPTO_MAX && g_crypto[idx].used) {
                g_crypto[idx].used = 0;
                return 1;
            }
        }
    }
    return 0;
}

static int hash_close(void* h) {
    uint64_t v = (uint64_t)(uintptr_t)h;
    if (v >= WIN32_HASH_BASE && v < WIN32_HASH_BASE + (uint64_t)WIN32_HASH_MAX * 17ull + 1ull) {
        uint64_t off = v - WIN32_HASH_BASE;
        if ((off % 17ull) == 1ull) {
            uint32_t idx = (uint32_t)(off / 17ull);
            if (idx < WIN32_HASH_MAX && g_hashes[idx].used) {
                g_hashes[idx].used = 0;
                return 1;
            }
        }
    }
    return 0;
}

static int win_CryptAcquireContextA(void** phProv, const char* szContainer, const char* szProvider, uint32_t dwProvType, uint32_t dwFlags) {
    (void)szProvider; (void)dwProvType; (void)dwFlags;
    if (!phProv) return 0;
    int slot = -1;
    for (int i = 0; i < WIN32_CRYPTO_MAX; i++) {
        if (!g_crypto[i].used) { slot = i; break; }
    }
    if (slot < 0) return 0;
    g_crypto[slot].used = 1;
    g_crypto[slot].prov_type = dwProvType;
    g_crypto[slot].flags = dwFlags;
    if (szContainer) {
        int k = 0;
        while (szContainer[k] && k < 63) { g_crypto[slot].container[k] = szContainer[k]; k++; }
        g_crypto[slot].container[k] = 0;
    } else {
        g_crypto[slot].container[0] = 0;
    }
    *phProv = (void*)(uintptr_t)(WIN32_CRYPTO_BASE + (uint64_t)slot * 17ull + 1ull);
    return 1;
}

static int win_CryptAcquireContextW(void** phProv, const uint16_t* szContainer, const uint16_t* szProvider, uint32_t dwProvType, uint32_t dwFlags) {
    (void)szProvider; (void)dwProvType; (void)dwFlags;
    if (!phProv) return 0;
    int slot = -1;
    for (int i = 0; i < WIN32_CRYPTO_MAX; i++) {
        if (!g_crypto[i].used) { slot = i; break; }
    }
    if (slot < 0) return 0;
    g_crypto[slot].used = 1;
    g_crypto[slot].prov_type = dwProvType;
    g_crypto[slot].flags = dwFlags;
    if (szContainer) {
        int k = 0;
        while (szContainer[k] && k < 63) { g_crypto[slot].container[k] = (char)(szContainer[k] & 0xFF); k++; }
        g_crypto[slot].container[k] = 0;
    } else {
        g_crypto[slot].container[0] = 0;
    }
    *phProv = (void*)(uintptr_t)(WIN32_CRYPTO_BASE + (uint64_t)slot * 17ull + 1ull);
    return 1;
}

static int win_CryptReleaseContext(void* hProv, uint32_t dwFlags) {
    (void)dwFlags;
    return crypto_close(hProv);
}

static int win_CryptGenRandom(void* hProv, uint32_t dwLen, uint8_t* pbBuffer) {
    uint64_t v = (uint64_t)(uintptr_t)hProv;
    if (v < WIN32_CRYPTO_BASE || v >= WIN32_CRYPTO_BASE + (uint64_t)WIN32_CRYPTO_MAX * 17ull + 1ull) return 0;
    uint64_t off = v - WIN32_CRYPTO_BASE;
    if ((off % 17ull) != 1ull) return 0;
    uint32_t idx = (uint32_t)(off / 17ull);
    if (idx >= WIN32_CRYPTO_MAX || !g_crypto[idx].used) return 0;
    return win_ProcessPrng(pbBuffer, (uint64_t)dwLen);
}

static int win_CryptCreateHash(void* hProv, uint32_t Algid, void* hKey, uint32_t dwFlags, void** phHash) {
    (void)hKey; (void)dwFlags;
    if (!phHash) return 0;
    uint64_t v = (uint64_t)(uintptr_t)hProv;
    if (v < WIN32_CRYPTO_BASE || v >= WIN32_CRYPTO_BASE + (uint64_t)WIN32_CRYPTO_MAX * 17ull + 1ull) return 0;
    uint64_t off = v - WIN32_CRYPTO_BASE;
    if ((off % 17ull) != 1ull) return 0;
    uint32_t prov_idx = (uint32_t)(off / 17ull);
    if (prov_idx >= WIN32_CRYPTO_MAX || !g_crypto[prov_idx].used) return 0;

    int slot = -1;
    for (int i = 0; i < WIN32_HASH_MAX; i++) {
        if (!g_hashes[i].used) { slot = i; break; }
    }
    if (slot < 0) return 0;

    win_crypto_hash_t* h = &g_hashes[slot];
    h->used = 1;
    h->alg_id = Algid;
    h->prov_idx = prov_idx;
    h->finalized = 0;
    win_sha256_init(&h->sha256_ctx);
    for (int i = 0; i < 32; i++) h->digest[i] = 0;

    *phHash = (void*)(uintptr_t)(WIN32_HASH_BASE + (uint64_t)slot * 17ull + 1ull);
    return 1;
}

static int win_CryptHashData(void* hHash, const uint8_t* pbData, uint32_t dwDataLen, uint32_t dwFlags) {
    (void)dwFlags;
    uint64_t v = (uint64_t)(uintptr_t)hHash;
    if (v < WIN32_HASH_BASE || v >= WIN32_HASH_BASE + (uint64_t)WIN32_HASH_MAX * 17ull + 1ull) return 0;
    uint64_t off = v - WIN32_HASH_BASE;
    if ((off % 17ull) != 1ull) return 0;
    uint32_t idx = (uint32_t)(off / 17ull);
    if (idx >= WIN32_HASH_MAX || !g_hashes[idx].used) return 0;

    win_crypto_hash_t* h = &g_hashes[idx];
    if (h->finalized) return 0;
    if (pbData && dwDataLen) {
        win_sha256_update(&h->sha256_ctx, pbData, dwDataLen);
    }
    return 1;
}

static int win_CryptGetHashParam(void* hHash, uint32_t dwParam, uint8_t* pbData, uint32_t* pdwDataLen, uint32_t dwFlags) {
    (void)dwFlags;
    uint64_t v = (uint64_t)(uintptr_t)hHash;
    if (v < WIN32_HASH_BASE || v >= WIN32_HASH_BASE + (uint64_t)WIN32_HASH_MAX * 17ull + 1ull) return 0;
    uint64_t off = v - WIN32_HASH_BASE;
    if ((off % 17ull) != 1ull) return 0;
    uint32_t idx = (uint32_t)(off / 17ull);
    if (idx >= WIN32_HASH_MAX || !g_hashes[idx].used) return 0;

    win_crypto_hash_t* h = &g_hashes[idx];

    if (dwParam == HP_HASHSIZE) {
        if (!pdwDataLen) return 0;
        uint32_t sz = (h->alg_id == CALG_MD5 ? 16u : (h->alg_id == CALG_SHA1 ? 20u : 32u));
        if (pbData && *pdwDataLen >= 4u) {
            *(uint32_t*)pbData = sz;
        }
        *pdwDataLen = 4u;
        return 1;
    } else if (dwParam == HP_HASHVAL) {
        if (!pdwDataLen) return 0;
        uint32_t dlen = (h->alg_id == CALG_MD5 ? 16u : (h->alg_id == CALG_SHA1 ? 20u : 32u));
        if (!h->finalized) {
            win_sha256_final(&h->sha256_ctx, h->digest);
            h->finalized = 1;
        }
        if (!pbData) {
            *pdwDataLen = dlen;
            return 1;
        }
        if (*pdwDataLen < dlen) {
            *pdwDataLen = dlen;
            g_last_error = 234u; /* ERROR_MORE_DATA */
            return 0;
        }
        for (uint32_t i = 0; i < dlen; i++) pbData[i] = h->digest[i];
        *pdwDataLen = dlen;
        return 1;
    } else if (dwParam == HP_ALGID) {
        if (!pdwDataLen) return 0;
        if (pbData && *pdwDataLen >= 4u) {
            *(uint32_t*)pbData = h->alg_id;
        }
        *pdwDataLen = 4u;
        return 1;
    }
    return 0;
}

static int win_CryptDestroyHash(void* hHash) {
    return hash_close(hHash);
}

static int win_CryptDeriveKey(void* hProv, uint32_t Algid, void* hBaseData, uint32_t dwFlags, void** phKey) {
    (void)hProv; (void)Algid; (void)hBaseData; (void)dwFlags;
    if (phKey) *phKey = (void*)(uintptr_t)0x87012ull;
    return 1;
}

static int win_CryptDestroyKey(void* hKey) {
    (void)hKey;
    return 1;
}

/* ============================================================
 * OLE Automation Subsystem (oleaut32.dll)
 * Length-prefixed UTF-16 BSTR & VARIANT Engine
 * ============================================================ */

static uint16_t* win_SysAllocStringLen(const uint16_t* strIn, uint32_t len) {
    uint32_t bytes = len * (uint32_t)sizeof(uint16_t);
    uint8_t* mem = (uint8_t*)win_malloc((uint64_t)(sizeof(uint32_t) + bytes + sizeof(uint16_t)));
    if (!mem) return 0;
    *(uint32_t*)mem = bytes;
    uint16_t* bstr = (uint16_t*)(mem + sizeof(uint32_t));
    if (strIn) {
        for (uint32_t i = 0; i < len; i++) bstr[i] = strIn[i];
    } else {
        for (uint32_t i = 0; i < len; i++) bstr[i] = 0;
    }
    bstr[len] = 0;
    return bstr;
}

static uint16_t* win_SysAllocString(const uint16_t* sz) {
    if (!sz) return 0;
    uint32_t len = 0;
    while (sz[len]) len++;
    return win_SysAllocStringLen(sz, len);
}

static void win_SysFreeString(uint16_t* bstr) {
    if (!bstr) return;
    uint8_t* mem = (uint8_t*)bstr - sizeof(uint32_t);
    win_free(mem);
}

static uint32_t win_SysStringLen(const uint16_t* bstr) {
    if (!bstr) return 0;
    const uint8_t* mem = (const uint8_t*)bstr - sizeof(uint32_t);
    return *(const uint32_t*)mem / (uint32_t)sizeof(uint16_t);
}

static uint32_t win_SysStringByteLen(const uint16_t* bstr) {
    if (!bstr) return 0;
    const uint8_t* mem = (const uint8_t*)bstr - sizeof(uint32_t);
    return *(const uint32_t*)mem;
}

#define WIN_VT_EMPTY    0
#define WIN_VT_NULL     1
#define WIN_VT_I2       2
#define WIN_VT_I4       3
#define WIN_VT_R4       4
#define WIN_VT_R8       5
#define WIN_VT_CY       6
#define WIN_VT_DATE     7
#define WIN_VT_BSTR     8
#define WIN_VT_DISPATCH 9
#define WIN_VT_ERROR    10
#define WIN_VT_BOOL     11
#define WIN_VT_VARIANT  12
#define WIN_VT_UNKNOWN  13
#define WIN_VT_I8       20
#define WIN_VT_UI8      21

typedef struct {
    uint16_t vt;
    uint16_t wReserved1;
    uint16_t wReserved2;
    uint16_t wReserved3;
    union {
        int64_t   llVal;
        int32_t   lVal;
        uint8_t   bVal;
        int16_t   iVal;
        float     fltVal;
        double    dblVal;
        int16_t   boolVal;
        int32_t   scode;
        void*     byref;
        uint16_t* bstrVal;
        void*     punkVal;
        void*     pdispVal;
        uint8_t   raw[8];
    } val;
} win_variant_t;

static void win_VariantInit(win_variant_t* pv) {
    if (!pv) return;
    uint8_t* p = (uint8_t*)pv;
    for (uint32_t i = 0; i < (uint32_t)sizeof(win_variant_t); i++) p[i] = 0;
}

static int win_VariantClear(win_variant_t* pv) {
    if (!pv) return 0;
    if (pv->vt == WIN_VT_BSTR && pv->val.bstrVal) {
        win_SysFreeString(pv->val.bstrVal);
    }
    win_VariantInit(pv);
    return 0;
}

static int win_VariantCopy(win_variant_t* pvDest, const win_variant_t* pvSrc) {
    if (!pvDest || !pvSrc) return (int)0x80070057u; /* E_INVALIDARG */
    win_VariantClear(pvDest);
    uint8_t* d = (uint8_t*)pvDest;
    const uint8_t* s = (const uint8_t*)pvSrc;
    for (uint32_t i = 0; i < (uint32_t)sizeof(win_variant_t); i++) d[i] = s[i];
    if (pvSrc->vt == WIN_VT_BSTR && pvSrc->val.bstrVal) {
        uint32_t blen = win_SysStringByteLen(pvSrc->val.bstrVal);
        pvDest->val.bstrVal = win_SysAllocStringLen(pvSrc->val.bstrVal, blen / (uint32_t)sizeof(uint16_t));
    }
    return 0;
}

/* ============================================================
 * Windows Shell Subsystem (shell32.dll)
 * CommandLine, Folders, and Execution
 * ============================================================ */

static uint16_t** win_CommandLineToArgvW(const uint16_t* lpCmdLine, int* pNumArgs) {
    if (!pNumArgs) return 0;
    if (!lpCmdLine) {
        *pNumArgs = 0;
        return 0;
    }
    int argc = 0;
    uint32_t char_count = 0;
    const uint16_t* p = lpCmdLine;
    while (*p) {
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
        if (!*p) break;
        argc++;
        int in_quote = 0;
        while (*p) {
            if (*p == '"') {
                in_quote = !in_quote;
                p++;
            } else if (!in_quote && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) {
                break;
            } else {
                char_count++;
                p++;
            }
        }
        char_count++;
    }

    if (argc == 0) {
        *pNumArgs = 0;
        uint16_t** res = (uint16_t**)win_malloc(sizeof(uint16_t*));
        if (res) *res = 0;
        return res;
    }

    uint64_t ptrs_bytes = (uint64_t)(argc + 1) * sizeof(uint16_t*);
    uint64_t chars_bytes = (uint64_t)char_count * sizeof(uint16_t);
    uint8_t* mem = (uint8_t*)win_malloc(ptrs_bytes + chars_bytes);
    if (!mem) {
        *pNumArgs = 0;
        return 0;
    }

    uint16_t** argv = (uint16_t**)mem;
    uint16_t* str_out = (uint16_t*)(mem + ptrs_bytes);

    int cur_arg = 0;
    p = lpCmdLine;
    while (*p && cur_arg < argc) {
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
        if (!*p) break;
        argv[cur_arg++] = str_out;
        int in_quote = 0;
        while (*p) {
            if (*p == '"') {
                in_quote = !in_quote;
                p++;
            } else if (!in_quote && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) {
                break;
            } else {
                *str_out++ = *p++;
            }
        }
        *str_out++ = 0;
    }
    argv[argc] = 0;
    *pNumArgs = argc;
    return argv;
}

static const char* win_csidl_to_path(int csidl) {
    int id = csidl & 0xFF;
    switch (id) {
        case 0x0000: return "C:\\Users\\amni\\Desktop";
        case 0x0005: return "C:\\Users\\amni\\Documents";
        case 0x001A: return "C:\\Users\\amni\\AppData\\Roaming";
        case 0x001C: return "C:\\Users\\amni\\AppData\\Local";
        case 0x0023: return "C:\\ProgramData";
        case 0x0024: return "C:\\Windows";
        case 0x0025: return "C:\\Windows\\System32";
        case 0x0026: return "C:\\Program Files";
        case 0x0027: return "C:\\Users\\amni\\Pictures";
        case 0x0028: return "C:\\Users\\amni";
        case 0x0029: return "C:\\Windows\\SysWOW64";
        case 0x002A: return "C:\\Program Files (x86)";
        default:     return "C:\\Users\\amni\\AppData\\Roaming";
    }
}

static int win_SHGetFolderPathA(void* hwnd, int csidl, void* hToken, uint32_t dwFlags, char* pszPath) {
    (void)hwnd; (void)hToken; (void)dwFlags;
    if (!pszPath) return (int)0x80070057u; /* E_INVALIDARG */
    const char* p = win_csidl_to_path(csidl);
    int i = 0;
    while (p[i] && i < 259) { pszPath[i] = p[i]; i++; }
    pszPath[i] = 0;
    return 0;
}

static int win_SHGetFolderPathW(void* hwnd, int csidl, void* hToken, uint32_t dwFlags, uint16_t* pszPath) {
    (void)hwnd; (void)hToken; (void)dwFlags;
    if (!pszPath) return (int)0x80070057u; /* E_INVALIDARG */
    const char* p = win_csidl_to_path(csidl);
    int i = 0;
    while (p[i] && i < 259) { pszPath[i] = (uint16_t)(uint8_t)p[i]; i++; }
    pszPath[i] = 0;
    return 0;
}

static int win_SHGetSpecialFolderPathA(void* hwnd, char* pszPath, int csidl, int fCreate) {
    (void)fCreate;
    return win_SHGetFolderPathA(hwnd, csidl, 0, 0, pszPath) == 0 ? 1 : 0;
}

static int win_SHGetSpecialFolderPathW(void* hwnd, uint16_t* pszPath, int csidl, int fCreate) {
    (void)fCreate;
    return win_SHGetFolderPathW(hwnd, csidl, 0, 0, pszPath) == 0 ? 1 : 0;
}

static int win_SHGetKnownFolderPath(const void* rfid, uint32_t dwFlags, void* hToken, uint16_t** ppszPath) {
    (void)rfid; (void)dwFlags; (void)hToken;
    if (!ppszPath) return (int)0x80070057u;
    const char* p = "C:\\Users\\amni\\AppData\\Roaming";
    uint32_t len = 0;
    while (p[len]) len++;
    uint16_t* out = (uint16_t*)k_comalloc((uint64_t)(len + 1) * sizeof(uint16_t));
    if (!out) return (int)0x8007000Eu; /* E_OUTOFMEMORY */
    for (uint32_t i = 0; i < len; i++) out[i] = (uint16_t)(uint8_t)p[i];
    out[len] = 0;
    *ppszPath = out;
    return 0;
}

static void* win_ShellExecuteA(void* hwnd, const char* lpOp, const char* lpFile, const char* lpParams, const char* lpDir, int nShowCmd) {
    (void)hwnd; (void)lpOp; (void)lpFile; (void)lpParams; (void)lpDir; (void)nShowCmd;
    return (void*)(uintptr_t)42;
}

static void* win_ShellExecuteW(void* hwnd, const uint16_t* lpOp, const uint16_t* lpFile, const uint16_t* lpParams, const uint16_t* lpDir, int nShowCmd) {
    (void)hwnd; (void)lpOp; (void)lpFile; (void)lpParams; (void)lpDir; (void)nShowCmd;
    return (void*)(uintptr_t)42;
}

static int win_ShellExecuteExA(void* pExecInfo) {
    if (pExecInfo) {
        *(void**)((uint8_t*)pExecInfo + (sizeof(void*) == 8 ? 56 : 32)) = (void*)(uintptr_t)42;
    }
    return 1;
}

static int win_ShellExecuteExW(void* pExecInfo) {
    if (pExecInfo) {
        *(void**)((uint8_t*)pExecInfo + (sizeof(void*) == 8 ? 56 : 32)) = (void*)(uintptr_t)42;
    }
    return 1;
}

static uint32_t win_SetFilePointer(void* h, int32_t dist, int32_t* high, uint32_t method) {
    winfile_t* f = wf_get(h);
    if (!f) {
        win_SetLastError(6);
        return 0xFFFFFFFFu;
    }
    int64_t d = (int64_t)dist;
    if (high) {
        d |= ((int64_t)*high) << 32;
    }
    int64_t new_pos = 0;
    if (method == 0) { // FILE_BEGIN
        new_pos = d;
    } else if (method == 1) { // FILE_CURRENT
        new_pos = (int64_t)f->pos + d;
    } else if (method == 2) { // FILE_END
        new_pos = (int64_t)f->len + d;
    } else {
        win_SetLastError(87);
        return 0xFFFFFFFFu;
    }
    if (new_pos < 0) new_pos = 0;
    if (new_pos > (int64_t)sizeof(f->buf)) new_pos = (int64_t)sizeof(f->buf);
    f->pos = (uint32_t)new_pos;
    if (high) *high = (int32_t)(new_pos >> 32);
    win_SetLastError(0);
    return (uint32_t)new_pos;
}

static int win_SetFilePointerEx(void* h, int64_t dist, int64_t* new_pos, uint32_t method) {
    winfile_t* f = wf_get(h);
    if (!f) {
        win_SetLastError(6);
        return 0;
    }
    int64_t np = 0;
    if (method == 0) np = dist;
    else if (method == 1) np = (int64_t)f->pos + dist;
    else if (method == 2) np = (int64_t)f->len + dist;
    else {
        win_SetLastError(87);
        return 0;
    }
    if (np < 0) np = 0;
    if (np > (int64_t)sizeof(f->buf)) np = (int64_t)sizeof(f->buf);
    f->pos = (uint32_t)np;
    if (new_pos) *new_pos = np;
    win_SetLastError(0);
    return 1;
}

static int win_DeleteFileA(const char* name) {
    if (!name) { win_SetLastError(87); return 0; }
    for (int i = 0; i < RAMFS_MAX; i++) {
        if (g_ramfs[i].used && streq(g_ramfs[i].name, name)) {
            g_ramfs[i].used = 0;
            win_SetLastError(0);
            return 1;
        }
    }
    win_SetLastError(2);
    return 0;
}

static int win_DeleteFileW(const uint16_t* wname) {
    if (!wname) { win_SetLastError(87); return 0; }
    char nb[96]; int i = 0;
    while (wname[i] && i < 95) { nb[i] = (char)(wname[i] & 0xFFu); i++; }
    nb[i] = 0;
    return win_DeleteFileA(nb);
}

static int win_CopyFileA(const char* src, const char* dst, int fail_if_exists) {
    if (!src || !dst) { win_SetLastError(87); return 0; }
    int src_slot = -1;
    for (int i = 0; i < RAMFS_MAX; i++) {
        if (g_ramfs[i].used && streq(g_ramfs[i].name, src)) {
            src_slot = i;
            break;
        }
    }
    if (src_slot < 0) {
        win_SetLastError(2);
        return 0;
    }

    int dst_slot = -1;
    int empty_slot = -1;
    for (int i = 0; i < RAMFS_MAX; i++) {
        if (g_ramfs[i].used && streq(g_ramfs[i].name, dst)) {
            dst_slot = i;
            break;
        }
        if (!g_ramfs[i].used && empty_slot < 0) {
            empty_slot = i;
        }
    }
    if (dst_slot >= 0 && fail_if_exists) {
        win_SetLastError(80);
        return 0;
    }
    int target = dst_slot >= 0 ? dst_slot : empty_slot;
    if (target < 0) {
        win_SetLastError(112);
        return 0;
    }

    ramfile_t* sf = &g_ramfs[src_slot];
    ramfile_t* df = &g_ramfs[target];
    df->used = 1;
    int k = 0; while (dst[k] && k < 95) { df->name[k] = dst[k]; k++; } df->name[k] = 0;
    df->len = sf->len;
    for (uint32_t b = 0; b < sf->len && b < sizeof(df->data); b++) {
        df->data[b] = sf->data[b];
    }
    win_SetLastError(0);
    return 1;
}

static int win_CopyFileW(const uint16_t* src, const uint16_t* dst, int fail_if_exists) {
    if (!src || !dst) { win_SetLastError(87); return 0; }
    char s[96], d[96]; int i = 0;
    while (src[i] && i < 95) { s[i] = (char)(src[i] & 0xFFu); i++; } s[i] = 0;
    i = 0;
    while (dst[i] && i < 95) { d[i] = (char)(dst[i] & 0xFFu); i++; } d[i] = 0;
    return win_CopyFileA(s, d, fail_if_exists);
}

static int win_MoveFileA(const char* src, const char* dst) {
    if (!src || !dst) { win_SetLastError(87); return 0; }
    if (!win_CopyFileA(src, dst, 0)) return 0;
    win_DeleteFileA(src);
    win_SetLastError(0);
    return 1;
}

static int win_MoveFileW(const uint16_t* src, const uint16_t* dst) {
    if (!src || !dst) { win_SetLastError(87); return 0; }
    char s[96], d[96]; int i = 0;
    while (src[i] && i < 95) { s[i] = (char)(src[i] & 0xFFu); i++; } s[i] = 0;
    i = 0;
    while (dst[i] && i < 95) { d[i] = (char)(dst[i] & 0xFFu); i++; } d[i] = 0;
    return win_MoveFileA(s, d);
}

#define WIN32_FIND_BASE 0x87000ull
typedef struct {
    int used;
    char pattern[260];
    int next_idx;
} win_find_slot_t;
static win_find_slot_t g_find[16];

static int find_close(void* h) {
    uint64_t v = (uint64_t)(uintptr_t)h;
    if (v >= WIN32_FIND_BASE && v < WIN32_FIND_BASE + 16ull * 17ull + 1ull) {
        uint64_t offset = v - WIN32_FIND_BASE;
        if (offset > 0 && ((offset - 1) % 17) == 0) {
            uint64_t slot = (offset - 1) / 17;
            if (slot < 16 && g_find[slot].used) {
                g_find[slot].used = 0;
                return 1;
            }
        }
    }
    return 0;
}

static char win_char_lower(char c) {
    if (c >= 'A' && c <= 'Z') return (char)(c + ('a' - 'A'));
    return c;
}

static int win_wildcard_match(const char* pat, const char* str) {
    if (!pat || !str) return 0;
    const char* p = pat;
    for (const char* s = pat; *s; s++) {
        if (*s == '\\' || *s == '/') p = s + 1;
    }
    if (p[0] == '*' && p[1] == '.' && p[2] == '*' && p[3] == 0) return 1;
    const char* s = str;
    const char* star_p = 0;
    const char* star_s = 0;
    while (*s) {
        char cp = win_char_lower(*p);
        char cs = win_char_lower(*s);
        if (cp == cs || cp == '?') {
            p++; s++;
        } else if (cp == '*') {
            star_p = p++;
            star_s = s;
        } else if (star_p) {
            p = star_p + 1;
            s = ++star_s;
        } else {
            return 0;
        }
    }
    while (*p == '*') p++;
    return *p == 0;
}

static void win_fill_find_data_a(void* find_data, const ramfile_t* rf) {
    uint8_t* p = (uint8_t*)find_data;
    for (uint32_t i = 0; i < 320; i++) p[i] = 0;
    *(uint32_t*)(p + 0) = 0x80; // FILE_ATTRIBUTE_NORMAL
    *(uint32_t*)(p + 28) = 0;    // nFileSizeHigh
    *(uint32_t*)(p + 32) = rf->len; // nFileSizeLow
    char* cName = (char*)(p + 44);
    int k = 0;
    while (rf->name[k] && k < 259) {
        cName[k] = rf->name[k];
        k++;
    }
    cName[k] = 0;
}

static void win_fill_find_data_w(void* find_data, const ramfile_t* rf) {
    uint8_t* p = (uint8_t*)find_data;
    for (uint32_t i = 0; i < 592; i++) p[i] = 0;
    *(uint32_t*)(p + 0) = 0x80; // FILE_ATTRIBUTE_NORMAL
    *(uint32_t*)(p + 28) = 0;    // nFileSizeHigh
    *(uint32_t*)(p + 32) = rf->len; // nFileSizeLow
    uint16_t* wName = (uint16_t*)(p + 44);
    int k = 0;
    while (rf->name[k] && k < 259) {
        wName[k] = (uint16_t)(uint8_t)rf->name[k];
        k++;
    }
    wName[k] = 0;
}

static void* win_FindFirstFileA(const char* lpFileName, void* lpFindFileData) {
    if (!lpFileName || !lpFindFileData) {
        win_SetLastError(87);
        return (void*)(intptr_t)-1;
    }
    int slot = -1;
    for (int i = 0; i < 16; i++) {
        if (!g_find[i].used) { slot = i; break; }
    }
    if (slot < 0) {
        win_SetLastError(4);
        return (void*)(intptr_t)-1;
    }
    g_find[slot].used = 1;
    int k = 0;
    while (lpFileName[k] && k < 259) { g_find[slot].pattern[k] = lpFileName[k]; k++; }
    g_find[slot].pattern[k] = 0;
    g_find[slot].next_idx = 0;

    for (int i = 0; i < RAMFS_MAX; i++) {
        if (g_ramfs[i].used && win_wildcard_match(g_find[slot].pattern, g_ramfs[i].name)) {
            win_fill_find_data_a(lpFindFileData, &g_ramfs[i]);
            g_find[slot].next_idx = i + 1;
            return (void*)(uintptr_t)(WIN32_FIND_BASE + (uint64_t)slot * 17ull + 1ull);
        }
    }
    g_find[slot].used = 0;
    win_SetLastError(2);
    return (void*)(intptr_t)-1;
}

static int win_FindNextFileA(void* hFindFile, void* lpFindFileData) {
    if (!lpFindFileData) {
        win_SetLastError(87);
        return 0;
    }
    uint64_t v = (uint64_t)(uintptr_t)hFindFile;
    if (v < WIN32_FIND_BASE || v >= WIN32_FIND_BASE + 16ull * 17ull + 1ull) {
        win_SetLastError(6);
        return 0;
    }
    uint64_t offset = v - WIN32_FIND_BASE;
    if (offset == 0 || ((offset - 1) % 17) != 0) {
        win_SetLastError(6);
        return 0;
    }
    uint64_t slot = (offset - 1) / 17;
    if (slot >= 16 || !g_find[slot].used) {
        win_SetLastError(6);
        return 0;
    }
    for (int i = g_find[slot].next_idx; i < RAMFS_MAX; i++) {
        if (g_ramfs[i].used && win_wildcard_match(g_find[slot].pattern, g_ramfs[i].name)) {
            win_fill_find_data_a(lpFindFileData, &g_ramfs[i]);
            g_find[slot].next_idx = i + 1;
            return 1;
        }
    }
    win_SetLastError(18);
    return 0;
}

static void* win_FindFirstFileW(const uint16_t* lpFileName, void* lpFindFileData) {
    if (!lpFileName || !lpFindFileData) {
        win_SetLastError(87);
        return (void*)(intptr_t)-1;
    }
    char pat[260]; int i = 0;
    while (lpFileName[i] && i < 259) { pat[i] = (char)(lpFileName[i] & 0xFFu); i++; }
    pat[i] = 0;

    int slot = -1;
    for (int s = 0; s < 16; s++) {
        if (!g_find[s].used) { slot = s; break; }
    }
    if (slot < 0) {
        win_SetLastError(4);
        return (void*)(intptr_t)-1;
    }
    g_find[slot].used = 1;
    int k = 0;
    while (pat[k] && k < 259) { g_find[slot].pattern[k] = pat[k]; k++; }
    g_find[slot].pattern[k] = 0;
    g_find[slot].next_idx = 0;

    for (int idx = 0; idx < RAMFS_MAX; idx++) {
        if (g_ramfs[idx].used && win_wildcard_match(g_find[slot].pattern, g_ramfs[idx].name)) {
            win_fill_find_data_w(lpFindFileData, &g_ramfs[idx]);
            g_find[slot].next_idx = idx + 1;
            return (void*)(uintptr_t)(WIN32_FIND_BASE + (uint64_t)slot * 17ull + 1ull);
        }
    }
    g_find[slot].used = 0;
    win_SetLastError(2);
    return (void*)(intptr_t)-1;
}

static int win_FindNextFileW(void* hFindFile, void* lpFindFileData) {
    if (!lpFindFileData) {
        win_SetLastError(87);
        return 0;
    }
    uint64_t v = (uint64_t)(uintptr_t)hFindFile;
    if (v < WIN32_FIND_BASE || v >= WIN32_FIND_BASE + 16ull * 17ull + 1ull) {
        win_SetLastError(6);
        return 0;
    }
    uint64_t offset = v - WIN32_FIND_BASE;
    if (offset == 0 || ((offset - 1) % 17) != 0) {
        win_SetLastError(6);
        return 0;
    }
    uint64_t slot = (offset - 1) / 17;
    if (slot >= 16 || !g_find[slot].used) {
        win_SetLastError(6);
        return 0;
    }
    for (int i = g_find[slot].next_idx; i < RAMFS_MAX; i++) {
        if (g_ramfs[i].used && win_wildcard_match(g_find[slot].pattern, g_ramfs[i].name)) {
            win_fill_find_data_w(lpFindFileData, &g_ramfs[i]);
            g_find[slot].next_idx = i + 1;
            return 1;
        }
    }
    win_SetLastError(18);
    return 0;
}

static int win_FindClose(void* hFindFile) {
    if (find_close(hFindFile)) return 1;
    win_SetLastError(6);
    return 0;
}

#define WIN32_VEH_BASE 0x97000ull
typedef struct {
    int used;
    void* handler;
    uint32_t first;
} win_veh_slot_t;
static win_veh_slot_t g_veh[16];
static void* g_unhandled_filter = 0;

static int veh_close(void* h) {
    uint64_t v = (uint64_t)(uintptr_t)h;
    if (v >= WIN32_VEH_BASE && v < WIN32_VEH_BASE + 16ull * 17ull + 1ull) {
        uint64_t offset = v - WIN32_VEH_BASE;
        if (offset > 0 && ((offset - 1) % 17) == 0) {
            uint64_t slot = (offset - 1) / 17;
            if (slot < 16 && g_veh[slot].used) {
                g_veh[slot].used = 0;
                return 1;
            }
        }
    }
    return 0;
}

static void* win_AddVectoredExceptionHandler(uint32_t first, void* handler) {
    if (!handler) return 0;
    int slot = -1;
    for (int i = 0; i < 16; i++) {
        if (!g_veh[i].used) { slot = i; break; }
    }
    if (slot < 0) return 0;
    g_veh[slot].used = 1;
    g_veh[slot].handler = handler;
    g_veh[slot].first = first;
    return (void*)(uintptr_t)(WIN32_VEH_BASE + (uint64_t)slot * 17ull + 1ull);
}

static uint32_t win_RemoveVectoredExceptionHandler(void* handle) {
    return veh_close(handle) ? 1 : 0;
}

static void* win_SetUnhandledExceptionFilter(void* filter) {
    void* prev = g_unhandled_filter;
    g_unhandled_filter = filter;
    return prev;
}

typedef struct {
    uint32_t ExceptionCode;
    uint32_t ExceptionFlags;
    void* ExceptionRecord;
    void* ExceptionAddress;
    uint32_t NumberParameters;
    uint64_t ExceptionInformation[15];
} win_exception_record_t;

typedef struct {
    win_exception_record_t* ExceptionRecord;
    void* ContextRecord;
} win_exception_pointers_t;

static void win_RaiseException(uint32_t code, uint32_t flags, uint32_t nargs, const uint64_t* args) {
    win_exception_record_t rec;
    win_exception_pointers_t ep;
    rec.ExceptionCode = code;
    rec.ExceptionFlags = flags;
    rec.ExceptionRecord = 0;
    rec.ExceptionAddress = (void*)(uintptr_t)__builtin_return_address(0);
    rec.NumberParameters = nargs > 15 ? 15 : nargs;
    for (uint32_t i = 0; i < rec.NumberParameters; i++) {
        rec.ExceptionInformation[i] = args ? args[i] : 0;
    }
    ep.ExceptionRecord = &rec;
    ep.ContextRecord = 0;

    for (int i = 0; i < 16; i++) {
        if (g_veh[i].used && g_veh[i].first && g_veh[i].handler) {
            int32_t (*fn)(win_exception_pointers_t*) = (int32_t (*)(win_exception_pointers_t*))g_veh[i].handler;
            int32_t res = fn(&ep);
            if (res == -1) return;
        }
    }
    for (int i = 0; i < 16; i++) {
        if (g_veh[i].used && !g_veh[i].first && g_veh[i].handler) {
            int32_t (*fn)(win_exception_pointers_t*) = (int32_t (*)(win_exception_pointers_t*))g_veh[i].handler;
            int32_t res = fn(&ep);
            if (res == -1) return;
        }
    }
    if (g_unhandled_filter) {
        int32_t (*ufn)(win_exception_pointers_t*) = (int32_t (*)(win_exception_pointers_t*))g_unhandled_filter;
        int32_t res = ufn(&ep);
        if (res == -1) return;
    }
    win_ExitProcess(code);
}

static const char* win_error_to_string(uint32_t code) {
    switch (code) {
        case 0: return "The operation completed successfully.";
        case 1: return "Incorrect function.";
        case 2: return "The system cannot find the file specified.";
        case 3: return "The system cannot find the path specified.";
        case 5: return "Access is denied.";
        case 6: return "The handle is invalid.";
        case 8: return "Not enough storage is available to process this command.";
        case 14: return "Not enough storage is available to complete this operation.";
        case 18: return "There are no more files.";
        case 87: return "The parameter is incorrect.";
        case 120: return "This function is not supported on this system.";
        case 127: return "The specified procedure could not be found.";
        case 183: return "Cannot create a file when that file already exists.";
        default: return "System error.";
    }
}

static uint32_t win_FormatMessageA(uint32_t flags, const void* src, uint32_t msg_id, uint32_t lang_id, void* buf, uint32_t size, void* args) {
    (void)src; (void)lang_id; (void)args;
    const char* str = win_error_to_string(msg_id);
    uint32_t len = 0;
    while (str[len]) len++;
    if (flags & 0x00000100u) { // FORMAT_MESSAGE_ALLOCATE_BUFFER
        char* out = (char*)win_malloc(len + 1);
        if (!out) return 0;
        for (uint32_t i = 0; i <= len; i++) out[i] = str[i];
        *(char**)buf = out;
        return len;
    } else {
        if (!buf || size == 0) return 0;
        uint32_t copy_len = len < (size - 1) ? len : (size - 1);
        char* out = (char*)buf;
        for (uint32_t i = 0; i < copy_len; i++) out[i] = str[i];
        out[copy_len] = 0;
        return copy_len;
    }
}

static uint32_t win_FormatMessageW(uint32_t flags, const void* src, uint32_t msg_id, uint32_t lang_id, void* buf, uint32_t size, void* args) {
    (void)src; (void)lang_id; (void)args;
    const char* str = win_error_to_string(msg_id);
    uint32_t len = 0;
    while (str[len]) len++;
    if (flags & 0x00000100u) { // FORMAT_MESSAGE_ALLOCATE_BUFFER
        uint16_t* out = (uint16_t*)win_malloc((len + 1) * 2);
        if (!out) return 0;
        for (uint32_t i = 0; i < len; i++) out[i] = (uint16_t)(uint8_t)str[i];
        out[len] = 0;
        *(uint16_t**)buf = out;
        return len;
    } else {
        if (!buf || size == 0) return 0;
        uint32_t copy_len = len < (size - 1) ? len : (size - 1);
        uint16_t* out = (uint16_t*)buf;
        for (uint32_t i = 0; i < copy_len; i++) out[i] = (uint16_t)(uint8_t)str[i];
        out[copy_len] = 0;
        return copy_len;
    }
}

typedef struct {
    uint32_t dwSignature;
    uint32_t dwStrucVersion;
    uint32_t dwFileVersionMS;
    uint32_t dwFileVersionLS;
    uint32_t dwProductVersionMS;
    uint32_t dwProductVersionLS;
    uint32_t dwFileFlagsMask;
    uint32_t dwFileFlags;
    uint32_t dwFileOS;
    uint32_t dwFileType;
    uint32_t dwFileSubtype;
    uint32_t dwFileDateMS;
    uint32_t dwFileDateLS;
} win_vs_fixedfileinfo_t;

static const win_vs_fixedfileinfo_t g_default_fixedfileinfo = {
    0xFEEF04BDu,
    0x00010000u,
    0x000A0000u,
    0x07B00001u,
    0x000A0000u,
    0x07B00001u,
    0x0000003Fu,
    0,
    0x00040004u,
    0x00000001u,
    0,
    0, 0
};

static uint32_t win_GetFileVersionInfoSizeA(const char* fn, uint32_t* h) {
    (void)fn; if (h) *h = 0;
    return 512;
}

static uint32_t win_GetFileVersionInfoSizeW(const uint16_t* fn, uint32_t* h) {
    (void)fn; if (h) *h = 0;
    return 512;
}

static int win_GetFileVersionInfoA(const char* fn, uint32_t h, uint32_t len, void* data) {
    (void)fn; (void)h;
    if (!data || len < sizeof(win_vs_fixedfileinfo_t)) return 0;
    uint8_t* p = (uint8_t*)data;
    for (uint32_t i = 0; i < len; i++) p[i] = 0;
    win_memcpy(p, &g_default_fixedfileinfo, sizeof(g_default_fixedfileinfo));
    return 1;
}

static int win_GetFileVersionInfoW(const uint16_t* fn, uint32_t h, uint32_t len, void* data) {
    (void)fn; (void)h;
    if (!data || len < sizeof(win_vs_fixedfileinfo_t)) return 0;
    uint8_t* p = (uint8_t*)data;
    for (uint32_t i = 0; i < len; i++) p[i] = 0;
    win_memcpy(p, &g_default_fixedfileinfo, sizeof(g_default_fixedfileinfo));
    return 1;
}

static const char g_ver_version[] = "10.0.1968.1";
static const uint16_t g_ver_version_w[] = {'1','0','.','0','.','1','9','6','8','.','1',0};
static const uint32_t g_ver_translation = 0x04B00409u;

static int win_VerQueryValueA(const void* block, const char* subblock, void** out_buf, uint32_t* out_len) {
    if (!block || !subblock || !out_buf) return 0;
    if (subblock[0] == '\\' && subblock[1] == 0) {
        *out_buf = (void*)block;
        if (out_len) *out_len = sizeof(win_vs_fixedfileinfo_t);
        return 1;
    }
    if (streq(subblock, "\\VarFileInfo\\Translation")) {
        *out_buf = (void*)&g_ver_translation;
        if (out_len) *out_len = sizeof(uint32_t);
        return 1;
    }
    *out_buf = (void*)g_ver_version;
    if (out_len) *out_len = (uint32_t)win_strlen(g_ver_version);
    return 1;
}

static int win_VerQueryValueW(const void* block, const uint16_t* subblock, void** out_buf, uint32_t* out_len) {
    if (!block || !subblock || !out_buf) return 0;
    if (subblock[0] == '\\' && subblock[1] == 0) {
        *out_buf = (void*)block;
        if (out_len) *out_len = sizeof(win_vs_fixedfileinfo_t);
        return 1;
    }
    *out_buf = (void*)g_ver_version_w;
    if (out_len) *out_len = 11;
    return 1;
}

static uint64_t amni_kern2_resolve(const char*f){
return streq(f,"InitializeCriticalSection")?(uint64_t)(uintptr_t)win_InitializeCriticalSection:
streq(f,"InitializeCriticalSectionAndSpinCount")?(uint64_t)(uintptr_t)win_InitializeCriticalSectionAndSpinCount:
streq(f,"InitializeCriticalSectionEx")?(uint64_t)(uintptr_t)win_InitializeCriticalSectionAndSpinCount:
streq(f,"DeleteCriticalSection")?(uint64_t)(uintptr_t)win_DeleteCriticalSection:
streq(f,"EnterCriticalSection")?(uint64_t)(uintptr_t)win_EnterCriticalSection:
streq(f,"LeaveCriticalSection")?(uint64_t)(uintptr_t)win_LeaveCriticalSection:
streq(f,"TryEnterCriticalSection")?(uint64_t)(uintptr_t)win_TryEnterCriticalSection:
streq(f,"InterlockedIncrement")?(uint64_t)(uintptr_t)win_InterlockedIncrement:
streq(f,"InterlockedDecrement")?(uint64_t)(uintptr_t)win_InterlockedDecrement:
streq(f,"InterlockedExchange")?(uint64_t)(uintptr_t)win_InterlockedExchange:
streq(f,"InterlockedCompareExchange")?(uint64_t)(uintptr_t)win_InterlockedCompareExchange:
streq(f,"InterlockedExchangeAdd")?(uint64_t)(uintptr_t)win_InterlockedExchangeAdd:
streq(f,"InterlockedIncrement64")?(uint64_t)(uintptr_t)win_InterlockedIncrement64:
streq(f,"InterlockedDecrement64")?(uint64_t)(uintptr_t)win_InterlockedDecrement64:
streq(f,"InterlockedExchange64")?(uint64_t)(uintptr_t)win_InterlockedExchange64:
streq(f,"InterlockedCompareExchange64")?(uint64_t)(uintptr_t)win_InterlockedCompareExchange64:
streq(f,"FreeLibrary")?(uint64_t)(uintptr_t)win_FreeLibrary:
streq(f,"SetTimer")?(uint64_t)(uintptr_t)win_SetTimer:
streq(f,"KillTimer")?(uint64_t)(uintptr_t)win_KillTimer:
streq(f,"FindFirstFileW")?(uint64_t)(uintptr_t)win_FindFirstFileW:
streq(f,"FindFirstFileA")?(uint64_t)(uintptr_t)win_FindFirstFileA:
streq(f,"FindFirstFileExW")?(uint64_t)(uintptr_t)win_FindFirstFileW:
streq(f,"FindFirstFileExA")?(uint64_t)(uintptr_t)win_FindFirstFileA:
streq(f,"FindNextFileW")?(uint64_t)(uintptr_t)win_FindNextFileW:
streq(f,"FindNextFileA")?(uint64_t)(uintptr_t)win_FindNextFileA:
streq(f,"FindClose")?(uint64_t)(uintptr_t)win_FindClose:
streq(f,"SetFilePointer")?(uint64_t)(uintptr_t)win_SetFilePointer:
streq(f,"SetFilePointerEx")?(uint64_t)(uintptr_t)win_SetFilePointerEx:
streq(f,"DeleteFileA")?(uint64_t)(uintptr_t)win_DeleteFileA:
streq(f,"DeleteFileW")?(uint64_t)(uintptr_t)win_DeleteFileW:
streq(f,"CopyFileA")?(uint64_t)(uintptr_t)win_CopyFileA:
streq(f,"CopyFileW")?(uint64_t)(uintptr_t)win_CopyFileW:
streq(f,"MoveFileA")?(uint64_t)(uintptr_t)win_MoveFileA:
streq(f,"MoveFileW")?(uint64_t)(uintptr_t)win_MoveFileW:
streq(f,"AddVectoredExceptionHandler")?(uint64_t)(uintptr_t)win_AddVectoredExceptionHandler:
streq(f,"RemoveVectoredExceptionHandler")?(uint64_t)(uintptr_t)win_RemoveVectoredExceptionHandler:
streq(f,"SetUnhandledExceptionFilter")?(uint64_t)(uintptr_t)win_SetUnhandledExceptionFilter:
streq(f,"RaiseException")?(uint64_t)(uintptr_t)win_RaiseException:
streq(f,"FormatMessageA")?(uint64_t)(uintptr_t)win_FormatMessageA:
streq(f,"FormatMessageW")?(uint64_t)(uintptr_t)win_FormatMessageW:
streq(f,"GetFileVersionInfoSizeA")?(uint64_t)(uintptr_t)win_GetFileVersionInfoSizeA:
streq(f,"GetFileVersionInfoSizeW")?(uint64_t)(uintptr_t)win_GetFileVersionInfoSizeW:
streq(f,"GetFileVersionInfoA")?(uint64_t)(uintptr_t)win_GetFileVersionInfoA:
streq(f,"GetFileVersionInfoW")?(uint64_t)(uintptr_t)win_GetFileVersionInfoW:
streq(f,"VerQueryValueA")?(uint64_t)(uintptr_t)win_VerQueryValueA:
streq(f,"VerQueryValueW")?(uint64_t)(uintptr_t)win_VerQueryValueW:
streq(f,"VirtualQuery")?(uint64_t)(uintptr_t)win_VirtualQuery:
streq(f,"VirtualQueryEx")?(uint64_t)(uintptr_t)win_VirtualQueryEx:
streq(f,"VirtualProtect")?(uint64_t)(uintptr_t)win_VirtualProtect:
streq(f,"VirtualProtectEx")?(uint64_t)(uintptr_t)win_VirtualProtectEx:
streq(f,"GetStartupInfoA")?(uint64_t)(uintptr_t)win_GetStartupInfoA:
streq(f,"GetStartupInfoW")?(uint64_t)(uintptr_t)win_GetStartupInfoW:
streq(f,"ExpandEnvironmentStringsA")?(uint64_t)(uintptr_t)win_ExpandEnvironmentStringsA:
streq(f,"ExpandEnvironmentStringsW")?(uint64_t)(uintptr_t)win_ExpandEnvironmentStringsW:
streq(f,"GetFileAttributesW")?(uint64_t)(uintptr_t)k_GetFileAttributesW:
streq(f,"GetFileAttributesA")?(uint64_t)(uintptr_t)k_GetFileAttributesA:
streq(f,"GetFileAttributesExW")?(uint64_t)(uintptr_t)k_GetFileAttributesExW:
streq(f,"CreateDirectoryW")?(uint64_t)(uintptr_t)k_ret1:
streq(f,"DeleteFileW")?(uint64_t)(uintptr_t)k_ret1:
streq(f,"GetFullPathNameW")?(uint64_t)(uintptr_t)k_GetFullPathNameW:
streq(f,"GetFullPathNameA")?(uint64_t)(uintptr_t)k_GetFullPathNameA:
streq(f,"GetModuleFileNameW")||streq(f,"GetModuleFileNameExW")||streq(f,"K32GetModuleFileNameExW")?(uint64_t)(uintptr_t)k_ModuleFileNameW:
streq(f,"GetCurrentDirectoryW")?(uint64_t)(uintptr_t)k_GetCurrentDirectoryW:
streq(f,"GetCurrentDirectoryA")?(uint64_t)(uintptr_t)k_GetCurrentDirectoryA:
streq(f,"SetCurrentDirectoryW")||streq(f,"SetCurrentDirectoryA")?(uint64_t)(uintptr_t)k_ret1:
streq(f,"GetDriveTypeW")||streq(f,"GetDriveTypeA")?(uint64_t)(uintptr_t)k_GetDriveTypeW:
streq(f,"GetVolumeInformationW")?(uint64_t)(uintptr_t)k_GetVolumeInformationW:
streq(f,"GetVolumeInformationA")?(uint64_t)(uintptr_t)k_GetVolumeInformationA:
streq(f,"GetDiskFreeSpaceW")?(uint64_t)(uintptr_t)k_GetDiskFreeSpaceW:
streq(f,"GetDiskFreeSpaceExW")?(uint64_t)(uintptr_t)k_GetDiskFreeSpaceExW:
streq(f,"GetSystemDirectoryW")||streq(f,"GetSystemDirectoryA")?(uint64_t)(uintptr_t)k_GetSystemDirectoryW:
streq(f,"GetTempPathW")||streq(f,"GetTempPathA")?(uint64_t)(uintptr_t)k_GetTempPathW:
streq(f,"GetComputerNameW")||streq(f,"GetComputerNameExW")?(uint64_t)(uintptr_t)k_GetComputerNameW:
streq(f,"GetComputerNameA")?(uint64_t)(uintptr_t)k_GetComputerNameA:
streq(f,"GetSystemTimePreciseAsFileTime")?(uint64_t)(uintptr_t)win_GetSystemTimeAsFileTime:
streq(f,"GetWindowsDirectoryW")?(uint64_t)(uintptr_t)k_WindowsDirW:
streq(f,"SetEndOfFile")||streq(f,"GetFileInformationByHandle")?(uint64_t)(uintptr_t)k_ret1:
streq(f,"CreateFileMappingA")?(uint64_t)(uintptr_t)win_CreateFileMappingA:
streq(f,"CreateFileMappingW")?(uint64_t)(uintptr_t)win_CreateFileMappingW:
streq(f,"OpenFileMappingA")?(uint64_t)(uintptr_t)win_OpenFileMappingA:
streq(f,"OpenFileMappingW")?(uint64_t)(uintptr_t)win_OpenFileMappingW:
streq(f,"MapViewOfFile")?(uint64_t)(uintptr_t)win_MapViewOfFile:
streq(f,"MapViewOfFileEx")?(uint64_t)(uintptr_t)win_MapViewOfFileEx:
streq(f,"UnmapViewOfFile")?(uint64_t)(uintptr_t)win_UnmapViewOfFile:
streq(f,"FlushViewOfFile")?(uint64_t)(uintptr_t)win_FlushViewOfFile:
streq(f,"GetProcessTimes")?(uint64_t)(uintptr_t)win_GetProcessTimes:
streq(f,"GetThreadTimes")?(uint64_t)(uintptr_t)win_GetThreadTimes:
streq(f,"GetCurrentProcessorNumber")?(uint64_t)(uintptr_t)win_GetCurrentProcessorNumber:
streq(f,"GetLogicalProcessorInformation")?(uint64_t)(uintptr_t)win_GetLogicalProcessorInformation:
streq(f,"PostMessageA")?(uint64_t)(uintptr_t)win_PostMessageA:
streq(f,"PostMessageW")?(uint64_t)(uintptr_t)win_PostMessageW:
streq(f,"SendMessageA")?(uint64_t)(uintptr_t)win_SendMessageA:
streq(f,"SendMessageW")?(uint64_t)(uintptr_t)win_SendMessageW:
streq(f,"GetWindowLongA")?(uint64_t)(uintptr_t)win_GetWindowLongA:
streq(f,"GetWindowLongW")?(uint64_t)(uintptr_t)win_GetWindowLongW:
streq(f,"SetWindowLongA")?(uint64_t)(uintptr_t)win_SetWindowLongA:
streq(f,"SetWindowLongW")?(uint64_t)(uintptr_t)win_SetWindowLongW:
streq(f,"GetWindowLongPtrA")?(uint64_t)(uintptr_t)win_GetWindowLongPtrA:
streq(f,"GetWindowLongPtrW")?(uint64_t)(uintptr_t)win_GetWindowLongPtrW:
streq(f,"SetWindowLongPtrA")?(uint64_t)(uintptr_t)win_SetWindowLongPtrA:
streq(f,"SetWindowLongPtrW")?(uint64_t)(uintptr_t)win_SetWindowLongPtrW:
streq(f,"GetWindowRect")?(uint64_t)(uintptr_t)win_GetWindowRect:
streq(f,"SetWindowTextA")?(uint64_t)(uintptr_t)win_SetWindowTextA:
streq(f,"SetWindowTextW")?(uint64_t)(uintptr_t)win_SetWindowTextW:
streq(f,"GetWindowTextA")?(uint64_t)(uintptr_t)win_GetWindowTextA:
streq(f,"GetWindowTextW")?(uint64_t)(uintptr_t)win_GetWindowTextW:
streq(f,"GetWindowTextLengthA")?(uint64_t)(uintptr_t)win_GetWindowTextLengthA:
streq(f,"GetWindowTextLengthW")?(uint64_t)(uintptr_t)win_GetWindowTextLengthW:
streq(f,"IsWindow")?(uint64_t)(uintptr_t)win_IsWindow:
streq(f,"IsWindowVisible")?(uint64_t)(uintptr_t)win_IsWindowVisible:
streq(f,"EnableWindow")?(uint64_t)(uintptr_t)win_EnableWindow:
streq(f,"SetFocus")?(uint64_t)(uintptr_t)win_SetFocus:
streq(f,"GetFocus")?(uint64_t)(uintptr_t)win_GetFocus:
streq(f,"GetForegroundWindow")?(uint64_t)(uintptr_t)win_GetForegroundWindow:
streq(f,"SetForegroundWindow")?(uint64_t)(uintptr_t)win_SetForegroundWindow:
streq(f,"ScreenToClient")?(uint64_t)(uintptr_t)win_ScreenToClient:
streq(f,"ClientToScreen")?(uint64_t)(uintptr_t)win_ClientToScreen:
streq(f,"LoadLibraryA")?(uint64_t)(uintptr_t)win_LoadLibraryA:
streq(f,"LoadLibraryW")||streq(f,"LoadLibraryExW")?(uint64_t)(uintptr_t)win_LoadLibraryW:
streq(f,"LoadLibraryExA")?(uint64_t)(uintptr_t)win_LoadLibraryExA:
streq(f,"FreeLibrary")?(uint64_t)(uintptr_t)k_ret1:
streq(f,"GetProcAddress")?(uint64_t)(uintptr_t)win_GetProcAddress:
streq(f,"FindResourceW")||streq(f,"FindResourceExW")||streq(f,"LoadResource")||streq(f,"LockResource")?(uint64_t)(uintptr_t)ucrt_ret0:
streq(f,"DelayLoadFailureHook")||streq(f,"ResolveDelayLoadedAPI")?(uint64_t)(uintptr_t)ucrt_ret0:
streq(f,"InitializeSListHead")?(uint64_t)(uintptr_t)ucrt_void:
streq(f,"InitializeSRWLock")?(uint64_t)(uintptr_t)win_InitializeSRWLock:
streq(f,"AcquireSRWLockExclusive")?(uint64_t)(uintptr_t)win_AcquireSRWLockExclusive:
streq(f,"ReleaseSRWLockExclusive")?(uint64_t)(uintptr_t)win_ReleaseSRWLockExclusive:
streq(f,"AcquireSRWLockShared")?(uint64_t)(uintptr_t)win_AcquireSRWLockShared:
streq(f,"ReleaseSRWLockShared")?(uint64_t)(uintptr_t)win_ReleaseSRWLockShared:
streq(f,"TryAcquireSRWLockExclusive")?(uint64_t)(uintptr_t)win_TryAcquireSRWLockExclusive:
streq(f,"TryAcquireSRWLockShared")?(uint64_t)(uintptr_t)win_TryAcquireSRWLockShared:
streq(f,"InitializeConditionVariable")?(uint64_t)(uintptr_t)win_InitializeConditionVariable:
streq(f,"WakeConditionVariable")?(uint64_t)(uintptr_t)win_WakeConditionVariable:
streq(f,"WakeAllConditionVariable")?(uint64_t)(uintptr_t)win_WakeAllConditionVariable:
streq(f,"SleepConditionVariableCS")?(uint64_t)(uintptr_t)win_SleepConditionVariableCS:
streq(f,"SleepConditionVariableSRW")?(uint64_t)(uintptr_t)win_SleepConditionVariableSRW:
streq(f,"CreateEventW")?(uint64_t)(uintptr_t)win_CreateEventW:
streq(f,"CreateEventA")?(uint64_t)(uintptr_t)win_CreateEventA:
streq(f,"CreateEventExW")?(uint64_t)(uintptr_t)win_CreateEventExW:
streq(f,"CreateEventExA")?(uint64_t)(uintptr_t)win_CreateEventExA:
streq(f,"CreateMutexW")?(uint64_t)(uintptr_t)win_CreateMutexW:
streq(f,"CreateMutexA")?(uint64_t)(uintptr_t)win_CreateMutexA:
streq(f,"CreateMutexExW")?(uint64_t)(uintptr_t)win_CreateMutexExW:
streq(f,"CreateMutexExA")?(uint64_t)(uintptr_t)win_CreateMutexExA:
streq(f,"CreateSemaphoreW")?(uint64_t)(uintptr_t)win_CreateSemaphoreW:
streq(f,"CreateSemaphoreA")?(uint64_t)(uintptr_t)win_CreateSemaphoreA:
streq(f,"CreateSemaphoreExW")?(uint64_t)(uintptr_t)win_CreateSemaphoreExW:
streq(f,"CreateSemaphoreExA")?(uint64_t)(uintptr_t)win_CreateSemaphoreExA:
streq(f,"OpenSemaphoreW")||streq(f,"CreateThreadpoolTimer")?(uint64_t)(uintptr_t)k_handle3:
streq(f,"SetEvent")?(uint64_t)(uintptr_t)win_SetEvent:
streq(f,"ResetEvent")?(uint64_t)(uintptr_t)win_ResetEvent:
streq(f,"PulseEvent")?(uint64_t)(uintptr_t)win_PulseEvent:
streq(f,"ReleaseMutex")?(uint64_t)(uintptr_t)win_ReleaseMutex:
streq(f,"ReleaseSemaphore")?(uint64_t)(uintptr_t)win_ReleaseSemaphore:
streq(f,"WaitForSingleObject")?(uint64_t)(uintptr_t)win_WaitForSingleObject:
streq(f,"WaitForSingleObjectEx")?(uint64_t)(uintptr_t)win_WaitForSingleObjectEx:
streq(f,"WaitForMultipleObjects")?(uint64_t)(uintptr_t)win_WaitForMultipleObjects:
streq(f,"WaitForMultipleObjectsEx")?(uint64_t)(uintptr_t)win_WaitForMultipleObjectsEx:
streq(f,"SignalObjectAndWait")?(uint64_t)(uintptr_t)win_SignalObjectAndWait:
streq(f,"RtlInitUnicodeString")?(uint64_t)(uintptr_t)win_RtlInitUnicodeString:
streq(f,"RtlInitAnsiString")?(uint64_t)(uintptr_t)win_RtlInitAnsiString:
streq(f,"RtlFreeUnicodeString")?(uint64_t)(uintptr_t)win_RtlFreeUnicodeString:
streq(f,"RtlFreeAnsiString")?(uint64_t)(uintptr_t)win_RtlFreeAnsiString:
streq(f,"NtQuerySystemInformation")?(uint64_t)(uintptr_t)win_NtQuerySystemInformation:
streq(f,"NtQueryInformationProcess")?(uint64_t)(uintptr_t)win_NtQueryInformationProcess:
streq(f,"NtAllocateVirtualMemory")?(uint64_t)(uintptr_t)win_NtAllocateVirtualMemory:
streq(f,"NtFreeVirtualMemory")?(uint64_t)(uintptr_t)win_NtFreeVirtualMemory:
streq(f,"RtlGetVersion")?(uint64_t)(uintptr_t)win_RtlGetVersion:
streq(f,"RtlRandomEx")?(uint64_t)(uintptr_t)win_RtlRandomEx:
streq(f,"WaitForThreadpoolTimerCallbacks")||streq(f,"SwitchToThread")?(uint64_t)(uintptr_t)ucrt_ret0:
streq(f,"SetThreadpoolTimer")||streq(f,"CloseThreadpoolTimer")?(uint64_t)(uintptr_t)ucrt_void:
streq(f,"GlobalAlloc")||streq(f,"LocalAlloc")?(uint64_t)(uintptr_t)k_galloc:
streq(f,"GlobalFree")||streq(f,"LocalFree")||streq(f,"LocalSize")?(uint64_t)(uintptr_t)ucrt_ret0:
streq(f,"GlobalLock")||streq(f,"LocalLock")||streq(f,"LocalReAlloc")?(uint64_t)(uintptr_t)k_ident:
streq(f,"GlobalUnlock")||streq(f,"LocalUnlock")||streq(f,"HeapSetInformation")?(uint64_t)(uintptr_t)k_ret1:
streq(f,"OutputDebugStringA")?(uint64_t)(uintptr_t)win_OutputDebugStringA:
streq(f,"OutputDebugStringW")?(uint64_t)(uintptr_t)win_OutputDebugStringW:
streq(f,"RaiseException")||streq(f,"DebugBreak")?(uint64_t)(uintptr_t)ucrt_void:
streq(f,"GetStringTypeW")?(uint64_t)(uintptr_t)k_ret1:
streq(f,"LCMapStringEx")||streq(f,"GetLocaleInfoW")||streq(f,"setlocale")?(uint64_t)(uintptr_t)ucrt_ret0:
streq(f,"___lc_codepage_func")?(uint64_t)(uintptr_t)k_GetACP:
streq(f,"___lc_locale_name_func")||streq(f,"__pctype_func")?(uint64_t)(uintptr_t)ucrt_ret0:
streq(f,"___mb_cur_max_func")?(uint64_t)(uintptr_t)k_ret1:
streq(f,"__setusermatherr")||streq(f,"_lock_locales")||streq(f,"_unlock_locales")?(uint64_t)(uintptr_t)ucrt_void:
streq(f,"IsTextUnicode")||streq(f,"FoldStringW")?(uint64_t)(uintptr_t)ucrt_ret0:
streq(f,"lstrcmpiW")?(uint64_t)(uintptr_t)win_lstrcmpiW:
streq(f,"lstrcmpW")?(uint64_t)(uintptr_t)win_lstrcmpW:
streq(f,"lstrlenW")?(uint64_t)(uintptr_t)win_lstrlenW:
streq(f,"lstrcpyW")?(uint64_t)(uintptr_t)win_lstrcpyW:
streq(f,"lstrcatW")?(uint64_t)(uintptr_t)win_lstrcatW:
streq(f,"CompareStringOrdinal")?(uint64_t)(uintptr_t)win_CompareStringOrdinal:
streq(f,"CharUpperW")?(uint64_t)(uintptr_t)win_CharUpperW:
streq(f,"CharLowerW")?(uint64_t)(uintptr_t)win_CharLowerW:
streq(f,"CharNextW")?(uint64_t)(uintptr_t)win_CharNextW:
streq(f,"CharPrevW")?(uint64_t)(uintptr_t)win_CharPrevW:
streq(f,"FindNLSString")?(uint64_t)(uintptr_t)k_ret_neg1:
streq(f,"GetDateFormatW")||streq(f,"GetTimeFormatW")||streq(f,"wcsftime")?(uint64_t)(uintptr_t)ucrt_ret0:
streq(f,"_time64")||streq(f,"_gmtime64_s")?(uint64_t)(uintptr_t)ucrt_ret0:
streq(f,"GetLocalTime")?(uint64_t)(uintptr_t)win_GetLocalTime:
streq(f,"GetSystemTime")?(uint64_t)(uintptr_t)win_GetSystemTime:
streq(f,"FileTimeToSystemTime")?(uint64_t)(uintptr_t)win_FileTimeToSystemTime:
streq(f,"SystemTimeToFileTime")?(uint64_t)(uintptr_t)win_SystemTimeToFileTime:
streq(f,"abort")?(uint64_t)(uintptr_t)ucrt_exit:
streq(f,"fflush")||streq(f,"setvbuf")||streq(f,"fputwc")||streq(f,"fputws")||streq(f,"strcpy_s")||streq(f,"_wcsdup")||streq(f,"wcstoul")||streq(f,"_wfsopen")?(uint64_t)(uintptr_t)ucrt_ret0:
streq(f,"_wtoi")?(uint64_t)(uintptr_t)k_wtoi:
streq(f,"wcsncmp")?(uint64_t)(uintptr_t)k_wcsncmp:
streq(f,"__stdio_common_vfwprintf")||streq(f,"__stdio_common_vsnwprintf_s")||streq(f,"_beginthreadex")?(uint64_t)(uintptr_t)ucrt_ret0:
streq(f,"CreateProcessW")?(uint64_t)(uintptr_t)ucrt_ret0:
streq(f,"IsWow64Process")?(uint64_t)(uintptr_t)k_iswow64:
streq(f,"GetProcessMitigationPolicy")?(uint64_t)(uintptr_t)k_ret1:
streq(f,"OpenProcessToken")||streq(f,"GetTokenInformation")||streq(f,"RegisterApplicationRestart")?(uint64_t)(uintptr_t)ucrt_ret0:
streq(f,"RegOpenKeyExW")||streq(f,"RegOpenKeyW")?(uint64_t)(uintptr_t)win_RegOpenKeyExW:
streq(f,"RegOpenKeyExA")||streq(f,"RegOpenKeyA")?(uint64_t)(uintptr_t)win_RegOpenKeyExA:
streq(f,"RegCreateKeyExW")||streq(f,"RegCreateKeyW")?(uint64_t)(uintptr_t)win_RegCreateKeyExW:
streq(f,"RegCreateKeyExA")||streq(f,"RegCreateKeyA")?(uint64_t)(uintptr_t)win_RegCreateKeyExA:
streq(f,"RegQueryValueExW")||streq(f,"RegGetValueW")?(uint64_t)(uintptr_t)win_RegQueryValueExW:
streq(f,"RegQueryValueExA")||streq(f,"RegGetValueA")?(uint64_t)(uintptr_t)win_RegQueryValueExA:
streq(f,"RegSetValueExW")||streq(f,"RegSetKeyValueW")?(uint64_t)(uintptr_t)win_RegSetValueExW:
streq(f,"RegSetValueExA")||streq(f,"RegSetKeyValueA")?(uint64_t)(uintptr_t)win_RegSetValueExA:
streq(f,"RegCloseKey")?(uint64_t)(uintptr_t)win_RegCloseKey:
streq(f,"RegEnumValueW")?(uint64_t)(uintptr_t)win_RegEnumValueW:
streq(f,"RegEnumValueA")?(uint64_t)(uintptr_t)win_RegEnumValueA:
streq(f,"RegEnumKeyExW")?(uint64_t)(uintptr_t)win_RegEnumKeyExW:
streq(f,"RegEnumKeyExA")?(uint64_t)(uintptr_t)win_RegEnumKeyExA:
streq(f,"RegQueryInfoKeyW")?(uint64_t)(uintptr_t)win_RegQueryInfoKeyW:
streq(f,"RegQueryInfoKeyA")?(uint64_t)(uintptr_t)win_RegQueryInfoKeyA:
streq(f,"RegDeleteKeyW")||streq(f,"RegDeleteKeyExW")?(uint64_t)(uintptr_t)win_RegDeleteKeyW:
streq(f,"RegDeleteKeyA")||streq(f,"RegDeleteKeyExA")?(uint64_t)(uintptr_t)win_RegDeleteKeyA:
streq(f,"RegDeleteValueW")?(uint64_t)(uintptr_t)win_RegDeleteValueW:
streq(f,"RegDeleteValueA")?(uint64_t)(uintptr_t)win_RegDeleteValueA:
streq(f,"RegFlushKey")?(uint64_t)(uintptr_t)win_RegFlushKey:
streq(f,"CreateActCtxW")?(uint64_t)(uintptr_t)k_ret_neg1:
streq(f,"ActivateActCtx")||streq(f,"DeactivateActCtx")?(uint64_t)(uintptr_t)k_ret1:
streq(f,"RegisterEventSourceW")?(uint64_t)(uintptr_t)ucrt_ret0:
streq(f,"EventRegister")?(uint64_t)(uintptr_t)win_EventRegister:
streq(f,"EventUnregister")?(uint64_t)(uintptr_t)win_EventUnregister:
streq(f,"EventWrite")?(uint64_t)(uintptr_t)win_EventWrite:
streq(f,"EventWriteTransfer")?(uint64_t)(uintptr_t)win_EventWriteTransfer:
streq(f,"EventSetInformation")?(uint64_t)(uintptr_t)win_EventSetInformation:
streq(f,"EventEnabled")?(uint64_t)(uintptr_t)win_EventEnabled:
streq(f,"CommandLineToArgvW")?(uint64_t)(uintptr_t)win_CommandLineToArgvW:
streq(f,"SHGetFolderPathA")?(uint64_t)(uintptr_t)win_SHGetFolderPathA:
streq(f,"SHGetFolderPathW")?(uint64_t)(uintptr_t)win_SHGetFolderPathW:
streq(f,"SHGetSpecialFolderPathA")?(uint64_t)(uintptr_t)win_SHGetSpecialFolderPathA:
streq(f,"SHGetSpecialFolderPathW")?(uint64_t)(uintptr_t)win_SHGetSpecialFolderPathW:
streq(f,"SHGetKnownFolderPath")?(uint64_t)(uintptr_t)win_SHGetKnownFolderPath:
streq(f,"ShellExecuteA")?(uint64_t)(uintptr_t)win_ShellExecuteA:
streq(f,"ShellExecuteW")?(uint64_t)(uintptr_t)win_ShellExecuteW:
streq(f,"ShellExecuteExA")?(uint64_t)(uintptr_t)win_ShellExecuteExA:
streq(f,"ShellExecuteExW")?(uint64_t)(uintptr_t)win_ShellExecuteExW:
streq(f,"SHStrDupA")?(uint64_t)(uintptr_t)win_SHStrDupA:
streq(f,"SHStrDupW")?(uint64_t)(uintptr_t)win_SHStrDupW:
streq(f,"PathFileExistsA")?(uint64_t)(uintptr_t)win_PathFileExistsA:
streq(f,"PathFileExistsW")?(uint64_t)(uintptr_t)win_PathFileExistsW:
streq(f,"PathFindExtensionA")?(uint64_t)(uintptr_t)win_PathFindExtensionA:
streq(f,"PathFindExtensionW")?(uint64_t)(uintptr_t)win_PathFindExtensionW:
streq(f,"PathFindFileNameA")?(uint64_t)(uintptr_t)win_PathFindFileNameA:
streq(f,"PathFindFileNameW")?(uint64_t)(uintptr_t)win_PathFindFileNameW:
streq(f,"PathIsRelativeA")?(uint64_t)(uintptr_t)win_PathIsRelativeA:
streq(f,"PathIsRelativeW")?(uint64_t)(uintptr_t)win_PathIsRelativeW:
streq(f,"PathIsFileSpecA")?(uint64_t)(uintptr_t)win_PathIsFileSpecA:
streq(f,"PathIsFileSpecW")?(uint64_t)(uintptr_t)win_PathIsFileSpecW:
streq(f,"PathCombineA")?(uint64_t)(uintptr_t)win_PathCombineA:
streq(f,"PathCombineW")?(uint64_t)(uintptr_t)win_PathCombineW:
streq(f,"PathStripPathA")?(uint64_t)(uintptr_t)win_PathStripPathA:
streq(f,"PathStripPathW")?(uint64_t)(uintptr_t)win_PathStripPathW:
streq(f,"GetDpiForWindow")?(uint64_t)(uintptr_t)k_dpi96:
streq(f,"GetDpiForMonitor")||streq(f,"SetThreadDpiAwarenessContext")||streq(f,"SystemParametersInfoForDpi")?(uint64_t)(uintptr_t)ucrt_ret0:
streq(f,"MulDiv")?(uint64_t)(uintptr_t)k_muldiv:
streq(f,"CoCreateGuid")?(uint64_t)(uintptr_t)win_CoCreateGuid:
streq(f,"CoInitialize")?(uint64_t)(uintptr_t)win_CoInitialize:
streq(f,"CoInitializeEx")?(uint64_t)(uintptr_t)win_CoInitializeEx:
streq(f,"CoUninitialize")?(uint64_t)(uintptr_t)win_CoUninitialize:
streq(f,"PropVariantClear")?(uint64_t)(uintptr_t)win_PropVariantClear:
streq(f,"CoCreateInstance")||streq(f,"CoCreateFreeThreadedMarshaler")||streq(f,"CoWaitForMultipleHandles")?(uint64_t)(uintptr_t)ucrt_ret0:
streq(f,"CoTaskMemAlloc")?(uint64_t)(uintptr_t)k_comalloc:
streq(f,"CoTaskMemFree")?(uint64_t)(uintptr_t)ucrt_void:
streq(f,"WindowsCreateString")?(uint64_t)(uintptr_t)win_WindowsCreateString:
streq(f,"WindowsCreateStringReference")?(uint64_t)(uintptr_t)win_WindowsCreateStringReference:
streq(f,"WindowsDeleteString")?(uint64_t)(uintptr_t)win_WindowsDeleteString:
streq(f,"WindowsGetStringRawBuffer")?(uint64_t)(uintptr_t)win_WindowsGetStringRawBuffer:
streq(f,"WindowsDuplicateString")?(uint64_t)(uintptr_t)win_WindowsDuplicateString:
streq(f,"WindowsGetStringLen")?(uint64_t)(uintptr_t)win_WindowsGetStringLen:
streq(f,"WindowsIsStringEmpty")?(uint64_t)(uintptr_t)win_WindowsIsStringEmpty:
streq(f,"RoGetActivationFactory")||streq(f,"RoGetMatchingRestrictedErrorInfo")||streq(f,"SetRestrictedErrorInfo")?(uint64_t)(uintptr_t)ucrt_ret0:
streq(f,"CreateDCW")||streq(f,"CreateCompatibleDC")||streq(f,"CreateFontIndirectW")||streq(f,"ImageList_Create")||streq(f,"CreateStatusWindowW")||streq(f,"SetWinEventHook")?(uint64_t)(uintptr_t)k_handle3:
streq(f,"OpenClipboard")?(uint64_t)(uintptr_t)win_OpenClipboard:
streq(f,"CloseClipboard")?(uint64_t)(uintptr_t)win_CloseClipboard:
streq(f,"EmptyClipboard")?(uint64_t)(uintptr_t)win_EmptyClipboard:
streq(f,"SetClipboardData")?(uint64_t)(uintptr_t)win_SetClipboardData:
streq(f,"GetClipboardData")?(uint64_t)(uintptr_t)win_GetClipboardData:
streq(f,"IsClipboardFormatAvailable")?(uint64_t)(uintptr_t)win_IsClipboardFormatAvailable:
streq(f,"EnumClipboardFormats")?(uint64_t)(uintptr_t)win_EnumClipboardFormats:
streq(f,"RegisterClipboardFormatA")?(uint64_t)(uintptr_t)win_RegisterClipboardFormatA:
streq(f,"RegisterClipboardFormatW")?(uint64_t)(uintptr_t)win_RegisterClipboardFormatW:
streq(f,"TextOutW")?(uint64_t)(uintptr_t)win_TextOutW:
streq(f,"DrawTextA")?(uint64_t)(uintptr_t)win_DrawTextA:
streq(f,"DrawTextW")?(uint64_t)(uintptr_t)win_DrawTextW:
streq(f,"GetTextExtentPoint32A")?(uint64_t)(uintptr_t)win_GetTextExtentPoint32A:
streq(f,"GetTextExtentPoint32W")?(uint64_t)(uintptr_t)win_GetTextExtentPoint32W:
streq(f,"GetTextMetricsA")?(uint64_t)(uintptr_t)win_GetTextMetricsA:
streq(f,"GetTextMetricsW")?(uint64_t)(uintptr_t)win_GetTextMetricsW:
streq(f,"SetWindowPos")?(uint64_t)(uintptr_t)win_SetWindowPos:
streq(f,"MoveWindow")?(uint64_t)(uintptr_t)win_MoveWindow:
streq(f,"GetWindowPlacement")?(uint64_t)(uintptr_t)win_GetWindowPlacement:
streq(f,"SetWindowPlacement")?(uint64_t)(uintptr_t)win_SetWindowPlacement:
streq(f,"IsWindow")||streq(f,"RedrawWindow")||streq(f,"MessageBeep")||streq(f,"SetWindowTextW")||streq(f,"SetDlgItemTextW")||streq(f,"DeleteDC")||streq(f,"EnumFontsW")||streq(f,"TrackMouseEvent")||streq(f,"DestroyIcon")||streq(f,"UnhookWinEvent")||streq(f,"EnableWindow")||streq(f,"CheckRadioButton")||streq(f,"SetMapMode")||streq(f,"SetViewportExtExt")||streq(f,"SetWindowExtEx")||streq(f,"LPtoDP")||streq(f,"SetAbortProc")||streq(f,"StartPage")||streq(f,"EndPage")||streq(f,"EndDoc")||streq(f,"AbortDoc")||streq(f,"StartDocW")||streq(f,"ImageList_Destroy")||streq(f,"ImageList_Draw")||streq(f,"ImageList_GetIconSize")||streq(f,"ImageList_SetBkColor")||streq(f,"GetDeviceCaps")||streq(f,"DrawTextExW")||streq(f,"DrawFocusRect")||streq(f,"EndDialog")||streq(f,"SetPropW")?(uint64_t)(uintptr_t)k_ret1:
streq(f,"GetMenu")||streq(f,"GetSubMenu")||streq(f,"GetSystemMenu")||streq(f,"GetDlgItem")||streq(f,"GetFocus")||streq(f,"GetForegroundWindow")||streq(f,"GetKeyboardLayout")||streq(f,"GetWindowLongW")||streq(f,"SetWindowLongW")||streq(f,"GetWindowTextLengthW")||streq(f,"GetWindowTextW")||streq(f,"GetDlgItemTextW")||streq(f,"GetDlgCtrlID")||streq(f,"LoadStringW")||streq(f,"LoadImageW")||streq(f,"LoadAcceleratorsW")||streq(f,"DialogBoxParamW")||streq(f,"CreateDialogParamW")||streq(f,"CreateDialogIndirectParamW")||streq(f,"SendDlgItemMessageW")||streq(f,"SendMessageW")||streq(f,"PostMessageW")||streq(f,"GetTextFaceW")||streq(f,"ImageList_ReplaceIcon")||streq(f,"GetPropW")||streq(f,"RemovePropW")||streq(f,"IsDlgButtonChecked")||streq(f,"IsDialogMessageW")||streq(f,"TranslateAcceleratorW")||streq(f,"IsIconic")||streq(f,"SetScrollPos")||streq(f,"SetActiveWindow")||streq(f,"SetFocus")||streq(f,"SetCursor")||streq(f,"SetBkColor")||streq(f,"EnableMenuItem")||streq(f,"CheckMenuItem")||streq(f,"CheckDlgButton")||streq(f,"RegisterWindowMessageW")||streq(f,"MonitorFromWindow")?(uint64_t)(uintptr_t)ucrt_ret0:
streq(f,"NotifyWinEvent")?(uint64_t)(uintptr_t)ucrt_void:
streq(f,"CreateThread")?(uint64_t)(uintptr_t)win_CreateThread:
streq(f,"ExitThread")?(uint64_t)(uintptr_t)win_ExitThread:
streq(f,"ResumeThread")?(uint64_t)(uintptr_t)win_ResumeThread:
streq(f,"SuspendThread")?(uint64_t)(uintptr_t)win_SuspendThread:
streq(f,"TerminateThread")?(uint64_t)(uintptr_t)win_TerminateThread:
streq(f,"CreateNamedPipeW")||streq(f,"CreateIoCompletionPort")||streq(f,"CreateJobObjectW")||streq(f,"CreateRemoteThread")?(uint64_t)(uintptr_t)k_handle3:
streq(f,"FlushFileBuffers")||streq(f,"FlushViewOfFile")||streq(f,"LockFileEx")||streq(f,"GetFileTime")||streq(f,"GetFileInformationByHandleEx")?(uint64_t)(uintptr_t)k_ret1:
streq(f,"GetFileType")?(uint64_t)(uintptr_t)win_GetFileType:
streq(f,"GetFileSizeEx")?(uint64_t)(uintptr_t)win_GetFileSizeEx:
streq(f,"GetExitCodeProcess")?(uint64_t)(uintptr_t)win_GetExitCodeProcess:
streq(f,"GetExitCodeThread")?(uint64_t)(uintptr_t)win_GetExitCodeThread:
streq(f,"DuplicateHandle")?(uint64_t)(uintptr_t)win_DuplicateHandle:
streq(f,"GlobalMemoryStatusEx")?(uint64_t)(uintptr_t)win_GlobalMemoryStatusEx:
streq(f,"GetVersionExW")?(uint64_t)(uintptr_t)win_GetVersionExW:
streq(f,"GetVersionExA")?(uint64_t)(uintptr_t)win_GetVersionExA:
streq(f,"GetConsoleMode")?(uint64_t)(uintptr_t)win_GetConsoleMode:
streq(f,"GetCPInfo")?(uint64_t)(uintptr_t)win_GetCPInfo:
streq(f,"GetProcessTimes")||streq(f,"GetProcessId")||streq(f,"GetProcessHandleCount")||streq(f,"GetProductInfo")||streq(f,"ConnectNamedPipe")||streq(f,"DisconnectNamedPipe")||streq(f,"K32GetModuleInformation")||streq(f,"K32GetProcessMemoryInfo")||streq(f,"K32QueryWorkingSetEx")||streq(f,"K32GetPerformanceInfo")||streq(f,"InitOnceExecuteOnce")||streq(f,"GetThreadPriorityBoost")||streq(f,"IsValidLocale")||streq(f,"IsValidCodePage")||streq(f,"GetQueuedCompletionStatus")||streq(f,"InitializeProcThreadAttributeList")||streq(f,"GetThreadContext")||streq(f,"SetThreadPriority")||streq(f,"GetThreadId")||streq(f,"GetCurrentProcessorNumber")||streq(f,"GetUserDefaultLCID")||streq(f,"GetSystemDefaultLCID")||streq(f,"GetThreadLocale")||streq(f,"GetUserDefaultLocaleName")||streq(f,"CompareStringW")||streq(f,"GetNumaHighestNodeNumber")?(uint64_t)(uintptr_t)k_ret1:
streq(f,"GetEnvironmentStringsW")||streq(f,"FreeEnvironmentStringsW")||streq(f,"GetSystemDirectoryW")||streq(f,"GetTempPathW")||streq(f,"GetComputerNameExW")||streq(f,"GetLongPathNameW")||streq(f,"GetDriveTypeW")||streq(f,"EnumSystemLocalesW")||streq(f,"EnumSystemLocalesEx")||streq(f,"GetLogicalProcessorInformation")||streq(f,"GetProcessHeaps")||streq(f,"LCMapStringW")||streq(f,"GetTimeZoneInformation")||streq(f,"GetThreadPriority")||streq(f,"HeapWalk")||streq(f,"HeapDestroy")||streq(f,"HeapLock")||streq(f,"HeapUnlock")||streq(f,"GetConsoleOutputCP")||streq(f,"GetOEMCP")||streq(f,"IsBrowserProcess")||streq(f,"IsExtensionPointDisableSet")||streq(f,"GetInstallDetailsPayload")?(uint64_t)(uintptr_t)ucrt_ret0:
streq(f,"DeleteProcThreadAttributeList")?(uint64_t)(uintptr_t)ucrt_void:
streq(f,"GetNativeSystemInfo")?(uint64_t)(uintptr_t)win_GetNativeSystemInfo:
streq(f,"GetSystemInfo")?(uint64_t)(uintptr_t)win_GetSystemInfo:
streq(f,"IsProcessorFeaturePresent")?(uint64_t)(uintptr_t)win_IsProcessorFeaturePresent:
streq(f,"OpenProcess")||streq(f,"RegisterWaitForSingleObject")||streq(f,"VirtualAllocEx")||streq(f,"LoadLibraryExA")?(uint64_t)(uintptr_t)k_handle3:
streq(f,"PeekNamedPipe")||streq(f,"PostQueuedCompletionStatus")||streq(f,"QueryInformationJobObject")||streq(f,"QueryThreadCycleTime")||streq(f,"ReadConsoleW")||streq(f,"ReadDirectoryChangesW")||streq(f,"ReadProcessMemory")||streq(f,"RemoveDirectoryW")||streq(f,"ReplaceFileW")||streq(f,"SetConsoleCtrlHandler")||streq(f,"SetDefaultDllDirectories")||streq(f,"SetEnvironmentVariableW")||streq(f,"SetFileAttributesW")||streq(f,"SetFileInformationByHandle")||streq(f,"SetHandleInformation")||streq(f,"SetInformationJobObject")||streq(f,"SetNamedPipeHandleState")||streq(f,"SetProcessMitigationPolicy")||streq(f,"SetProcessShutdownParameters")||streq(f,"SetStdHandle")||streq(f,"SetThreadAffinityMask")||streq(f,"SetThreadInformation")||streq(f,"SetThreadPriorityBoost")||streq(f,"SystemTimeToTzSpecificLocalTime")||streq(f,"TerminateJobObject")||streq(f,"TransactNamedPipe")||streq(f,"UnlockFileEx")||streq(f,"UnregisterWaitEx")||streq(f,"UpdateProcThreadAttribute")||streq(f,"VerifyVersionInfoW")||streq(f,"VerSetConditionMask")||streq(f,"VirtualFreeEx")||streq(f,"WaitNamedPipeW")||streq(f,"WriteProcessMemory")||streq(f,"Wow64GetThreadContext")||streq(f,"PrefetchVirtualMemory")?(uint64_t)(uintptr_t)k_ret1:
streq(f,"NtQueryInformationProcess")||streq(f,"RtlCaptureStackBackTrace")||streq(f,"SleepEx")?(uint64_t)(uintptr_t)ucrt_ret0:
streq(f,"RtlInitUnicodeString")||streq(f,"RtlUnwind")||streq(f,"SignalChromeElf")||streq(f,"SignalInitializeCrashReporting")?(uint64_t)(uintptr_t)ucrt_void:
0;
}
static uint64_t win_unimpl(void) {
  if(g_unimpl_trace&&g_unimpl_n<120){uint64_t ra=(uint64_t)__builtin_return_address(0);rs_pc('U');rs_pc('M');rs_pc('@');rs_hx(ra);rs_pc('\r');rs_pc('\n');g_unimpl_n++;}
  return 0;
}
uint64_t amni_win32_unimpl_addr(void) { return (uint64_t)(uintptr_t)win_unimpl; }
static int win_InitCommonControlsEx(const void*x){(void)x;return 1;}
static void win_InitCommonControls(void){}
static uint64_t g_il_seq=0x49A00000ull;
static void* win_ImageList_Create(int cx,int cy,uint32_t f,int n,int g){(void)cx;(void)cy;(void)f;(void)n;(void)g;return (void*)(uintptr_t)(g_il_seq++);}
static int win_ImageList_Add(void*il,void*b,void*m){(void)il;(void)b;(void)m;return 0;}
static int win_ImageList_AddMasked(void*il,void*b,uint32_t c){(void)il;(void)b;(void)c;return 0;}
static int win_ImageList_ReplaceIcon(void*il,int i,void*ic){(void)il;(void)ic;return i;}
static int win_ImageList_Destroy(void*il){(void)il;return 1;}
static uint32_t win_ImageList_SetBkColor(void*il,uint32_t c){(void)il;(void)c;return 0xFFFFFFFFu;}
static int win_ImageList_Draw(void*il,int i,void*hdc,int x,int y,uint32_t s){(void)il;(void)i;(void)hdc;(void)x;(void)y;(void)s;return 1;}
static int win_ImageList_GetIconSize(void*il,int*cx,int*cy){(void)il;if(cx)*cx=16;if(cy)*cy=16;return 1;}
static int win_ImageList_GetImageCount(void*il){(void)il;return 0;}
static int win_GetUserNameW(void*buf,uint32_t*sz){if(buf&&sz&&*sz>=5){uint16_t*b=(uint16_t*)buf;b[0]='u';b[1]='s';b[2]='e';b[3]='r';b[4]=0;*sz=5;}else if(sz)*sz=5;return 1;}
static int win_AdjustTokenPrivileges(void*t,int d,void*n,uint32_t l,void*p,void*r){(void)t;(void)d;(void)n;(void)l;(void)p;(void)r;return 1;}
static int win_OpenProcessToken(void*p,uint32_t a,void*out){(void)p;(void)a;if(out)*(void**)out=(void*)(uintptr_t)0x70CE0001ull;return 1;}
static int win_LookupPrivilegeValueW(const void*s,const void*n,void*l){(void)s;(void)n;if(l)*(uint64_t*)l=0;return 1;}
static long win_LsaOpenPolicy(void*s,void*a,uint32_t acc,void*out){(void)s;(void)a;(void)acc;if(out)*(void**)out=(void*)(uintptr_t)0x70CE0002ull;return 0;}
static long win_LsaClose(void*h){(void)h;return 0;}
static long win_GenericLsaOk(void){return 0;}
static int win_GetFileSecurityW(const void*f,uint32_t si,void*sd,uint32_t l,uint32_t*n){(void)f;(void)si;(void)sd;(void)l;if(n)*n=0;return 0;}
static int win_GenericBoolOk(void){return 1;}
static int win_GenericBoolFalse(void){return 0;}
static long win_CompareFileTime(const void*a,const void*b){if(!a||!b)return 0;uint64_t x=*(const uint64_t*)a,y=*(const uint64_t*)b;return x<y?-1:(x>y?1:0);}
static int win_InitializeSecurityDescriptor(void*sd,uint32_t rev){(void)sd;(void)rev;return 1;}
static int win_SetSecurityDescriptorDacl(void*sd,int present,void*dacl,int def){(void)sd;(void)present;(void)dacl;(void)def;return 1;}
static uint32_t g_rng=0x9E3779B9u;
static long win_BCryptGenRandom(void*algo,uint8_t*buf,uint32_t len,uint32_t flags){(void)algo;(void)flags;if(buf)for(uint32_t i=0;i<len;i++){g_rng^=g_rng<<13;g_rng^=g_rng>>17;g_rng^=g_rng<<5;buf[i]=(uint8_t)g_rng;}return 0;}
static int win_ProcessPrng(uint8_t*buf,uint64_t len){if(buf)for(uint64_t i=0;i<len;i++){g_rng^=g_rng<<13;g_rng^=g_rng>>17;g_rng^=g_rng<<5;buf[i]=(uint8_t)g_rng;}return 1;}
static void* win_HeapReAlloc(void*heap,uint32_t flags,void*p,uint64_t size){(void)heap;(void)flags;return win_realloc(p,size);}
static int win_InitOnceBeginInitialize(void**once,uint32_t flags,int*pending,void**ctx){(void)flags;if(ctx)*ctx=0;if(once&&*once==(void*)2){if(pending)*pending=0;}else{if(once)*once=(void*)1;if(pending)*pending=1;}return 1;}
static int win_InitOnceComplete(void**once,uint32_t flags,void*ctx){(void)flags;(void)ctx;if(once)*once=(void*)2;return 1;}
static int win_GetSystemTimeAdjustment(uint32_t*adj,uint32_t*incr,int*disabled){if(adj)*adj=156250;if(incr)*incr=156250;if(disabled)*disabled=1;return 1;}
static uint64_t g_cert_h=0x0CE70000ull;
static void* win_CertOpenStore(void*a,uint32_t b,void*c,uint32_t d,const void*e){(void)a;(void)b;(void)c;(void)d;(void)e;return (void*)(uintptr_t)(++g_cert_h);}
static int win_CertCloseStore(void*s,uint32_t f){(void)s;(void)f;return 1;}
static int win_CertGetCertificateChain(void*a,void*b,void*c,void*d,void*e,uint32_t f,void*g,void*h){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g;(void)h;return 1;}
static int win_CertFreeCertificateChain(void*c){(void)c;return 1;}
static int win_CertFreeCertificateContext(void*c){(void)c;return 1;}
static void* win_CertCreateCertificateContext(uint32_t a,const void*b,uint32_t c){(void)a;(void)b;(void)c;return 0;}
static int win_CertAddCertificateContextToStore(void*a,const void*b,uint32_t c,void*d){(void)a;(void)b;(void)c;(void)d;return 1;}
static uint64_t g_fiber_h=0xF1BE0000ull;
static void* win_ConvertThreadToFiber(void*p){(void)p;return (void*)(uintptr_t)(++g_fiber_h);}
static int win_ConvertFiberToThread(void){return 1;}
static void* win_CreateFiber(uint64_t sz,void*proc,void*param){(void)sz;(void)proc;(void)param;return (void*)(uintptr_t)(++g_fiber_h);}
static void win_SwitchToFiber(void*f){(void)f;}
static void win_DeleteFiber(void*f){(void)f;}
static uint32_t win_GetVersion(void){return 0x23F00206u;}
static int win_CopyFileExW(const void*a,const void*b,void*c,void*d,void*e,uint32_t f){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;return 1;}
static void win_OutputDebugStringA(const char*s){if(g_write&&s){uint64_t n=0;while(s[n])n++;if(n){g_write(2,"[dbg] ",6);g_write(2,s,n);if(s[n-1]!='\n')g_write(2,"\n",1);}}}
static void win_OutputDebugStringW(const uint16_t*s){if(g_write&&s){char b[256];int o=0;while(s[o]&&o<255){b[o]=(char)(s[o]&0xFF);o++;}if(o){g_write(2,"[dbg] ",6);g_write(2,b,(uint64_t)o);g_write(2,"\n",1);}}}

uint64_t amni_win32_resolve(const char* dll, const char* func) {
    (void)dll;
    (func[0]=='_'&&func[1]=='o'&&func[2]=='_')?(void)(func+=3):(void)0;

    /* Fast-path O(1) FNV-1a dispatch for high-frequency Win32 APIs */
    switch (win_fnv1a(func)) {
        case 0x7F07C44Au: if (streq(func, "WriteFile")) return (uint64_t)(uintptr_t)win_WriteFile; break;
        case 0x54FCC943u: if (streq(func, "ReadFile")) return (uint64_t)(uintptr_t)win_ReadFile; break;
        case 0xFABA0065u: if (streq(func, "CloseHandle")) return (uint64_t)(uintptr_t)win_CloseHandle; break;
        case 0xBDCAC9CEu: if (streq(func, "CreateFileA")) return (uint64_t)(uintptr_t)win_CreateFileA; break;
        case 0xAFCAB3C4u: if (streq(func, "CreateFileW")) return (uint64_t)(uintptr_t)win_CreateFileW; break;
        case 0x44ED8118u: if (streq(func, "GetFileSize")) return (uint64_t)(uintptr_t)win_GetFileSize; break;
        case 0xFDC9EFCDu: if (streq(func, "GetFileSizeEx")) return (uint64_t)(uintptr_t)win_GetFileSizeEx; break;
        case 0xB7F5E1C2u: if (streq(func, "SetFilePointer")) return (uint64_t)(uintptr_t)win_SetFilePointer; break;
        case 0xE6629347u: if (streq(func, "SetFilePointerEx")) return (uint64_t)(uintptr_t)win_SetFilePointerEx; break;
        case 0x82417177u: if (streq(func, "DeleteFileA")) return (uint64_t)(uintptr_t)win_DeleteFileA; break;
        case 0x90418781u: if (streq(func, "DeleteFileW")) return (uint64_t)(uintptr_t)win_DeleteFileW; break;
        case 0x706946A9u: if (streq(func, "CopyFileA")) return (uint64_t)(uintptr_t)win_CopyFileA; break;
        case 0x6269309Fu: if (streq(func, "CopyFileW")) return (uint64_t)(uintptr_t)win_CopyFileW; break;
        case 0x5E31A159u: if (streq(func, "MoveFileA")) return (uint64_t)(uintptr_t)win_MoveFileA; break;
        case 0x7031BDAFu: if (streq(func, "MoveFileW")) return (uint64_t)(uintptr_t)win_MoveFileW; break;
        case 0xD7482F55u: if (streq(func, "FindFirstFileA")) return (uint64_t)(uintptr_t)win_FindFirstFileA; break;
        case 0xC1480CB3u: if (streq(func, "FindFirstFileW")) return (uint64_t)(uintptr_t)win_FindFirstFileW; break;
        case 0x6F4D1398u: if (streq(func, "FindNextFileA")) return (uint64_t)(uintptr_t)win_FindNextFileA; break;
        case 0x854D363Au: if (streq(func, "FindNextFileW")) return (uint64_t)(uintptr_t)win_FindNextFileW; break;
        case 0xDD35C6E6u: if (streq(func, "FindClose")) return (uint64_t)(uintptr_t)win_FindClose; break;
        case 0xAFAC650Du: if (streq(func, "AddVectoredExceptionHandler")) return (uint64_t)(uintptr_t)win_AddVectoredExceptionHandler; break;
        case 0x7F088548u: if (streq(func, "RemoveVectoredExceptionHandler")) return (uint64_t)(uintptr_t)win_RemoveVectoredExceptionHandler; break;
        case 0x0ABF23CDu: if (streq(func, "SetUnhandledExceptionFilter")) return (uint64_t)(uintptr_t)win_SetUnhandledExceptionFilter; break;
        case 0xC1D5565Cu: if (streq(func, "RaiseException")) return (uint64_t)(uintptr_t)win_RaiseException; break;
        case 0x3F75A588u: if (streq(func, "FormatMessageA")) return (uint64_t)(uintptr_t)win_FormatMessageA; break;
        case 0x357595CAu: if (streq(func, "FormatMessageW")) return (uint64_t)(uintptr_t)win_FormatMessageW; break;
        case 0x5056DF37u: if (streq(func, "GetLastError")) return (uint64_t)(uintptr_t)win_GetLastError; break;
        case 0x21DDCD8Bu: if (streq(func, "SetLastError")) return (uint64_t)(uintptr_t)win_SetLastError; break;
        case 0xE3B9876Au: if (streq(func, "GetStdHandle")) return (uint64_t)(uintptr_t)win_GetStdHandle; break;
        case 0x86FE8652u: if (streq(func, "GetProcessHeap")) return (uint64_t)(uintptr_t)win_GetProcessHeap; break;
        case 0x0184ED74u: if (streq(func, "HeapAlloc")) return (uint64_t)(uintptr_t)win_HeapAlloc; break;
        case 0x29630F3Du: if (streq(func, "HeapFree")) return (uint64_t)(uintptr_t)win_HeapFree; break;
        case 0x53A65E77u: if (streq(func, "HeapReAlloc")) return (uint64_t)(uintptr_t)win_HeapReAlloc; break;
        case 0x03285501u: if (streq(func, "VirtualAlloc")) return (uint64_t)(uintptr_t)win_VirtualAlloc; break;
        case 0x3A9ACC72u: if (streq(func, "VirtualFree")) return (uint64_t)(uintptr_t)win_VirtualFree; break;
        case 0xBE4D5EF8u: if (streq(func, "VirtualQuery")) return (uint64_t)(uintptr_t)win_VirtualQuery; break;
        case 0x305CAA6Du: if (streq(func, "VirtualQueryEx")) return (uint64_t)(uintptr_t)win_VirtualQueryEx; break;
        case 0x820621F3u: if (streq(func, "VirtualProtect")) return (uint64_t)(uintptr_t)win_VirtualProtect; break;
        case 0x00014C8Eu: if (streq(func, "VirtualProtectEx")) return (uint64_t)(uintptr_t)win_VirtualProtectEx; break;
        case 0x6DD8A845u: if (streq(func, "GetCurrentProcess")) return (uint64_t)(uintptr_t)win_GetCurrentProcess; break;
        case 0x9BC5A608u: if (streq(func, "GetCurrentThread")) return (uint64_t)(uintptr_t)win_GetCurrentThread; break;
        case 0x020A0780u: if (streq(func, "GetCurrentProcessId")) return (uint64_t)(uintptr_t)win_GetCurrentProcessId; break;
        case 0xEBCDFE95u: if (streq(func, "GetCurrentThreadId")) return (uint64_t)(uintptr_t)win_GetCurrentThreadId; break;
        case 0x0F4D8B55u: if (streq(func, "GetTickCount")) return (uint64_t)(uintptr_t)win_GetTickCount; break;
        case 0x18017917u: if (streq(func, "GetTickCount64")) return (uint64_t)(uintptr_t)win_GetTickCount64; break;
        case 0x27C5F681u: if (streq(func, "QueryPerformanceCounter")) return (uint64_t)(uintptr_t)win_QueryPerformanceCounter; break;
        case 0xFDD349F7u: if (streq(func, "QueryPerformanceFrequency")) return (uint64_t)(uintptr_t)win_QueryPerformanceFrequency; break;
        case 0x57ECBC3Fu: if (streq(func, "GetStartupInfoA")) return (uint64_t)(uintptr_t)win_GetStartupInfoA; break;
        case 0x65ECD249u: if (streq(func, "GetStartupInfoW")) return (uint64_t)(uintptr_t)win_GetStartupInfoW; break;
        case 0xF642E4F7u: if (streq(func, "ExpandEnvironmentStringsA")) return (uint64_t)(uintptr_t)win_ExpandEnvironmentStringsA; break;
        case 0x0442FB01u: if (streq(func, "ExpandEnvironmentStringsW")) return (uint64_t)(uintptr_t)win_ExpandEnvironmentStringsW; break;
        case 0x0E80FD3Au: if (streq(func, "ExitProcess")) return (uint64_t)(uintptr_t)win_ExitProcess; break;
        case 0x2FA62CA8u: if (streq(func, "Sleep")) return (uint64_t)(uintptr_t)win_Sleep; break;
        case 0x9053F9C2u: if (streq(func, "MultiByteToWideChar")) return (uint64_t)(uintptr_t)win_MultiByteToWideChar; break;
        case 0xE682DD7Eu: if (streq(func, "WideCharToMultiByte")) return (uint64_t)(uintptr_t)win_WideCharToMultiByte; break;
        case 0xE463DA3Cu: if (streq(func, "GetModuleHandleA")) return (uint64_t)(uintptr_t)win_GetModuleHandleA; break;
        case 0x60007775u: if (streq(func, "GetCommandLineA")) return (uint64_t)(uintptr_t)win_GetCommandLineA; break;
        case 0x4A0054D3u: if (streq(func, "GetCommandLineW")) return (uint64_t)(uintptr_t)win_GetCommandLineW; break;
        case 0xC3D48B63u: if (streq(func, "GetEnvironmentVariableA")) return (uint64_t)(uintptr_t)win_GetEnvironmentVariableA; break;
        case 0xB9D47BA5u: if (streq(func, "GetEnvironmentVariableW")) return (uint64_t)(uintptr_t)win_GetEnvironmentVariableW; break;
        case 0x3226738Cu: if (streq(func, "WriteConsoleA")) return (uint64_t)(uintptr_t)win_WriteConsoleA; break;
        case 0x40268996u: if (streq(func, "WriteConsoleW")) return (uint64_t)(uintptr_t)win_WriteConsoleW; break;
        case 0x8BEB9585u: if (streq(func, "OpenClipboard")) return (uint64_t)(uintptr_t)win_OpenClipboard; break;
        case 0xDD5FCC0Bu: if (streq(func, "CloseClipboard")) return (uint64_t)(uintptr_t)win_CloseClipboard; break;
        case 0xE5060E98u: if (streq(func, "EmptyClipboard")) return (uint64_t)(uintptr_t)win_EmptyClipboard; break;
        case 0x1D2AF593u: if (streq(func, "SetClipboardData")) return (uint64_t)(uintptr_t)win_SetClipboardData; break;
        case 0x849D10E7u: if (streq(func, "GetClipboardData")) return (uint64_t)(uintptr_t)win_GetClipboardData; break;
        case 0x946B4E35u: if (streq(func, "IsClipboardFormatAvailable")) return (uint64_t)(uintptr_t)win_IsClipboardFormatAvailable; break;
        case 0xE64D96DAu: if (streq(func, "EnumClipboardFormats")) return (uint64_t)(uintptr_t)win_EnumClipboardFormats; break;
        case 0x9B72A0E4u: if (streq(func, "RegisterClipboardFormatA")) return (uint64_t)(uintptr_t)win_RegisterClipboardFormatA; break;
        case 0xA972B6EEu: if (streq(func, "RegisterClipboardFormatW")) return (uint64_t)(uintptr_t)win_RegisterClipboardFormatW; break;
        case 0xFFC2430Fu: if (streq(func, "TextOutW")) return (uint64_t)(uintptr_t)win_TextOutW; break;
        case 0xF9B3400Fu: if (streq(func, "DrawTextA")) return (uint64_t)(uintptr_t)win_DrawTextA; break;
        case 0xE7B323B9u: if (streq(func, "DrawTextW")) return (uint64_t)(uintptr_t)win_DrawTextW; break;
        case 0xB40CEF12u: if (streq(func, "GetTextExtentPoint32A")) return (uint64_t)(uintptr_t)win_GetTextExtentPoint32A; break;
        case 0xBE0CFED0u: if (streq(func, "GetTextExtentPoint32W")) return (uint64_t)(uintptr_t)win_GetTextExtentPoint32W; break;
        case 0x388019ECu: if (streq(func, "GetTextMetricsA")) return (uint64_t)(uintptr_t)win_GetTextMetricsA; break;
        case 0x46802FF6u: if (streq(func, "GetTextMetricsW")) return (uint64_t)(uintptr_t)win_GetTextMetricsW; break;
        case 0x83B8D5ABu: if (streq(func, "SetWindowPos")) return (uint64_t)(uintptr_t)win_SetWindowPos; break;
        case 0xC2988208u: if (streq(func, "MoveWindow")) return (uint64_t)(uintptr_t)win_MoveWindow; break;
        case 0x6E7A95D6u: if (streq(func, "GetWindowPlacement")) return (uint64_t)(uintptr_t)win_GetWindowPlacement; break;
        case 0x1BDDD9C2u: if (streq(func, "SetWindowPlacement")) return (uint64_t)(uintptr_t)win_SetWindowPlacement; break;
        case 0xF98E3105u: if (streq(func, "InitializeCriticalSection")) return (uint64_t)(uintptr_t)win_InitializeCriticalSection; break;
        case 0xC429E295u: if (streq(func, "InitializeCriticalSectionAndSpinCount")) return (uint64_t)(uintptr_t)win_InitializeCriticalSectionAndSpinCount; break;
        case 0xE3735F52u: if (streq(func, "DeleteCriticalSection")) return (uint64_t)(uintptr_t)win_DeleteCriticalSection; break;
        case 0xE91B4077u: if (streq(func, "EnterCriticalSection")) return (uint64_t)(uintptr_t)win_EnterCriticalSection; break;
        case 0xC70DD340u: if (streq(func, "LeaveCriticalSection")) return (uint64_t)(uintptr_t)win_LeaveCriticalSection; break;
        case 0x6BD683A8u: if (streq(func, "TryEnterCriticalSection")) return (uint64_t)(uintptr_t)win_TryEnterCriticalSection; break;
        case 0xDC79087Cu: if (streq(func, "InterlockedIncrement")) return (uint64_t)(uintptr_t)win_InterlockedIncrement; break;
        case 0x0918D514u: if (streq(func, "InterlockedDecrement")) return (uint64_t)(uintptr_t)win_InterlockedDecrement; break;
        case 0xAF4C5EEEu: if (streq(func, "InterlockedExchange")) return (uint64_t)(uintptr_t)win_InterlockedExchange; break;
        case 0x9948B187u: if (streq(func, "InterlockedCompareExchange")) return (uint64_t)(uintptr_t)win_InterlockedCompareExchange; break;
        case 0x3FD61D2Du: if (streq(func, "InterlockedExchangeAdd")) return (uint64_t)(uintptr_t)win_InterlockedExchangeAdd; break;
        case 0xF42B587Eu: if (streq(func, "InterlockedIncrement64")) return (uint64_t)(uintptr_t)win_InterlockedIncrement64; break;
        case 0x7305E436u: if (streq(func, "InterlockedDecrement64")) return (uint64_t)(uintptr_t)win_InterlockedDecrement64; break;
        case 0x4D362874u: if (streq(func, "InterlockedExchange64")) return (uint64_t)(uintptr_t)win_InterlockedExchange64; break;
        case 0x20E128B5u: if (streq(func, "InterlockedCompareExchange64")) return (uint64_t)(uintptr_t)win_InterlockedCompareExchange64; break;
        case 0x53B2070Fu: if (streq(func, "LoadLibraryA")) return (uint64_t)(uintptr_t)win_LoadLibraryA; break;
        case 0x41B1EAB9u: if (streq(func, "LoadLibraryW")) return (uint64_t)(uintptr_t)win_LoadLibraryW; break;
        case 0x06D10460u: if (streq(func, "LoadLibraryExA")) return (uint64_t)(uintptr_t)win_LoadLibraryExA; break;
        case 0xAB45C5EEu: if (streq(func, "FreeLibrary")) return (uint64_t)(uintptr_t)win_FreeLibrary; break;
        case 0xF8F45725u: if (streq(func, "GetProcAddress")) return (uint64_t)(uintptr_t)win_GetProcAddress; break;
        case 0x4EE84FB8u: if (streq(func, "SetTimer")) return (uint64_t)(uintptr_t)win_SetTimer; break;
        case 0x9FF71B06u: if (streq(func, "KillTimer")) return (uint64_t)(uintptr_t)win_KillTimer; break;
        case 0x537F795Bu: if (streq(func, "TlsAlloc")) return (uint64_t)(uintptr_t)win_TlsAlloc; break;
        case 0xCCD84087u: if (streq(func, "TlsGetValue")) return (uint64_t)(uintptr_t)win_TlsGetValue; break;
        case 0x7E0DB2F3u: if (streq(func, "TlsSetValue")) return (uint64_t)(uintptr_t)win_TlsSetValue; break;
        case 0x182A6F20u: if (streq(func, "TlsFree")) return (uint64_t)(uintptr_t)win_TlsFree; break;
        case 0xDBACFB39u: if (streq(func, "FlsAlloc")) return (uint64_t)(uintptr_t)win_FlsAlloc; break;
        case 0x24BE8561u: if (streq(func, "FlsGetValue")) return (uint64_t)(uintptr_t)win_FlsGetValue; break;
        case 0x93D31E35u: if (streq(func, "FlsSetValue")) return (uint64_t)(uintptr_t)win_FlsSetValue; break;
        case 0x9A41256Au: if (streq(func, "FlsFree")) return (uint64_t)(uintptr_t)win_FlsFree; break;
        case 0xC46E9C3Bu: if (streq(func, "SystemTimeToFileTime")) return (uint64_t)(uintptr_t)win_SystemTimeToFileTime; break;
        case 0xD72C3677u: if (streq(func, "FileTimeToSystemTime")) return (uint64_t)(uintptr_t)win_FileTimeToSystemTime; break;
        case 0x984BFAC3u: if (streq(func, "CompareFileTime")) return (uint64_t)(uintptr_t)win_CompareFileTime; break;
        case 0xAC945291u: if (streq(func, "FileTimeToLocalFileTime")) return (uint64_t)(uintptr_t)win_FileTimeToLocalFileTime; break;
        case 0xFC912B25u: if (streq(func, "LocalFileTimeToFileTime")) return (uint64_t)(uintptr_t)win_LocalFileTimeToFileTime; break;
        case 0xD1420ADAu: if (streq(func, "CreateCompatibleDC")) return (uint64_t)(uintptr_t)win_CreateCompatibleDC; break;
        case 0xBA44928Bu: if (streq(func, "DeleteDC")) return (uint64_t)(uintptr_t)win_DeleteDC; break;
        case 0xB9D36FF0u: if (streq(func, "CreateCompatibleBitmap")) return (uint64_t)(uintptr_t)win_CreateCompatibleBitmap; break;
        case 0x54D0385Eu: if (streq(func, "CreateBitmap")) return (uint64_t)(uintptr_t)win_CreateBitmap; break;
        case 0x2A7904CEu: if (streq(func, "BitBlt")) return (uint64_t)(uintptr_t)win_BitBlt; break;
        case 0xC9620821u: if (streq(func, "SetPixel")) return (uint64_t)(uintptr_t)win_SetPixel; break;
        case 0x7B27A41Du: if (streq(func, "GetPixel")) return (uint64_t)(uintptr_t)win_GetPixel; break;
        case 0x8D74F842u: if (streq(func, "SelectObject")) return (uint64_t)(uintptr_t)win_SelectObject; break;
        case 0xFCAAA581u: if (streq(func, "DeleteObject")) return (uint64_t)(uintptr_t)win_DeleteObject; break;
        default: break;
    }

    uint64_t uc=amni_ucrt_resolve(func); if(uc) return uc;
    uint64_t k2=amni_kern2_resolve(func); if(k2) return k2;
    return streq(func, "_acmdln")?(uint64_t)(uintptr_t)&g_acmdln_var:
           streq(func, "_wcmdln")?(uint64_t)(uintptr_t)&g_wcmdln_var:
           streq(func, "WSAStartup")?(uint64_t)(uintptr_t)win_WSAStartup:
           streq(func, "WSACleanup")?(uint64_t)(uintptr_t)win_WSACleanup:
           streq(func, "WSAGetLastError")?(uint64_t)(uintptr_t)win_WSAGetLastError:
           streq(func, "WSASetLastError")?(uint64_t)(uintptr_t)win_WSASetLastError:
           streq(func, "socket")?(uint64_t)(uintptr_t)win_socket:
           streq(func, "closesocket")?(uint64_t)(uintptr_t)win_closesocket:
           streq(func, "bind")?(uint64_t)(uintptr_t)win_bind:
           streq(func, "listen")?(uint64_t)(uintptr_t)win_listen:
           streq(func, "connect")?(uint64_t)(uintptr_t)win_connect:
           streq(func, "accept")?(uint64_t)(uintptr_t)win_accept:
           streq(func, "send")?(uint64_t)(uintptr_t)win_send:
           streq(func, "recv")?(uint64_t)(uintptr_t)win_recv:
           streq(func, "sendto")?(uint64_t)(uintptr_t)win_sendto:
           streq(func, "recvfrom")?(uint64_t)(uintptr_t)win_recvfrom:
           streq(func, "select")?(uint64_t)(uintptr_t)win_select:
           streq(func, "ioctlsocket")?(uint64_t)(uintptr_t)win_ioctlsocket:
           streq(func, "setsockopt")?(uint64_t)(uintptr_t)win_setsockopt:
           streq(func, "getsockopt")?(uint64_t)(uintptr_t)win_getsockopt:
           streq(func, "getsockname")?(uint64_t)(uintptr_t)win_getsockname:
           streq(func, "getpeername")?(uint64_t)(uintptr_t)win_getpeername:
           streq(func, "htons")?(uint64_t)(uintptr_t)win_htons:
           streq(func, "ntohs")?(uint64_t)(uintptr_t)win_ntohs:
           streq(func, "htonl")?(uint64_t)(uintptr_t)win_htonl:
           streq(func, "ntohl")?(uint64_t)(uintptr_t)win_ntohl:
           streq(func, "inet_addr")?(uint64_t)(uintptr_t)win_inet_addr:
           streq(func, "inet_ntoa")?(uint64_t)(uintptr_t)win_inet_ntoa:
           streq(func, "gethostbyname")?(uint64_t)(uintptr_t)win_gethostbyname:
           streq(func, "getaddrinfo")?(uint64_t)(uintptr_t)win_getaddrinfo:
           streq(func, "freeaddrinfo")?(uint64_t)(uintptr_t)win_freeaddrinfo:
           streq(func, "shutdown")?(uint64_t)(uintptr_t)win_shutdown:
           streq(func, "WSACreateEvent")?(uint64_t)(uintptr_t)win_WSACreateEvent:
           streq(func, "WSACloseEvent")?(uint64_t)(uintptr_t)win_WSACloseEvent:
           streq(func, "WSASetEvent")?(uint64_t)(uintptr_t)win_WSASetEvent:
           streq(func, "WSAResetEvent")?(uint64_t)(uintptr_t)win_WSAResetEvent:
           streq(func, "WSAWaitForMultipleEvents")?(uint64_t)(uintptr_t)win_WSAWaitForMultipleEvents:
           streq(func, "WSAEventSelect")?(uint64_t)(uintptr_t)win_WSAEventSelect:
           streq(func, "InternetOpenA")?(uint64_t)(uintptr_t)win_InternetOpenA:
           streq(func, "InternetOpenW")?(uint64_t)(uintptr_t)win_InternetOpenW:
           streq(func, "InternetConnectA")?(uint64_t)(uintptr_t)win_InternetConnectA:
           streq(func, "InternetConnectW")?(uint64_t)(uintptr_t)win_InternetConnectW:
           streq(func, "HttpOpenRequestA")?(uint64_t)(uintptr_t)win_HttpOpenRequestA:
           streq(func, "HttpOpenRequestW")?(uint64_t)(uintptr_t)win_HttpOpenRequestW:
           streq(func, "HttpSendRequestA")?(uint64_t)(uintptr_t)win_HttpSendRequestA:
           streq(func, "HttpSendRequestW")?(uint64_t)(uintptr_t)win_HttpSendRequestW:
           streq(func, "InternetOpenUrlA")?(uint64_t)(uintptr_t)win_InternetOpenUrlA:
           streq(func, "InternetOpenUrlW")?(uint64_t)(uintptr_t)win_InternetOpenUrlW:
           streq(func, "HttpQueryInfoA")?(uint64_t)(uintptr_t)win_HttpQueryInfoA:
           streq(func, "HttpQueryInfoW")?(uint64_t)(uintptr_t)win_HttpQueryInfoW:
           streq(func, "InternetReadFile")?(uint64_t)(uintptr_t)win_InternetReadFile:
           streq(func, "InternetCloseHandle")?(uint64_t)(uintptr_t)win_InternetCloseHandle:
           streq(func, "InternetGetConnectedState")?(uint64_t)(uintptr_t)win_InternetGetConnectedState:
           streq(func, "InternetQueryOptionA")?(uint64_t)(uintptr_t)win_InternetQueryOptionA:
           streq(func, "InternetSetOptionA")?(uint64_t)(uintptr_t)win_InternetSetOptionA:
           streq(func, "WinHttpOpen")?(uint64_t)(uintptr_t)win_WinHttpOpen:
           streq(func, "WinHttpConnect")?(uint64_t)(uintptr_t)win_WinHttpConnect:
           streq(func, "WinHttpOpenRequest")?(uint64_t)(uintptr_t)win_WinHttpOpenRequest:
           streq(func, "WinHttpSendRequest")?(uint64_t)(uintptr_t)win_WinHttpSendRequest:
           streq(func, "WinHttpReceiveResponse")?(uint64_t)(uintptr_t)win_WinHttpReceiveResponse:
           streq(func, "WinHttpQueryDataAvailable")?(uint64_t)(uintptr_t)win_WinHttpQueryDataAvailable:
           streq(func, "WinHttpReadData")?(uint64_t)(uintptr_t)win_WinHttpReadData:
           streq(func, "WinHttpCloseHandle")?(uint64_t)(uintptr_t)win_WinHttpCloseHandle:
           streq(func, "WinHttpQueryHeaders")?(uint64_t)(uintptr_t)win_WinHttpQueryHeaders:
           streq(func, "WinHttpCrackUrl")?(uint64_t)(uintptr_t)win_WinHttpCrackUrl:
           streq(func, "CryptAcquireContextA")?(uint64_t)(uintptr_t)win_CryptAcquireContextA:
           streq(func, "CryptAcquireContextW")?(uint64_t)(uintptr_t)win_CryptAcquireContextW:
           streq(func, "CryptReleaseContext")?(uint64_t)(uintptr_t)win_CryptReleaseContext:
           streq(func, "CryptGenRandom")?(uint64_t)(uintptr_t)win_CryptGenRandom:
           streq(func, "CryptCreateHash")?(uint64_t)(uintptr_t)win_CryptCreateHash:
           streq(func, "CryptHashData")?(uint64_t)(uintptr_t)win_CryptHashData:
           streq(func, "CryptGetHashParam")?(uint64_t)(uintptr_t)win_CryptGetHashParam:
           streq(func, "CryptDestroyHash")?(uint64_t)(uintptr_t)win_CryptDestroyHash:
           streq(func, "CryptDeriveKey")?(uint64_t)(uintptr_t)win_CryptDeriveKey:
           streq(func, "CryptDestroyKey")?(uint64_t)(uintptr_t)win_CryptDestroyKey:
           streq(func, "SysAllocString")?(uint64_t)(uintptr_t)win_SysAllocString:
           streq(func, "SysAllocStringLen")?(uint64_t)(uintptr_t)win_SysAllocStringLen:
           streq(func, "SysFreeString")?(uint64_t)(uintptr_t)win_SysFreeString:
           streq(func, "SysStringLen")?(uint64_t)(uintptr_t)win_SysStringLen:
           streq(func, "SysStringByteLen")?(uint64_t)(uintptr_t)win_SysStringByteLen:
           streq(func, "VariantInit")?(uint64_t)(uintptr_t)win_VariantInit:
           streq(func, "VariantClear")?(uint64_t)(uintptr_t)win_VariantClear:
           streq(func, "VariantCopy")?(uint64_t)(uintptr_t)win_VariantCopy:
           streq(func, "CommandLineToArgvW")?(uint64_t)(uintptr_t)win_CommandLineToArgvW:
           streq(func, "SHGetFolderPathA")?(uint64_t)(uintptr_t)win_SHGetFolderPathA:
           streq(func, "SHGetFolderPathW")?(uint64_t)(uintptr_t)win_SHGetFolderPathW:
           streq(func, "SHGetSpecialFolderPathA")?(uint64_t)(uintptr_t)win_SHGetSpecialFolderPathA:
           streq(func, "SHGetSpecialFolderPathW")?(uint64_t)(uintptr_t)win_SHGetSpecialFolderPathW:
           streq(func, "SHGetKnownFolderPath")?(uint64_t)(uintptr_t)win_SHGetKnownFolderPath:
           streq(func, "ShellExecuteA")?(uint64_t)(uintptr_t)win_ShellExecuteA:
           streq(func, "ShellExecuteW")?(uint64_t)(uintptr_t)win_ShellExecuteW:
           streq(func, "ShellExecuteExA")?(uint64_t)(uintptr_t)win_ShellExecuteExA:
           streq(func, "ShellExecuteExW")?(uint64_t)(uintptr_t)win_ShellExecuteExW:
           streq(func, "RegOpenKeyExA")?(uint64_t)(uintptr_t)win_RegOpenKeyExA:
           streq(func, "RegOpenKeyExW")?(uint64_t)(uintptr_t)win_RegOpenKeyExW:
           streq(func, "RegOpenKeyA")?(uint64_t)(uintptr_t)win_RegOpenKeyA:
           streq(func, "RegOpenKeyW")?(uint64_t)(uintptr_t)win_RegOpenKeyW:
           streq(func, "RegCreateKeyExA")?(uint64_t)(uintptr_t)win_RegCreateKeyExA:
           streq(func, "RegCreateKeyExW")?(uint64_t)(uintptr_t)win_RegCreateKeyExW:
           streq(func, "RegCreateKeyA")?(uint64_t)(uintptr_t)win_RegCreateKeyA:
           streq(func, "RegCreateKeyW")?(uint64_t)(uintptr_t)win_RegCreateKeyW:
           streq(func, "RegQueryValueExA")?(uint64_t)(uintptr_t)win_RegQueryValueExA:
           streq(func, "RegQueryValueExW")?(uint64_t)(uintptr_t)win_RegQueryValueExW:
           streq(func, "RegSetValueExA")?(uint64_t)(uintptr_t)win_RegSetValueExA:
           streq(func, "RegSetValueExW")?(uint64_t)(uintptr_t)win_RegSetValueExW:
           streq(func, "RegCloseKey")?(uint64_t)(uintptr_t)win_RegCloseKey:
           streq(func, "RegEnumKeyExA")?(uint64_t)(uintptr_t)win_RegEnumKeyExA:
           streq(func, "RegEnumKeyExW")?(uint64_t)(uintptr_t)win_RegEnumKeyExW:
           streq(func, "RegEnumValueA")?(uint64_t)(uintptr_t)win_RegEnumValueA:
           streq(func, "RegEnumValueW")?(uint64_t)(uintptr_t)win_RegEnumValueW:
           streq(func, "RegQueryInfoKeyA")?(uint64_t)(uintptr_t)win_RegQueryInfoKeyA:
           streq(func, "RegQueryInfoKeyW")?(uint64_t)(uintptr_t)win_RegQueryInfoKeyW:
           streq(func, "RegDeleteKeyA")||streq(func, "RegDeleteKeyExA")?(uint64_t)(uintptr_t)win_RegDeleteKeyA:
           streq(func, "RegDeleteKeyW")||streq(func, "RegDeleteKeyExW")?(uint64_t)(uintptr_t)win_RegDeleteKeyW:
           streq(func, "RegDeleteValueA")?(uint64_t)(uintptr_t)win_RegDeleteValueA:
           streq(func, "RegDeleteValueW")?(uint64_t)(uintptr_t)win_RegDeleteValueW:
           streq(func, "RegFlushKey")?(uint64_t)(uintptr_t)win_RegFlushKey:
           streq(func, "InitCommonControlsEx")?(uint64_t)(uintptr_t)win_InitCommonControlsEx:
           streq(func, "InitCommonControls")?(uint64_t)(uintptr_t)win_InitCommonControls:
           streq(func, "ImageList_Create")?(uint64_t)(uintptr_t)win_ImageList_Create:
           streq(func, "ImageList_Add")?(uint64_t)(uintptr_t)win_ImageList_Add:
           streq(func, "ImageList_AddMasked")?(uint64_t)(uintptr_t)win_ImageList_AddMasked:
           streq(func, "ImageList_ReplaceIcon")?(uint64_t)(uintptr_t)win_ImageList_ReplaceIcon:
           streq(func, "ImageList_Destroy")?(uint64_t)(uintptr_t)win_ImageList_Destroy:
           streq(func, "ImageList_SetBkColor")?(uint64_t)(uintptr_t)win_ImageList_SetBkColor:
           streq(func, "ImageList_Draw")?(uint64_t)(uintptr_t)win_ImageList_Draw:
           streq(func, "ImageList_GetIconSize")?(uint64_t)(uintptr_t)win_ImageList_GetIconSize:
           streq(func, "ImageList_GetImageCount")?(uint64_t)(uintptr_t)win_ImageList_GetImageCount:
           streq(func, "GetUserNameW")?(uint64_t)(uintptr_t)win_GetUserNameW:
           streq(func, "AdjustTokenPrivileges")?(uint64_t)(uintptr_t)win_AdjustTokenPrivileges:
           streq(func, "OpenProcessToken")?(uint64_t)(uintptr_t)win_OpenProcessToken:
           streq(func, "LookupPrivilegeValueW")?(uint64_t)(uintptr_t)win_LookupPrivilegeValueW:
           streq(func, "LsaOpenPolicy")?(uint64_t)(uintptr_t)win_LsaOpenPolicy:
           streq(func, "LsaClose")?(uint64_t)(uintptr_t)win_LsaClose:
           streq(func, "LsaAddAccountRights")?(uint64_t)(uintptr_t)win_GenericLsaOk:
           streq(func, "LsaRemoveAccountRights")?(uint64_t)(uintptr_t)win_GenericLsaOk:
           streq(func, "LsaEnumerateAccountRights")?(uint64_t)(uintptr_t)win_GenericLsaOk:
           streq(func, "LookupAccountNameW")?(uint64_t)(uintptr_t)win_GenericBoolFalse:
           streq(func, "LookupAccountSidW")?(uint64_t)(uintptr_t)win_GenericBoolFalse:
           streq(func, "GetFileSecurityW")?(uint64_t)(uintptr_t)win_GetFileSecurityW:
           streq(func, "SetFileSecurityW")?(uint64_t)(uintptr_t)win_GenericBoolOk:
           streq(func, "CompareFileTime")?(uint64_t)(uintptr_t)win_CompareFileTime:
           streq(func, "InitializeSecurityDescriptor")?(uint64_t)(uintptr_t)win_InitializeSecurityDescriptor:
           streq(func, "SetSecurityDescriptorDacl")?(uint64_t)(uintptr_t)win_SetSecurityDescriptorDacl:
           streq(func, "BCryptGenRandom")?(uint64_t)(uintptr_t)win_BCryptGenRandom:
           streq(func, "CertOpenStore")?(uint64_t)(uintptr_t)win_CertOpenStore:
           streq(func, "CertOpenSystemStoreW")||streq(func,"CertOpenSystemStoreA")?(uint64_t)(uintptr_t)win_CertOpenStore:
           streq(func, "CertCloseStore")?(uint64_t)(uintptr_t)win_CertCloseStore:
           streq(func, "CertGetCertificateChain")?(uint64_t)(uintptr_t)win_CertGetCertificateChain:
           streq(func, "CertFreeCertificateChain")?(uint64_t)(uintptr_t)win_CertFreeCertificateChain:
           streq(func, "CertFreeCertificateContext")?(uint64_t)(uintptr_t)win_CertFreeCertificateContext:
           streq(func, "CertCreateCertificateContext")?(uint64_t)(uintptr_t)win_CertCreateCertificateContext:
           streq(func, "CertAddCertificateContextToStore")?(uint64_t)(uintptr_t)win_CertAddCertificateContextToStore:
           streq(func, "ConvertThreadToFiber")?(uint64_t)(uintptr_t)win_ConvertThreadToFiber:
           streq(func, "ConvertFiberToThread")?(uint64_t)(uintptr_t)win_ConvertFiberToThread:
           streq(func, "CreateFiber")?(uint64_t)(uintptr_t)win_CreateFiber:
           streq(func, "SwitchToFiber")?(uint64_t)(uintptr_t)win_SwitchToFiber:
           streq(func, "DeleteFiber")?(uint64_t)(uintptr_t)win_DeleteFiber:
           streq(func, "GetVersion")?(uint64_t)(uintptr_t)win_GetVersion:
           streq(func, "CopyFileExW")?(uint64_t)(uintptr_t)win_CopyFileExW:
           streq(func, "RegisterClassA")||streq(func,"RegisterClassExA")?(uint64_t)(uintptr_t)win_RegisterClassA:
           streq(func, "RegisterClassW")||streq(func,"RegisterClassExW")?(uint64_t)(uintptr_t)win_RegisterClassW:
           streq(func, "CreateWindowExA")||streq(func,"CreateWindowA")?(uint64_t)(uintptr_t)win_CreateWindowExA:
           streq(func, "CreateWindowExW")||streq(func,"CreateWindowW")?(uint64_t)(uintptr_t)win_CreateWindowExW:
           streq(func, "ShowWindow")?(uint64_t)(uintptr_t)win_ShowWindow:
           streq(func, "UpdateWindow")?(uint64_t)(uintptr_t)win_UpdateWindow:
           streq(func, "DestroyWindow")?(uint64_t)(uintptr_t)win_DestroyWindow:
           streq(func, "DefWindowProcA")?(uint64_t)(uintptr_t)win_DefWindowProcA:
           streq(func, "DefWindowProcW")?(uint64_t)(uintptr_t)win_DefWindowProcW:
           streq(func, "GetClientRect")?(uint64_t)(uintptr_t)win_GetClientRect:
           streq(func, "GetSystemMetrics")?(uint64_t)(uintptr_t)win_GetSystemMetrics:
           streq(func, "GetMessageA")?(uint64_t)(uintptr_t)win_GetMessageA:
           streq(func, "GetMessageW")?(uint64_t)(uintptr_t)win_GetMessageW:
           streq(func, "PeekMessageA")?(uint64_t)(uintptr_t)win_PeekMessageA:
           streq(func, "PeekMessageW")?(uint64_t)(uintptr_t)win_PeekMessageW:
           streq(func, "TranslateMessage")?(uint64_t)(uintptr_t)win_TranslateMessage:
           streq(func, "DispatchMessageA")?(uint64_t)(uintptr_t)win_DispatchMessageA:
           streq(func, "DispatchMessageW")?(uint64_t)(uintptr_t)win_DispatchMessageW:
           streq(func, "PostQuitMessage")?(uint64_t)(uintptr_t)win_PostQuitMessage:
           streq(func, "BeginPaint")?(uint64_t)(uintptr_t)win_BeginPaint:
           streq(func, "EndPaint")?(uint64_t)(uintptr_t)win_EndPaint:
           streq(func, "GetDC")?(uint64_t)(uintptr_t)win_GetDC:
           streq(func, "ReleaseDC")?(uint64_t)(uintptr_t)win_ReleaseDC:
           streq(func, "InvalidateRect")?(uint64_t)(uintptr_t)win_InvalidateRect:
           streq(func, "GetStockObject")?(uint64_t)(uintptr_t)win_GetStockObject:
           streq(func, "TextOutA")?(uint64_t)(uintptr_t)win_TextOutA:
           streq(func, "TextOutW")?(uint64_t)(uintptr_t)win_TextOutW:
           streq(func, "Rectangle")?(uint64_t)(uintptr_t)win_Rectangle:
           streq(func, "FillRect")?(uint64_t)(uintptr_t)win_FillRect:
           streq(func, "SetTextColor")?(uint64_t)(uintptr_t)win_SetTextColor:
           streq(func, "SetBkMode")?(uint64_t)(uintptr_t)win_SetBkMode:
           streq(func, "CreateSolidBrush")?(uint64_t)(uintptr_t)win_CreateSolidBrush:
           streq(func, "CreatePen")?(uint64_t)(uintptr_t)win_CreatePen:
           streq(func, "SelectObject")?(uint64_t)(uintptr_t)win_SelectObject:
           streq(func, "DeleteObject")?(uint64_t)(uintptr_t)win_DeleteObject:
           streq(func, "MoveToEx")?(uint64_t)(uintptr_t)win_MoveToEx:
           streq(func, "LineTo")?(uint64_t)(uintptr_t)win_LineTo:
           streq(func, "Ellipse")?(uint64_t)(uintptr_t)win_Ellipse:
           streq(func, "SetPixel")?(uint64_t)(uintptr_t)win_SetPixel:
           streq(func, "RoundRect")?(uint64_t)(uintptr_t)win_RoundRect:
           streq(func, "SetDIBitsToDevice")?(uint64_t)(uintptr_t)win_SetDIBitsToDevice:
           streq(func, "StretchDIBits")?(uint64_t)(uintptr_t)win_StretchDIBits:
           streq(func, "LoadCursorA")||streq(func,"LoadCursorW")?(uint64_t)(uintptr_t)win_LoadDummy:
           streq(func, "LoadIconA")||streq(func,"LoadIconW")?(uint64_t)(uintptr_t)win_LoadDummy:
           streq(func, "MessageBoxA")?(uint64_t)(uintptr_t)win_MessageBoxA:
           streq(func, "MessageBoxW")?(uint64_t)(uintptr_t)win_MessageBoxW:
           streq(func, "GetStdHandle")  ? (uint64_t)(uintptr_t)win_GetStdHandle :
           streq(func, "WriteFile")     ? (uint64_t)(uintptr_t)win_WriteFile :
           streq(func, "CreateFileA")   ? (uint64_t)(uintptr_t)win_CreateFileA :
           streq(func, "CreateFileW")   ? (uint64_t)(uintptr_t)win_CreateFileW :
           streq(func, "ReadFile")      ? (uint64_t)(uintptr_t)win_ReadFile :
           streq(func, "GetFileSize")   ? (uint64_t)(uintptr_t)win_GetFileSize :
           streq(func, "CloseHandle")   ? (uint64_t)(uintptr_t)win_CloseHandle :
           streq(func, "WriteConsoleA") ? (uint64_t)(uintptr_t)win_WriteConsoleA :
           streq(func, "ExitProcess")   ? (uint64_t)(uintptr_t)win_ExitProcess :
           streq(func, "GetLastError")  ? (uint64_t)(uintptr_t)win_GetLastError :
           streq(func, "SetLastError")  ? (uint64_t)(uintptr_t)win_SetLastError :
           streq(func, "GetProcessHeap")? (uint64_t)(uintptr_t)win_GetProcessHeap :
           streq(func, "HeapAlloc")     ? (uint64_t)(uintptr_t)win_HeapAlloc :
           streq(func, "HeapFree")      ? (uint64_t)(uintptr_t)win_HeapFree :
           streq(func, "lstrlenA")      ? (uint64_t)(uintptr_t)win_lstrlenA :
           streq(func, "lstrlenW")      ? (uint64_t)(uintptr_t)win_lstrlenW :
           streq(func, "HeapReAlloc")   ? (uint64_t)(uintptr_t)win_HeapReAlloc :
           streq(func, "ProcessPrng")   ? (uint64_t)(uintptr_t)win_ProcessPrng :
           streq(func, "InitOnceBeginInitialize")?(uint64_t)(uintptr_t)win_InitOnceBeginInitialize :
           streq(func, "InitOnceComplete")?(uint64_t)(uintptr_t)win_InitOnceComplete :
           streq(func, "GetSystemTimeAdjustment")?(uint64_t)(uintptr_t)win_GetSystemTimeAdjustment :
           streq(func, "CreateMutexA")||streq(func,"CreateMutexW")||streq(func,"CreateWaitableTimerExW")||streq(func,"CreateWaitableTimerW")?(uint64_t)(uintptr_t)k_handle3 :
           streq(func, "lstrcpyA")      ? (uint64_t)(uintptr_t)win_strcpy :
           streq(func, "lstrcatA")      ? (uint64_t)(uintptr_t)win_strcat :
           streq(func, "GetCommandLineA")? (uint64_t)(uintptr_t)win_GetCommandLineA :
           streq(func, "GetCommandLineW")? (uint64_t)(uintptr_t)win_GetCommandLineW :
           streq(func, "GetEnvironmentVariableA")? (uint64_t)(uintptr_t)win_GetEnvironmentVariableA :
           streq(func, "GetEnvironmentVariableW")? (uint64_t)(uintptr_t)win_GetEnvironmentVariableW :
           streq(func, "WriteConsoleW")? (uint64_t)(uintptr_t)win_WriteConsoleW :
           streq(func, "MultiByteToWideChar")? (uint64_t)(uintptr_t)win_MultiByteToWideChar :
           streq(func, "WideCharToMultiByte")? (uint64_t)(uintptr_t)win_WideCharToMultiByte :
           streq(func, "GetModuleHandleA")? (uint64_t)(uintptr_t)win_GetModuleHandleA :
           streq(func, "Sleep")         ? (uint64_t)(uintptr_t)win_Sleep :
           streq(func, "GetTickCount")  ? (uint64_t)(uintptr_t)win_GetTickCount :
           streq(func, "printf")        ? (uint64_t)(uintptr_t)win_printf :
           streq(func, "sprintf")       ? (uint64_t)(uintptr_t)win_sprintf :
           streq(func, "snprintf")      ? (uint64_t)(uintptr_t)win_snprintf :
           streq(func, "_snprintf")     ? (uint64_t)(uintptr_t)win_snprintf :
           streq(func, "puts")          ? (uint64_t)(uintptr_t)win_puts :
           streq(func, "putchar")       ? (uint64_t)(uintptr_t)win_putchar :
           streq(func, "malloc")||streq(func,"_o_malloc")||streq(func,"_o__malloc_base")||streq(func,"_malloc_base")||streq(func,"??2@YAPEAX_K@Z")||streq(func,"??_U@YAPEAX_K@Z")||streq(func,"??2@YAPAX_K@Z")||streq(func,"??_U@YAPAX_K@Z")        ? (uint64_t)(uintptr_t)win_malloc :
           streq(func, "calloc")||streq(func,"_o_calloc")||streq(func,"_o__calloc_base")||streq(func,"_calloc_base")        ? (uint64_t)(uintptr_t)win_calloc :
           streq(func, "realloc")||streq(func,"_o_realloc")||streq(func,"_o__realloc_base")||streq(func,"_realloc_base")||streq(func,"_o__recalloc_base")||streq(func,"_recalloc_base")||streq(func,"_o__recalloc")       ? (uint64_t)(uintptr_t)win_realloc :
           streq(func,"_aligned_malloc")||streq(func,"_o__aligned_malloc")||streq(func,"_aligned_offset_malloc")        ? (uint64_t)(uintptr_t)win_aligned_malloc :
           streq(func,"_aligned_free")||streq(func,"_o__aligned_free")        ? (uint64_t)(uintptr_t)win_aligned_free :
           streq(func,"_aligned_realloc")||streq(func,"_o__aligned_realloc")        ? (uint64_t)(uintptr_t)win_aligned_realloc :
           streq(func, "free")||streq(func,"_o_free")||streq(func,"_o__free_base")||streq(func,"_free_base")||streq(func,"??3@YAXPEAX@Z")||streq(func,"??_V@YAXPEAX@Z")||streq(func,"??3@YAXPEAX_K@Z")||streq(func,"??_V@YAXPEAX_K@Z")||streq(func,"??3@YAXPAX@Z")||streq(func,"??_V@YAXPAX@Z")          ? (uint64_t)(uintptr_t)win_free :
           streq(func,"_set_new_handler")||streq(func,"_o__set_new_handler")||streq(func,"?_set_new_handler@@YAP6AH_K@ZP6AH0@Z@Z")||streq(func,"set_new_handler")||streq(func,"_query_new_handler")||streq(func,"_o__query_new_handler") ? (uint64_t)(uintptr_t)win_setnewhandler :
           streq(func,"_set_new_mode")||streq(func,"_o__set_new_mode")||streq(func,"_query_new_mode")||streq(func,"_o__query_new_mode") ? (uint64_t)(uintptr_t)win_setnewhandler :
           streq(func, "memcpy")        ? (uint64_t)(uintptr_t)win_memcpy :
           streq(func, "memmove")       ? (uint64_t)(uintptr_t)win_memmove :
           streq(func, "memset")        ? (uint64_t)(uintptr_t)win_memset :
           streq(func, "strlen")        ? (uint64_t)(uintptr_t)win_strlen :
           streq(func, "strcmp")        ? (uint64_t)(uintptr_t)win_strcmp :
           streq(func, "strncmp")       ? (uint64_t)(uintptr_t)win_strncmp :
           streq(func, "strcpy")        ? (uint64_t)(uintptr_t)win_strcpy :
           streq(func, "strncpy")       ? (uint64_t)(uintptr_t)win_strncpy :
           streq(func, "strcat")        ? (uint64_t)(uintptr_t)win_strcat :
           streq(func, "strchr")        ? (uint64_t)(uintptr_t)win_strchr :
           streq(func, "atoi")          ? (uint64_t)(uintptr_t)win_atoi :
           streq(func, "atol")          ? (uint64_t)(uintptr_t)win_atol :
           streq(func, "strstr")        ? (uint64_t)(uintptr_t)win_strstr :
           streq(func, "strrchr")       ? (uint64_t)(uintptr_t)win_strrchr :
           streq(func, "memchr")        ? (uint64_t)(uintptr_t)win_memchr :
           streq(func, "memcmp")        ? (uint64_t)(uintptr_t)win_memcmp :
           streq(func, "strncat")       ? (uint64_t)(uintptr_t)win_strncat :
           streq(func, "tolower")       ? (uint64_t)(uintptr_t)win_tolower :
           streq(func, "toupper")       ? (uint64_t)(uintptr_t)win_toupper :
           streq(func, "vsnprintf")     ? (uint64_t)(uintptr_t)win_vsnprintf :
           streq(func, "_vsnprintf")    ? (uint64_t)(uintptr_t)win_vsnprintf :
           streq(func, "__acrt_iob_func")? (uint64_t)(uintptr_t)win_acrt_iob :
           streq(func, "fwrite")        ? (uint64_t)(uintptr_t)win_fwrite :
           streq(func, "fputs")         ? (uint64_t)(uintptr_t)win_fputs :
           streq(func, "fputc")         ? (uint64_t)(uintptr_t)win_fputc :
           streq(func, "fprintf")       ? (uint64_t)(uintptr_t)win_fprintf :
           streq(func, "fopen")         ? (uint64_t)(uintptr_t)win_fopen :
           streq(func, "fclose")        ? (uint64_t)(uintptr_t)win_fclose :
           streq(func, "fread")         ? (uint64_t)(uintptr_t)win_fread :
           streq(func, "VirtualAlloc")  ? (uint64_t)(uintptr_t)win_VirtualAlloc :
           streq(func, "VirtualFree")   ? (uint64_t)(uintptr_t)win_VirtualFree :
           streq(func, "GetCurrentProcess")? (uint64_t)(uintptr_t)win_GetCurrentProcess :
           streq(func, "GetCurrentThread")? (uint64_t)(uintptr_t)win_GetCurrentThread :
           streq(func, "GetCurrentProcessId")? (uint64_t)(uintptr_t)win_GetCurrentProcessId :
           streq(func, "GetCurrentThreadId")? (uint64_t)(uintptr_t)win_GetCurrentThreadId :
           streq(func, "GetTickCount64")? (uint64_t)(uintptr_t)win_GetTickCount64 :
           streq(func, "QueryPerformanceCounter")? (uint64_t)(uintptr_t)win_QueryPerformanceCounter :
           streq(func, "QueryPerformanceFrequency")? (uint64_t)(uintptr_t)win_QueryPerformanceFrequency :
           streq(func, "GetSystemTimeAsFileTime")? (uint64_t)(uintptr_t)win_GetSystemTimeAsFileTime :
           streq(func, "GetModuleFileNameA")? (uint64_t)(uintptr_t)win_GetModuleFileNameA :
                                          (uint64_t)(uintptr_t)win_unimpl;
}
