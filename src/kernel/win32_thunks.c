#include <stdint.h>
#include "amni_core/win32_thunks.h"
static uint64_t (*g_write)(int, const void*, uint64_t) = 0;
static void (*g_exit)(int) = 0;
static int (*g_filewrite)(const char*, const void*, uint64_t) = 0;
static int (*g_fileread)(const char*, void*, uint32_t) = 0;
static uint32_t g_last_error = 0;
void amni_win32_set_output(uint64_t (*w)(int, const void*, uint64_t)) { g_write = w; }
void amni_win32_set_exit(void (*e)(int)) { g_exit = e; }
void amni_win32_set_filewrite(int (*f)(const char*, const void*, uint64_t)) { g_filewrite = f; }
void amni_win32_set_fileread(int (*f)(const char*, void*, uint32_t)) { g_fileread = f; }
#define WINFILE_BASE 0x3000ull
#define NWF 8
typedef struct { int used, wmode; char name[96]; uint8_t buf[16384]; uint32_t len, pos; } winfile_t;
static winfile_t g_wf[NWF];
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
static void* win_GetStdHandle(uint32_t n) { return (void*)(uint64_t)(0x1000u | (n & 0xFFu)); }
static void* wf_open(const char* name, uint32_t access, uint32_t disp) {
    int slot = -1; for (int i = 0; i < NWF; i++) if (!g_wf[i].used) { slot = i; break; }
    if (slot < 0) return (void*)(uint64_t)0xFFFFFFFFFFFFFFFFull;
    winfile_t* f = &g_wf[slot];
    int k = 0; if (name) while (name[k] && k < 95) { f->name[k] = name[k]; k++; } f->name[k] = 0;
    f->len = 0; f->pos = 0; f->used = 1;
    int wantwrite = (access & 0x40000000u) || disp == 1u || disp == 2u;
    f->wmode = wantwrite ? 1 : 0;
    if (!wantwrite && g_fileread) { int n = g_fileread(f->name, f->buf, (uint32_t)sizeof(f->buf)); f->len = (n > 0) ? (uint32_t)n : 0; }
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
    if (f && f->wmode) { const uint8_t* b = (const uint8_t*)buf; for (uint32_t i = 0; i < len && f->len < sizeof(f->buf); i++) f->buf[f->len++] = b[i]; }
    else if (g_write && buf) g_write(1, buf, len);
    if (written) *written = len;
    return 1;
}
static int win_ReadFile(void* h, void* buf, uint32_t len, uint32_t* nread, void* ovl) {
    (void)ovl;
    winfile_t* f = wf_get(h);
    if (f && !f->wmode) {
        uint32_t avail = f->len - f->pos; uint32_t n = (len < avail) ? len : avail;
        for (uint32_t i = 0; i < n; i++) ((uint8_t*)buf)[i] = f->buf[f->pos + i];
        f->pos += n; if (nread) *nread = n; return 1;
    }
    if (nread) *nread = 0; return 1;
}
static uint32_t win_GetFileSize(void* h, uint32_t* hi) { if (hi) *hi = 0; winfile_t* f = wf_get(h); return f ? f->len : 0xFFFFFFFFu; }
static int win_CloseHandle(void* h) {
    winfile_t* f = wf_get(h);
    if (f) { if (f->wmode && g_filewrite) g_filewrite(f->name, f->buf, f->len); f->used = 0; }
    return 1;
}
static int win_WriteConsoleA(void* h, const void* buf, uint32_t len, uint32_t* written, void* rsv) {
    (void)h; (void)rsv;
    if (g_write && buf) g_write(1, buf, len);
    if (written) *written = len;
    return 1;
}
static void win_ExitProcess(uint32_t code) { if (g_exit) g_exit((int)code); for (;;) {} }
static uint32_t win_GetLastError(void) { return g_last_error; }
static void win_SetLastError(uint32_t e) { g_last_error = e; }
static uint8_t g_heap[1u << 20];
static uint64_t g_heap_off = 0;
static void* win_GetProcessHeap(void) { return (void*)g_heap; }
static void* win_HeapAlloc(void* heap, uint32_t flags, uint64_t size) {
    (void)heap;
    uint64_t a = (g_heap_off + 15u) & ~15ull;
    if (a + size > sizeof(g_heap)) return 0;
    g_heap_off = a + size;
    uint8_t* p = g_heap + a;
    if (flags & 0x8u) for (uint64_t i = 0; i < size; i++) p[i] = 0;
    return p;
}
static int win_HeapFree(void* heap, uint32_t flags, void* mem) { (void)heap; (void)flags; (void)mem; return 1; }
static uint32_t win_lstrlenA(const char* s) { uint32_t n = 0; if (s) while (s[n]) n++; return n; }
static char g_cmdline[256] = "amni.exe";
static uint16_t g_cmdlineW[256] = { 'a', 'm', 'n', 'i', '.', 'e', 'x', 'e', 0 };
void amni_win32_set_cmdline(const char* s) {
    int i = 0; if (s) while (s[i] && i < 255) { g_cmdline[i] = s[i]; g_cmdlineW[i] = (uint16_t)(unsigned char)s[i]; i++; }
    g_cmdline[i] = 0; g_cmdlineW[i] = 0;
}
static char* win_GetCommandLineA(void) { return g_cmdline; }
static uint16_t* win_GetCommandLineW(void) { return g_cmdlineW; }
typedef struct { const char* k; const char* v; } envpair_t;
static const envpair_t g_env[] = { { "OS", "Amni-Core" }, { "COMPUTERNAME", "amni-core" }, { "PROCESSOR_ARCHITECTURE", "AMD64" }, { "PATH", "\\EFI\\amni\\programs" }, { "AMNI_BASE", "17" }, { "PROMPT", "root@amni-core" } };
#define NENV (sizeof(g_env) / sizeof(g_env[0]))
static uint32_t win_GetEnvironmentVariableA(const char* name, char* buf, uint32_t size) {
    if (name) for (unsigned e = 0; e < NENV; e++) if (streq(name, g_env[e].k)) {
        const char* v = g_env[e].v; uint32_t L = 0; while (v[L]) L++;
        if (buf && size > L) { for (uint32_t j = 0; j <= L; j++) buf[j] = v[j]; return L; }
        return L + 1;
    }
    g_last_error = 203; return 0;
}
static uint32_t win_GetEnvironmentVariableW(const uint16_t* wname, uint16_t* wbuf, uint32_t size) {
    char nb[64]; int i = 0; if (wname) while (wname[i] && i < 63) { nb[i] = (char)(wname[i] & 0xFFu); i++; } nb[i] = 0;
    for (unsigned e = 0; e < NENV; e++) if (streq(nb, g_env[e].k)) {
        const char* v = g_env[e].v; uint32_t L = 0; while (v[L]) L++;
        if (wbuf && size > L) { for (uint32_t j = 0; j <= L; j++) wbuf[j] = (uint16_t)(unsigned char)v[j]; return L; }
        return L + 1;
    }
    g_last_error = 203; return 0;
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
static void* win_GetModuleHandleA(const char* n) { (void)n; return (void*)0x140000000ull; }
static void win_Sleep(uint32_t ms) { (void)ms; }
static uint32_t g_tick = 0;
static uint32_t win_GetTickCount(void) { return (g_tick += 16u); }
static uint8_t* heap_bump(uint64_t size, int zero) {
    uint64_t a = (g_heap_off + 15u) & ~15ull;
    if (a + size > sizeof(g_heap)) return 0;
    g_heap_off = a + size;
    uint8_t* p = g_heap + a;
    if (zero) for (uint64_t i = 0; i < size; i++) p[i] = 0;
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
static void* win_malloc(uint64_t size) { return heap_bump(size, 0); }
static void* win_calloc(uint64_t cnt, uint64_t size) { return heap_bump(cnt * size, 1); }
static void win_free(void* p) { (void)p; }
static void* win_memcpy(void* d, const void* s, uint64_t n) { uint8_t* a = (uint8_t*)d; const uint8_t* b = (const uint8_t*)s; for (uint64_t i = 0; i < n; i++) a[i] = b[i]; return d; }
static void* win_memmove(void* d, const void* s, uint64_t n) { uint8_t* a = (uint8_t*)d; const uint8_t* b = (const uint8_t*)s; if (a < b) for (uint64_t i = 0; i < n; i++) a[i] = b[i]; else for (uint64_t i = n; i; i--) a[i - 1] = b[i - 1]; return d; }
static void* win_memset(void* d, int c, uint64_t n) { uint8_t* a = (uint8_t*)d; for (uint64_t i = 0; i < n; i++) a[i] = (uint8_t)c; return d; }
static void* win_realloc(void* p, uint64_t size) { uint8_t* q = heap_bump(size, 0); if (p && q) for (uint64_t i = 0; i < size; i++) q[i] = ((uint8_t*)p)[i]; return q; }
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
static void* win_VirtualAlloc(void* addr, uint64_t size, uint32_t type, uint32_t protect) { (void)addr; (void)type; (void)protect; return heap_bump(size, 1); }
static int win_VirtualFree(void* p, uint64_t size, uint32_t type) { (void)p; (void)size; (void)type; return 1; }
static void* win_GetCurrentProcess(void) { return (void*)~0ull; }
static void* win_GetCurrentThread(void) { return (void*)(~0ull - 1); }
static uint32_t win_GetCurrentProcessId(void) { return 0x1717u; }
static uint32_t win_GetCurrentThreadId(void) { return 0x17u; }
static uint64_t win_GetTickCount64(void) { return (uint64_t)(g_tick += 16u); }
static int win_QueryPerformanceCounter(uint64_t* p) { static uint64_t c = 0; c += 1000; if (p) *p = c; return 1; }
static int win_QueryPerformanceFrequency(uint64_t* p) { if (p) *p = 1000000ull; return 1; }
static void win_GetSystemTimeAsFileTime(uint64_t* ft) { static uint64_t t = 0x01D0000000000000ull; t += 10000; if (ft) *ft = t; }
static uint32_t win_GetModuleFileNameA(void* h, char* buf, uint32_t sz) { (void)h; const char* p = g_cmdline; uint32_t i = 0; if (buf) for (; p[i] && i + 1 < sz; i++) buf[i] = p[i]; if (buf && sz) buf[i] = 0; return i; }
static uint64_t win_unimpl(void) { return 0; }
uint64_t amni_win32_resolve(const char* dll, const char* func) {
    (void)dll;
    return streq(func, "GetStdHandle")  ? (uint64_t)(uintptr_t)win_GetStdHandle :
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
           streq(func, "malloc")        ? (uint64_t)(uintptr_t)win_malloc :
           streq(func, "calloc")        ? (uint64_t)(uintptr_t)win_calloc :
           streq(func, "realloc")       ? (uint64_t)(uintptr_t)win_realloc :
           streq(func, "free")          ? (uint64_t)(uintptr_t)win_free :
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
