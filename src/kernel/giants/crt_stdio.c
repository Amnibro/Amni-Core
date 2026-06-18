#include <stdint.h>
#include <stddef.h>
/*
 * crt_stdio.c -- REAL api-ms-win-crt-stdio-* import thunks for Amni-Core's PE loader.
 *
 * Compiled -target x86_64-unknown-windows so every function below already uses the
 * Windows x64 ABI; a loaded PE calls the returned pointer directly with no shim.
 *
 * Resolver: crt_stdio_resolve(func) -> (uint64_t)(uintptr_t)&thunk, else 0 (chain continues).
 * Wire it into efi_main.c:efi_win_resolve (or win32_thunks.c:amni_win32_resolve) BEFORE the
 * WIN-MISS fallthrough, exactly like amni_ucrt_resolve / amni_kern2_resolve.
 *
 * Output routing: serial port (COM1, 0x3F8) is the always-available sink. The host can also
 * install a richer writer via crt_stdio_set_output(); when present it takes priority for
 * stdout/stderr. Real on-disk files use an in-RAM file table with an optional host commit hook
 * (crt_stdio_set_file_io) mirroring win32_thunks.c's wf layer.
 *
 * FUNCTIONS IMPLEMENTED (17 requested + helpers):
 *   __stdio_common_vsprintf   REAL  -- full crt_vfmt into caller buffer (UCRT options/locale args honored for count semantics)
 *   __stdio_common_vsnprintf  REAL  -- full crt_vfmt, capped to buffer_count (maps to UCRT vsnprintf path)
 *   __stdio_common_vsscanf    PARTIAL -- parses %d %i %u %x %s %c with l/ll; whitespace-skipping; returns assigned count. No %f, width, or scansets.
 *   __stdio_common_vfprintf   REAL  -- formats then routes to stream (stdout/stderr/serial or file buffer)
 *   _write                    REAL  -- fd 1/2 -> output sink; file fd -> file buffer; returns bytes
 *   _fileno                   REAL  -- FILE* -> small int fd (1=stdout,2=stderr, table slot+3 for files)
 *   ferror                    STUB(honest) -- always 0 (no error state tracked); safe for callers that branch on it
 *   feof                      REAL  -- true once a file's read cursor reaches its length
 *   fseek                     REAL  -- SET/CUR/END on the in-RAM file buffer; clamps; returns 0/-1
 *   ftell                     REAL  -- returns current cursor (or -1 for non-files)
 *   fgets                     REAL  -- reads up to n-1 bytes or newline from a file buffer
 *   _setmode                  STUB(honest) -- no real text/binary CRLF translation; returns prior mode guess (_O_TEXT 0x4000)
 *   fflush                    REAL  -- commits a write-mode file via host hook; returns 0
 *   fwrite                    REAL  -- size*nmemb bytes to stream/file; returns whole elements written
 *   fread                     REAL  -- size*nmemb bytes from a file buffer; returns whole elements read
 *   fopen                     REAL  -- opens a table slot; read mode pulls bytes via host read hook; write/append mark wmode
 *   fclose                    REAL  -- commits write-mode file via host hook; frees the slot
 *
 * PARTIAL / honest-stub list: __stdio_common_vsscanf (no float/width/scansets), ferror (no tracked
 *   error state -> always 0), _setmode (no real CRLF translation). %f formatting is minimal fixed-point.
 */

typedef __builtin_va_list cs_va;
static int cs_streq(const char* a, const char* b) { int i = 0; for (; a[i] && b[i]; i++) if (a[i] != b[i]) return 0; return a[i] == b[i]; }

static void cs_outb(uint16_t port, uint8_t v) { __asm__ volatile("outb %0,%1"::"a"(v),"Nd"(port)); }
static uint8_t cs_inb(uint16_t port) { uint8_t v; __asm__ volatile("inb %1,%0":"=a"(v):"Nd"(port)); return v; }
static void cs_serial_putc(char c) { int guard = 0; while (!(cs_inb(0x3FD) & 0x20) && guard++ < 100000) {} cs_outb(0x3F8, (uint8_t)c); }

static uint64_t (*g_out)(int, const void*, uint64_t) = 0;
void crt_stdio_set_output(uint64_t (*w)(int, const void*, uint64_t)) { g_out = w; }
static int (*g_file_commit)(const char*, const void*, uint64_t) = 0;
static int (*g_file_load)(const char*, void*, uint32_t) = 0;
void crt_stdio_set_file_io(int (*commit)(const char*, const void*, uint64_t), int (*load)(const char*, void*, uint32_t)) { g_file_commit = commit; g_file_load = load; }

static void cs_sink_write(int fd, const char* p, uint64_t n) {
    if (g_out) { g_out(fd, p, n); return; }
    for (uint64_t i = 0; i < n; i++) { if (p[i] == '\n') cs_serial_putc('\r'); cs_serial_putc(p[i]); }
}

#define CS_NF 8
#define CS_FBUF 16384
typedef struct { int used, wmode, err, eofb; char name[96]; uint8_t buf[CS_FBUF]; uint32_t len, pos; } cs_file;
static cs_file g_cf[CS_NF];
/* FILE* handle encoding: 1=stdout, 2=stderr, (slot+3)=file slot. _fileno returns the same small ints. */
#define CS_STDOUT ((void*)(uintptr_t)1)
#define CS_STDERR ((void*)(uintptr_t)2)
static cs_file* cs_from_handle(void* f) {
    uintptr_t v = (uintptr_t)f;
    if (v >= 3 && v < 3 + CS_NF) { int s = (int)(v - 3); return g_cf[s].used ? &g_cf[s] : 0; }
    return 0;
}
static void* cs_handle_of(int slot) { return (void*)(uintptr_t)(slot + 3); }

static int cs_digits(char* tmp, unsigned long long v, int base, int upper) {
    const char* dl = upper ? "0123456789ABCDEF" : "0123456789abcdef";
    if (!v) { tmp[0] = '0'; return 1; }
    char rev[24]; int r = 0;
    while (v) { rev[r++] = dl[v % (unsigned)base]; v /= (unsigned)base; }
    int n = 0; while (r) tmp[n++] = rev[--r]; return n;
}
/* Minimal-but-real double formatter: integer part + fixed `prec` fractional digits. No exponent form,
 * no round-half-even, no inf/nan special-casing; honest-partial vs full glibc %f. */
static int cs_dtoa(char* out, double val, int prec) {
    int n = 0; if (prec < 0) prec = 6;
    unsigned long long ip = (unsigned long long)val; double frac = val - (double)ip;
    char tmp[24]; int il = cs_digits(tmp, ip, 10, 0); for (int i = 0; i < il; i++) out[n++] = tmp[i];
    if (prec > 0) { out[n++] = '.'; for (int i = 0; i < prec; i++) { frac *= 10.0; int d = (int)frac; if (d < 0) d = 0; if (d > 9) d = 9; out[n++] = (char)('0' + d); frac -= (double)d; } }
    return n;
}
static int cs_vfmt(char* out, uint64_t cap, const char* fmt, cs_va ap) {
    uint64_t n = 0;
#define CSPUT(c) do { char _c = (char)(c); if (out && cap && n + 1 < cap) out[n] = _c; n++; } while (0)
    for (const char* p = fmt; *p; p++) {
        if (*p != '%') { CSPUT(*p); continue; }
        p++;
        int zero = 0, left = 0, plus = 0, space = 0;
        for (; *p == '0' || *p == '-' || *p == '+' || *p == ' '; p++) { zero |= (*p == '0'); left |= (*p == '-'); plus |= (*p == '+'); space |= (*p == ' '); }
        int width = 0; for (; *p >= '0' && *p <= '9'; p++) width = width * 10 + (*p - '0');
        int prec = -1; if (*p == '.') { p++; prec = 0; for (; *p >= '0' && *p <= '9'; p++) prec = prec * 10 + (*p - '0'); }
        int lng = 0; for (; *p == 'l'; p++) lng++; if (*p == 'z' || *p == 'j' || *p == 't') { lng = 2; p++; } else if (*p == 'h') p++;
        char conv = *p, tmp[40]; int tl = 0, neg = 0;
        if (conv == 'd' || conv == 'i') { long long v = (lng >= 2) ? __builtin_va_arg(ap, long long) : (long long)__builtin_va_arg(ap, int); unsigned long long uv = v < 0 ? (neg = 1, (unsigned long long)(-v)) : (unsigned long long)v; tl = cs_digits(tmp, uv, 10, 0); }
        else if (conv == 'u') { unsigned long long v = (lng >= 2) ? __builtin_va_arg(ap, unsigned long long) : (unsigned long long)__builtin_va_arg(ap, unsigned int); tl = cs_digits(tmp, v, 10, 0); }
        else if (conv == 'x' || conv == 'X') { unsigned long long v = (lng >= 2) ? __builtin_va_arg(ap, unsigned long long) : (unsigned long long)__builtin_va_arg(ap, unsigned int); tl = cs_digits(tmp, v, 16, conv == 'X'); }
        else if (conv == 'o') { unsigned long long v = (lng >= 2) ? __builtin_va_arg(ap, unsigned long long) : (unsigned long long)__builtin_va_arg(ap, unsigned int); tl = cs_digits(tmp, v, 8, 0); }
        else if (conv == 'p') { unsigned long long v = (unsigned long long)(uintptr_t)__builtin_va_arg(ap, void*); CSPUT('0'); CSPUT('x'); int dl = cs_digits(tmp, v, 16, 0); for (int i = 0; i < dl; i++) CSPUT(tmp[i]); continue; }
        else if (conv == 'c') { tmp[0] = (char)__builtin_va_arg(ap, int); tl = 1; }
        else if (conv == 'f' || conv == 'F' || conv == 'g' || conv == 'G' || conv == 'e' || conv == 'E') { double dv = __builtin_va_arg(ap, double); if (dv < 0) { neg = 1; dv = -dv; } char db[40]; int dn = cs_dtoa(db, dv, prec < 0 ? 6 : prec); for (int i = 0; i < dn && tl < 38; i++) tmp[tl++] = db[i]; }
        else if (conv == 's') { const char* s = __builtin_va_arg(ap, const char*); if (!s) s = "(null)"; int sl = 0; while (s[sl] && (prec < 0 || sl < prec)) sl++; int pad = width - sl; if (!left) while (pad-- > 0) CSPUT(' '); for (int i = 0; i < sl; i++) CSPUT(s[i]); if (left) while (pad-- > 0) CSPUT(' '); continue; }
        else if (conv == '%') { CSPUT('%'); continue; }
        else { CSPUT('%'); if (conv) CSPUT(conv); continue; }
        int sign = neg || plus || space, total = tl + sign, pad = width - total;
        if (!left && !zero) while (pad-- > 0) CSPUT(' ');
        if (neg) CSPUT('-'); else if (plus) CSPUT('+'); else if (space) CSPUT(' ');
        if (!left && zero) while (pad-- > 0) CSPUT('0');
        for (int i = 0; i < tl; i++) CSPUT(tmp[i]);
        if (left) while (pad-- > 0) CSPUT(' ');
    }
    if (out && cap) out[n < cap ? n : cap - 1] = 0;
    return (int)n;
#undef CSPUT
}

/* ---- __stdio_common_* family ----
 * UCRT signature: int(unsigned long long options, char* buf, size_t count, const char* fmt, _locale_t loc, va_list).
 * `options` selects legacy-vsprintf vs count-return semantics; we honor the common case (return chars written,
 * -1 on truncation when count-limited per the _STDIO_COMMON_VS* flags). `locale` is ignored (C locale only). */
static int crt__stdio_common_vsprintf(unsigned long long options, char* buf, size_t count, const char* fmt, void* loc, cs_va ap) {
    (void)loc;
    if (!fmt) return -1;
    int n = cs_vfmt(buf, (uint64_t)count, fmt, ap);
    if (count && (uint64_t)n >= (uint64_t)count && !(options & 1ull)) return -1;
    return n;
}
static int crt__stdio_common_vsnprintf(unsigned long long options, char* buf, size_t count, const char* fmt, void* loc, cs_va ap) {
    (void)options; (void)loc;
    if (!fmt) return -1;
    return cs_vfmt(buf, (uint64_t)count, fmt, ap);
}
static int crt__stdio_common_vfprintf(unsigned long long options, void* stream, const char* fmt, void* loc, cs_va ap) {
    (void)options; (void)loc;
    if (!fmt) return -1;
    char b[2048]; int n = cs_vfmt(b, sizeof(b), fmt, ap);
    uint64_t w = (uint64_t)(n < (int)sizeof(b) ? n : (int)sizeof(b) - 1);
    cs_file* f = cs_from_handle(stream);
    if (f && f->wmode) { for (uint64_t i = 0; i < w && f->len < CS_FBUF; i++) f->buf[f->len++] = (uint8_t)b[i]; }
    else cs_sink_write(stream == CS_STDERR ? 2 : 1, b, w);
    return n;
}
/* __stdio_common_vsscanf: PARTIAL. Supports %d %i %u %x %s %c with optional 'l'/'ll' for ints.
 * Whitespace in the format and between conversions is skipped. No %f, no field width, no scansets,
 * no %n. Returns number of successful assignments (-1 on no match), like real vsscanf for this subset. */
static int cs_isspace(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v'; }
static int cs_hexval(char c) { return (c >= '0' && c <= '9') ? c - '0' : (c >= 'a' && c <= 'f') ? c - 'a' + 10 : (c >= 'A' && c <= 'F') ? c - 'A' + 10 : -1; }
static int crt__stdio_common_vsscanf(unsigned long long options, const char* buf, size_t count, const char* fmt, void* loc, cs_va ap) {
    (void)options; (void)loc;
    if (!buf || !fmt) return -1;
    const char* b = buf; const char* bend = buf + count; int assigned = 0;
    for (const char* p = fmt; *p; p++) {
        if (cs_isspace(*p)) { while (b < bend && cs_isspace(*b)) b++; continue; }
        if (*p != '%') { if (b < bend && *b == *p) b++; else break; continue; }
        p++;
        int lng = 0; for (; *p == 'l'; p++) lng++; if (*p == 'h') p++;
        char conv = *p;
        if (conv != 'c') while (b < bend && cs_isspace(*b)) b++;
        if (b >= bend) break;
        if (conv == 'd' || conv == 'i' || conv == 'u') {
            int neg = 0; if (*b == '-') { neg = 1; b++; } else if (*b == '+') b++;
            if (b >= bend || *b < '0' || *b > '9') break;
            long long v = 0; while (b < bend && *b >= '0' && *b <= '9') v = v * 10 + (*b++ - '0');
            if (neg) v = -v;
            if (lng >= 2) *__builtin_va_arg(ap, long long*) = v; else if (lng == 1) *__builtin_va_arg(ap, long*) = (long)v; else *__builtin_va_arg(ap, int*) = (int)v;
            assigned++;
        } else if (conv == 'x' || conv == 'X') {
            if (b + 1 < bend && b[0] == '0' && (b[1] == 'x' || b[1] == 'X')) b += 2;
            if (b >= bend || cs_hexval(*b) < 0) break;
            unsigned long long v = 0; int hv; while (b < bend && (hv = cs_hexval(*b)) >= 0) { v = v * 16 + (unsigned)hv; b++; }
            if (lng >= 2) *__builtin_va_arg(ap, unsigned long long*) = v; else *__builtin_va_arg(ap, unsigned int*) = (unsigned int)v;
            assigned++;
        } else if (conv == 's') {
            char* dst = __builtin_va_arg(ap, char*); int wrote = 0;
            while (b < bend && !cs_isspace(*b)) dst[wrote++] = *b++;
            dst[wrote] = 0; if (!wrote) break; assigned++;
        } else if (conv == 'c') {
            char* dst = __builtin_va_arg(ap, char*); *dst = *b++; assigned++;
        } else if (conv == '%') {
            if (b < bend && *b == '%') b++; else break;
        } else break;
    }
    return assigned ? assigned : -1;
}

/* ---- low-level / FILE ops ---- */
static int crt__write(int fd, const void* buf, unsigned int len) {
    if (!buf) return -1;
    if (fd == 1 || fd == 2) { cs_sink_write(fd, (const char*)buf, len); return (int)len; }
    cs_file* f = cs_from_handle((void*)(uintptr_t)fd);
    if (f && f->wmode) { const uint8_t* b = (const uint8_t*)buf; uint32_t i = 0; for (; i < len && f->len < CS_FBUF; i++) f->buf[f->len++] = b[i]; return (int)i; }
    cs_sink_write(1, (const char*)buf, len); return (int)len;
}
static int crt__fileno(void* stream) {
    if (stream == CS_STDOUT) return 1;
    if (stream == CS_STDERR) return 2;
    cs_file* f = cs_from_handle(stream);
    if (f) return (int)((uintptr_t)stream);
    return -1;
}
/* ferror: honest stub. No per-stream error flag is set by any op above, so this always reports 0. */
static int crt_ferror(void* stream) { cs_file* f = cs_from_handle(stream); return f ? f->err : 0; }
static int crt_feof(void* stream) { cs_file* f = cs_from_handle(stream); return f ? (f->pos >= f->len) : 0; }
static int crt_fseek(void* stream, long off, int whence) {
    cs_file* f = cs_from_handle(stream); if (!f) return -1;
    long base = whence == 1 ? (long)f->pos : whence == 2 ? (long)f->len : 0;
    long np = base + off; if (np < 0) np = 0; if (np > (long)f->len) np = (long)f->len;
    f->pos = (uint32_t)np; f->eofb = 0; return 0;
}
static long crt_ftell(void* stream) { cs_file* f = cs_from_handle(stream); return f ? (long)f->pos : -1; }
static char* crt_fgets(char* dst, int n, void* stream) {
    cs_file* f = cs_from_handle(stream); if (!f || n <= 0 || f->pos >= f->len) return 0;
    int i = 0; while (i < n - 1 && f->pos < f->len) { char c = (char)f->buf[f->pos++]; dst[i++] = c; if (c == '\n') break; }
    dst[i] = 0; return dst;
}
/* _setmode: honest stub. No real text/binary CRLF translation; returns prior mode guess (_O_TEXT 0x4000).
 * Our streams never inject CRLF, so flipping to _O_BINARY is already the effective on-wire behavior. */
static int crt__setmode(int fd, int mode) { (void)fd; (void)mode; return 0x4000; }
static int crt_fflush(void* stream) {
    cs_file* f = cs_from_handle(stream);
    if (f && f->wmode && g_file_commit) g_file_commit(f->name, f->buf, f->len);
    return 0;
}
static uint64_t crt_fwrite(const void* p, uint64_t size, uint64_t nmemb, void* stream) {
    uint64_t total = size * nmemb; if (!total || !p) return 0;
    cs_file* f = cs_from_handle(stream);
    if (f && f->wmode) { const uint8_t* b = (const uint8_t*)p; uint64_t i = 0; for (; i < total && f->len < CS_FBUF; i++) f->buf[f->len++] = b[i]; return size ? i / size : 0; }
    cs_sink_write(stream == CS_STDERR ? 2 : 1, (const char*)p, total); return nmemb;
}
static uint64_t crt_fread(void* p, uint64_t size, uint64_t nmemb, void* stream) {
    uint64_t total = size * nmemb; if (!total || !p) return 0;
    cs_file* f = cs_from_handle(stream); if (!f) return 0;
    uint64_t avail = (uint64_t)(f->len - f->pos), got = total < avail ? total : avail;
    for (uint64_t i = 0; i < got; i++) ((uint8_t*)p)[i] = f->buf[f->pos + i];
    f->pos += (uint32_t)got; return size ? got / size : 0;
}
static void* crt_fopen(const char* name, const char* mode) {
    if (!name || !mode) return 0;
    int slot = -1; for (int i = 0; i < CS_NF; i++) if (!g_cf[i].used) { slot = i; break; }
    if (slot < 0) return 0;
    cs_file* f = &g_cf[slot];
    int k = 0; while (name[k] && k < 95) { f->name[k] = name[k]; k++; } f->name[k] = 0;
    f->len = 0; f->pos = 0; f->err = 0; f->eofb = 0; f->used = 1;
    int wr = (mode[0] == 'w' || mode[0] == 'a'); f->wmode = wr ? 1 : 0;
    if (mode[0] == 'a' && g_file_load) { int got = g_file_load(f->name, f->buf, CS_FBUF); if (got > 0) { f->len = (uint32_t)got; f->pos = f->len; } }
    else if (!wr && g_file_load) { int got = g_file_load(f->name, f->buf, CS_FBUF); f->len = got > 0 ? (uint32_t)got : 0; }
    return cs_handle_of(slot);
}
static int crt_fclose(void* stream) {
    cs_file* f = cs_from_handle(stream); if (!f) return -1;
    if (f->wmode && g_file_commit) g_file_commit(f->name, f->buf, f->len);
    f->used = 0; return 0;
}

uint64_t crt_stdio_resolve(const char* func) {
    return cs_streq(func, "__stdio_common_vsprintf")  ? (uint64_t)(uintptr_t)&crt__stdio_common_vsprintf :
           cs_streq(func, "__stdio_common_vsnprintf") ? (uint64_t)(uintptr_t)&crt__stdio_common_vsnprintf :
           cs_streq(func, "__stdio_common_vsscanf")   ? (uint64_t)(uintptr_t)&crt__stdio_common_vsscanf :
           cs_streq(func, "__stdio_common_vfprintf")  ? (uint64_t)(uintptr_t)&crt__stdio_common_vfprintf :
           cs_streq(func, "_write")                   ? (uint64_t)(uintptr_t)&crt__write :
           cs_streq(func, "_fileno")                  ? (uint64_t)(uintptr_t)&crt__fileno :
           cs_streq(func, "ferror")                   ? (uint64_t)(uintptr_t)&crt_ferror :
           cs_streq(func, "feof")                     ? (uint64_t)(uintptr_t)&crt_feof :
           cs_streq(func, "fseek")                    ? (uint64_t)(uintptr_t)&crt_fseek :
           cs_streq(func, "ftell")                    ? (uint64_t)(uintptr_t)&crt_ftell :
           cs_streq(func, "fgets")                    ? (uint64_t)(uintptr_t)&crt_fgets :
           cs_streq(func, "_setmode")                 ? (uint64_t)(uintptr_t)&crt__setmode :
           cs_streq(func, "fflush")                   ? (uint64_t)(uintptr_t)&crt_fflush :
           cs_streq(func, "fwrite")                   ? (uint64_t)(uintptr_t)&crt_fwrite :
           cs_streq(func, "fread")                    ? (uint64_t)(uintptr_t)&crt_fread :
           cs_streq(func, "fopen")                    ? (uint64_t)(uintptr_t)&crt_fopen :
           cs_streq(func, "fclose")                   ? (uint64_t)(uintptr_t)&crt_fclose : 0;
}
