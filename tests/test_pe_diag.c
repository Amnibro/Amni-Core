#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "amni_core/loader.h"
#include "amni_core/exec.h"
#include "amni_core/win32_thunks.h"
extern void* VirtualAlloc(void* a, unsigned long long s, unsigned long t, unsigned long p);
extern void* GetStdHandle(unsigned long);
extern int WriteFile(void*, const void*, unsigned long, unsigned long*, void*);
extern void ExitProcess(unsigned int);
extern void* SetUnhandledExceptionFilter(void*);
static uint64_t g_load_base = 0;
static char g_buf[4096]; static volatile uint64_t g_len = 0;
static uint64_t host_write(int fd, const void* b, uint64_t n) { (void)fd; const char* p = (const char*)b; for (uint64_t i = 0; i < n && g_len < sizeof(g_buf); i++) g_buf[g_len++] = p[i]; return n; }
static void* hostalloc(uint64_t n) { return VirtualAlloc(0, n, 0x1000 | 0x2000, 0x40); }
static void emit(const char* s, int n) { unsigned long w; WriteFile(GetStdHandle((unsigned long)-11), s, (unsigned long)n, &w, 0); }
static void hex64(uint64_t v, char* o) { const char* d = "0123456789abcdef"; for (int i = 0; i < 16; i++) o[15 - i] = d[(v >> (i * 4)) & 0xF]; }
static long exfilter(void* p) {
    uint64_t* pp = (uint64_t*)p;
    uint8_t* rec = (uint8_t*)pp[0];
    uint32_t code = *(uint32_t*)rec;
    uint64_t addr = *(uint64_t*)(rec + 16);
    char out[160]; int n = 0; char h[16];
    const char* a = "\nFAULT code=0x"; while (*a) out[n++] = *a++;
    hex64(code, h); for (int i = 8; i < 16; i++) out[n++] = h[i];
    const char* b = " addr=0x"; while (*b) out[n++] = *b++;
    hex64(addr, h); for (int i = 0; i < 16; i++) out[n++] = h[i];
    const char* c = " img_off=0x"; while (*c) out[n++] = *c++;
    hex64(addr - g_load_base, h); for (int i = 0; i < 16; i++) out[n++] = h[i];
    out[n++] = '\n';
    emit(out, n);
    ExitProcess(7);
    return 1;
}
int main(int argc, char** argv) {
    if (argc < 2) { printf("usage: %s <pe>\n", argv[0]); return 2; }
    SetUnhandledExceptionFilter((void*)exfilter);
    FILE* f = fopen(argv[1], "rb"); fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    uint8_t* d = (uint8_t*)malloc((size_t)sz); fread(d, 1, (size_t)sz, f); fclose(f);
    amni_loaded_image_t img;
    if (!amni_pe_load(d, (uint32_t)sz, hostalloc, &img)) { printf("load fail\n"); return 1; }
    g_load_base = img.load_base;
    amni_win32_set_output(host_write);
    amni_win32_set_exit(amni_exec_exit);
    amni_pe_resolve_imports(&img, d, (uint32_t)sz, amni_win32_resolve);
    { char m[64]; int n = 0; const char* s = "load_base=0x"; while (*s) m[n++] = *s++; char h[16]; hex64(img.load_base, h); for (int i = 0; i < 16; i++) m[n++] = h[i]; m[n++] = '\n'; emit(m, n); }
    int code = amni_exec_pe(&img, (amni_nt_ctx_t*)d);
    g_buf[g_len] = 0;
    printf("NO FAULT. output=[%s] exit=%d\n", g_buf, code);
    return 0;
}
