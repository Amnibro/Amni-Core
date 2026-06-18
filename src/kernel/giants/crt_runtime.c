/*
 * crt_runtime.c -- Amni-Core PE-loader import thunks for the
 * api-ms-win-crt-{runtime,time,environment,filesystem} surface.
 *
 * These are REAL thunks bound by the PE loader's import resolver and called
 * directly by loaded Windows binaries (Steam, Chromium, Servo/Amni-Browse).
 * The kernel is built -target x86_64-unknown-windows, so every plain C
 * function here already uses the Windows x64 ABI -- a loaded PE calls the
 * returned pointer with zero shim. Signatures match the real CRT exactly.
 *
 * Functions implemented (resolver: crt_runtime_resolve):
 *   getenv          -- REAL: looks up the Amni-Core process environment table.
 *   time            -- REAL: wall-clock seconds since the Unix epoch, read from
 *                      the CMOS RTC at first use, advanced by a TSC counter.
 *   _time64         -- REAL: 64-bit time_t variant of time (same source).
 *   clock           -- PARTIAL: returns CLOCKS_PER_SEC-scaled ticks since the
 *                      first clock() call (elapsed wall time, not isolated CPU
 *                      time -- there is no per-process CPU accounting in this
 *                      layer). Monotonic and non-decreasing, which is what
 *                      almost all callers actually need.
 *   localtime       -- REAL: converts a 32-bit time_t to a struct tm in UTC.
 *                      PARTIAL: no timezone database, so tm_isdst is always 0
 *                      and the result is UTC, not local. Returns a pointer to a
 *                      static tm (matches CRT's single-buffer contract).
 *   _time64/localtime share the same calendar conversion.
 *   remove          -- REAL when a host delete/filewrite hook is wired (it
 *                      truncates the file to zero length via the filewrite
 *                      capability); honest -1 (failure) otherwise. PARTIAL:
 *                      Amni-Core's VVFAT staging has no true unlink yet, so a
 *                      removed file becomes empty rather than absent unless a
 *                      real fileremove hook is set.
 *   _errno          -- REAL: returns the address of the errno cell.
 *   _set_errno      -- REAL: stores into the errno cell, returns 0.
 *   _beginthreadex  -- PARTIAL/HONEST-FAIL: there is no preemptive scheduler in
 *                      this exec layer, and running the routine synchronously
 *                      would deadlock servers that join their own worker. It
 *                      sets errno=EAGAIN and returns 0 (the documented CRT
 *                      failure value) so callers take their single-threaded
 *                      fallback instead of corrupting state.
 *   _endthreadex    -- REAL within the model: a worker that was never spawned
 *                      simply returns; provided so any direct caller links.
 *   abort           -- ROUTED: performs a clean process exit (code 3, the C
 *                      abort() convention) via the settable exit hook; never
 *                      returns.
 *   terminate       -- ROUTED: clean process exit (code 3); never returns.
 *   _purecall       -- ROUTED: a pure-virtual call is a hard bug; clean exit
 *                      (code 3); never returns.
 *
 * Honest/partial list: clock (elapsed not CPU time), localtime (UTC, no DST/TZ),
 * remove (truncate-not-unlink unless a fileremove hook is set), _beginthreadex
 * (returns 0 = no threads in this layer). Everything else is a real
 * implementation.
 */
#include <stdint.h>
#include <stddef.h>

typedef long crt_time32_t;
typedef long long crt_time64_t;
typedef long crt_clock_t;
struct crt_tm { int tm_sec, tm_min, tm_hour, tm_mday, tm_mon, tm_year, tm_wday, tm_yday, tm_isdst; };

#define CRT_CLOCKS_PER_SEC 1000
#define CRT_EAGAIN 11
#define CRT_ENOENT 2

static int crt_name_eq(const char* a, const char* b) {
    int i = 0;
    for (; a[i] && b[i]; i++) if (a[i] != b[i]) return 0;
    return a[i] == b[i];
}

/* ---- process exit routing (shared, settable by the loader) ---- */
static void (*g_crt_exit)(int) = 0;
void amni_crt_runtime_set_exit(void (*fn)(int)) { g_crt_exit = fn; }
static void crt_clean_exit(int code) { if (g_crt_exit) g_crt_exit(code); for (;;) __asm__ volatile("hlt"); }

/* ---- host filesystem delete/truncate hook (settable by the loader) ---- */
static int (*g_crt_filewrite)(const char*, const void*, uint64_t) = 0;
static int (*g_crt_fileremove)(const char*) = 0;
void amni_crt_runtime_set_filewrite(int (*fn)(const char*, const void*, uint64_t)) { g_crt_filewrite = fn; }
void amni_crt_runtime_set_fileremove(int (*fn)(const char*)) { g_crt_fileremove = fn; }

/* ---- errno ---- */
static int g_crt_errno = 0;
static int* crt__errno(void) { return &g_crt_errno; }
static int crt__set_errno(int v) { g_crt_errno = v; return 0; }

/* ---- environment ---- */
typedef struct { const char* k; const char* v; } crt_envpair_t;
static const crt_envpair_t g_crt_env[] = {
    { "OS", "Amni-Core" }, { "COMPUTERNAME", "amni-core" },
    { "PROCESSOR_ARCHITECTURE", "AMD64" }, { "NUMBER_OF_PROCESSORS", "1" },
    { "PATH", "\\EFI\\amni\\programs" }, { "TEMP", "\\temp" }, { "TMP", "\\temp" },
    { "AMNI_BASE", "17" }, { "PROMPT", "root@amni-core" }
};
#define CRT_NENV (sizeof(g_crt_env) / sizeof(g_crt_env[0]))
static char* crt_getenv(const char* name) {
    if (name) for (unsigned e = 0; e < CRT_NENV; e++) if (crt_name_eq(name, g_crt_env[e].k)) return (char*)g_crt_env[e].v;
    return 0;
}

/* ---- TSC-calibrated wall clock seeded from the CMOS RTC ---- */
static uint8_t crt_cmos(uint8_t reg) {
    __asm__ volatile("outb %0,$0x70" :: "a"(reg) : "memory");
    uint8_t v; __asm__ volatile("inb $0x71,%0" : "=a"(v));
    return v;
}
static void crt_io_outb(uint16_t p, uint8_t v) { __asm__ volatile("outb %0,%1" :: "a"(v), "Nd"(p)); }
static uint8_t crt_io_inb(uint16_t p) { uint8_t v; __asm__ volatile("inb %1,%0" : "=a"(v) : "Nd"(p)); return v; }
static uint64_t crt_rtc_epoch(void) {
    int g = 0; while ((crt_cmos(0x0A) & 0x80) && g++ < 1000000) {}
    uint8_t s = crt_cmos(0), mi = crt_cmos(2), h = crt_cmos(4), d = crt_cmos(7), mo = crt_cmos(8), y = crt_cmos(9), st = crt_cmos(0x0B);
    if (!(st & 4)) { s = (uint8_t)((s & 0x0F) + (s >> 4) * 10); mi = (uint8_t)((mi & 0x0F) + (mi >> 4) * 10); h = (uint8_t)((h & 0x0F) + (h >> 4) * 10); d = (uint8_t)((d & 0x0F) + (d >> 4) * 10); mo = (uint8_t)((mo & 0x0F) + (mo >> 4) * 10); y = (uint8_t)((y & 0x0F) + (y >> 4) * 10); }
    int year = 2000 + y;
    if (mo < 1 || mo > 12 || d < 1 || d > 31 || year < 2024 || year > 2099) return 0;
    static const uint64_t md[] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };
    uint64_t days = 0;
    for (int yy = 1970; yy < year; yy++) days += (((yy % 4 == 0 && yy % 100 != 0) || yy % 400 == 0) ? 366 : 365);
    days += md[mo - 1];
    if (mo > 2 && ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0)) days++;
    days += d - 1;
    return days * 86400ull + (uint64_t)h * 3600ull + (uint64_t)mi * 60ull + (uint64_t)s;
}
static uint64_t g_crt_epoch0 = 0, g_crt_tsc0 = 0, g_crt_tschz = 0;
static uint64_t crt_calibrate_tschz(void) {
    uint8_t p = crt_io_inb(0x61);
    crt_io_outb(0x61, (uint8_t)((p & 0xFCu) | 0x01u));
    crt_io_outb(0x43, 0xB0);
    uint16_t cnt = 0xFFFF;
    crt_io_outb(0x42, (uint8_t)(cnt & 0xFF));
    crt_io_outb(0x42, (uint8_t)(cnt >> 8));
    uint64_t t0 = __builtin_ia32_rdtsc();
    int g = 0; while (!(crt_io_inb(0x61) & 0x20u) && g++ < 100000000) {}
    uint64_t dc = __builtin_ia32_rdtsc() - t0;
    crt_io_outb(0x61, (uint8_t)(p & 0xFCu));
    uint64_t hz = (dc * 1193182ull) / cnt;
    return (hz > 100000000ull && hz < 10000000000ull) ? hz : 2500000000ull;
}
static void crt_clock_init(void) {
    if (g_crt_tschz) return;
    g_crt_tschz = crt_calibrate_tschz();
    g_crt_tsc0 = __builtin_ia32_rdtsc();
    uint64_t e = crt_rtc_epoch();
    g_crt_epoch0 = e ? e : 1749470000ull;
}
static uint64_t crt_mono_ns(void) {
    crt_clock_init();
    uint64_t d = __builtin_ia32_rdtsc() - g_crt_tsc0, hz = g_crt_tschz;
    return (d / hz) * 1000000000ull + ((d % hz) * 1000000000ull) / hz;
}
static uint64_t crt_now_epoch(void) { crt_clock_init(); return g_crt_epoch0 + crt_mono_ns() / 1000000000ull; }

static crt_time64_t crt_time64(crt_time64_t* t) {
    crt_time64_t v = (crt_time64_t)crt_now_epoch();
    if (t) *t = v;
    return v;
}
static crt_time32_t crt_time32(crt_time32_t* t) {
    crt_time32_t v = (crt_time32_t)crt_now_epoch();
    if (t) *t = v;
    return v;
}
static uint64_t g_crt_clock0 = 0;
static crt_clock_t crt_clock(void) {
    crt_clock_init();
    uint64_t ns = crt_mono_ns();
    if (!g_crt_clock0) g_crt_clock0 = ns ? ns : 1;
    uint64_t elapsed = (ns >= g_crt_clock0) ? (ns - g_crt_clock0) : 0;
    return (crt_clock_t)((elapsed / 1000000000ull) * CRT_CLOCKS_PER_SEC + ((elapsed % 1000000000ull) * CRT_CLOCKS_PER_SEC) / 1000000000ull);
}

/* ---- calendar conversion: time_t (UTC) -> struct tm ---- */
static struct crt_tm g_crt_tm;
static int crt_is_leap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }
static struct crt_tm* crt_gmtime_into(crt_time64_t secs, struct crt_tm* out) {
    if (secs < 0) secs = 0;
    uint64_t s = (uint64_t)secs;
    uint64_t days = s / 86400ull;
    uint64_t rem = s % 86400ull;
    out->tm_hour = (int)(rem / 3600ull);
    out->tm_min = (int)((rem % 3600ull) / 60ull);
    out->tm_sec = (int)(rem % 60ull);
    out->tm_wday = (int)((days + 4ull) % 7ull);
    int year = 1970;
    for (;;) {
        uint64_t dy = crt_is_leap(year) ? 366ull : 365ull;
        if (days < dy) break;
        days -= dy; year++;
    }
    out->tm_year = year - 1900;
    out->tm_yday = (int)days;
    static const int mdN[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    int mon = 0;
    for (;;) {
        int dm = mdN[mon] + ((mon == 1 && crt_is_leap(year)) ? 1 : 0);
        if ((int)days < dm) break;
        days -= (uint64_t)dm; mon++;
    }
    out->tm_mon = mon;
    out->tm_mday = (int)days + 1;
    out->tm_isdst = 0;
    return out;
}
static struct crt_tm* crt_localtime32(const crt_time32_t* t) { return t ? crt_gmtime_into((crt_time64_t)*t, &g_crt_tm) : 0; }
static struct crt_tm* crt_localtime64(const crt_time64_t* t) { return t ? crt_gmtime_into(*t, &g_crt_tm) : 0; }

/* ---- threads (no scheduler in this layer; honest failure) ---- */
static uintptr_t crt_beginthreadex(void* sec, unsigned stack, unsigned (*start)(void*), void* arg, unsigned flags, unsigned* tid) {
    (void)sec; (void)stack; (void)start; (void)arg; (void)flags;
    if (tid) *tid = 0;
    g_crt_errno = CRT_EAGAIN;
    return 0;
}
static void crt_endthreadex(unsigned code) { (void)code; }

/* ---- filesystem ---- */
static int crt_remove(const char* path) {
    if (!path || !path[0]) { g_crt_errno = CRT_ENOENT; return -1; }
    if (g_crt_fileremove) return g_crt_fileremove(path) ? 0 : (g_crt_errno = CRT_ENOENT, -1);
    if (g_crt_filewrite) { g_crt_filewrite(path, "", 0); return 0; }
    g_crt_errno = CRT_ENOENT;
    return -1;
}

/* ---- abort / terminate / purecall ---- */
static void crt_abort(void) { crt_clean_exit(3); }
static void crt_terminate(void) { crt_clean_exit(3); }
static void crt_purecall(void) { crt_clean_exit(3); }

uint64_t crt_runtime_resolve(const char* func) {
    return crt_name_eq(func, "getenv") ? (uint64_t)(uintptr_t)&crt_getenv :
           crt_name_eq(func, "time") ? (uint64_t)(uintptr_t)&crt_time32 :
           crt_name_eq(func, "_time32") ? (uint64_t)(uintptr_t)&crt_time32 :
           crt_name_eq(func, "_time64") ? (uint64_t)(uintptr_t)&crt_time64 :
           crt_name_eq(func, "clock") ? (uint64_t)(uintptr_t)&crt_clock :
           crt_name_eq(func, "localtime") ? (uint64_t)(uintptr_t)&crt_localtime32 :
           crt_name_eq(func, "_localtime32") ? (uint64_t)(uintptr_t)&crt_localtime32 :
           crt_name_eq(func, "_localtime64") ? (uint64_t)(uintptr_t)&crt_localtime64 :
           crt_name_eq(func, "remove") ? (uint64_t)(uintptr_t)&crt_remove :
           crt_name_eq(func, "_errno") ? (uint64_t)(uintptr_t)&crt__errno :
           crt_name_eq(func, "_set_errno") ? (uint64_t)(uintptr_t)&crt__set_errno :
           crt_name_eq(func, "_beginthreadex") ? (uint64_t)(uintptr_t)&crt_beginthreadex :
           crt_name_eq(func, "_endthreadex") ? (uint64_t)(uintptr_t)&crt_endthreadex :
           crt_name_eq(func, "abort") ? (uint64_t)(uintptr_t)&crt_abort :
           crt_name_eq(func, "terminate") ? (uint64_t)(uintptr_t)&crt_terminate :
           crt_name_eq(func, "_purecall") ? (uint64_t)(uintptr_t)&crt_purecall :
           0;
}
