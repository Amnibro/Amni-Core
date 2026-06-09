#include "amni_core/seg32.h"
uint64_t g_seg32_savedrsp;
uint8_t g_seg32_oldg[10], g_seg32_newg[10];
void seg32_make_desc(uint8_t* d, uint32_t base, uint32_t limit, uint8_t access, uint8_t flags) {
    d[0] = (uint8_t)(limit & 0xFF);
    d[1] = (uint8_t)((limit >> 8) & 0xFF);
    d[2] = (uint8_t)(base & 0xFF);
    d[3] = (uint8_t)((base >> 8) & 0xFF);
    d[4] = (uint8_t)((base >> 16) & 0xFF);
    d[5] = access;
    d[6] = (uint8_t)((flags & 0xF0) | ((limit >> 16) & 0x0F));
    d[7] = (uint8_t)((base >> 24) & 0xFF);
}
int seg32_encode_stub(uint8_t* b, uint32_t sentinel, uint32_t backptr_abs) {
    b[0] = 0xB8; b[1] = (uint8_t)sentinel; b[2] = (uint8_t)(sentinel >> 8); b[3] = (uint8_t)(sentinel >> 16); b[4] = (uint8_t)(sentinel >> 24);
    b[5] = 0x89; b[6] = 0x07;
    b[7] = 0xFF; b[8] = 0x2D; b[9] = (uint8_t)backptr_abs; b[10] = (uint8_t)(backptr_abs >> 8); b[11] = (uint8_t)(backptr_abs >> 16); b[12] = (uint8_t)(backptr_abs >> 24);
    return 13;
}
uint64_t seg32_read_cs(void) { uint64_t v = 0; __asm__ volatile("mov %%cs,%0" : "=r"(v)); return v; }
void seg32_read_gdtr(uint16_t* limit, uint64_t* base) {
    uint8_t g[10];
    __asm__ volatile("sgdt %0" : "=m"(g));
    *limit = (uint16_t)(g[0] | (g[1] << 8));
    uint64_t b = 0; for (int i = 0; i < 8; i++) b |= (uint64_t)g[2 + i] << (i * 8);
    *base = b;
}
#define T_STKTOP 0x400u
#define T_CALLER 0x400u
#define T_TRAMP 0x460u
#define T_LAND 0x480u
#define T_CALLERFAR 0x500u
#define T_BACKPTR 0x508u
#define T_DISPFAR 0x510u
#define T_RETFAR 0x518u
#define T_ESPSAVE 0x520u
#define T_RESULT 0x528u
static uint32_t tramp_handler(uint32_t a, uint32_t b) { return (a << 8) | b; }
static void wr32(uint8_t* p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }
static void wr64(uint8_t* p, uint64_t v) { for (int i = 0; i < 8; i++) p[i] = (uint8_t)(v >> (i * 8)); }
void seg32_emit_tramp(uint8_t* page, uint32_t base32, uint16_t sel32c, uint16_t cs64) {
    uint32_t caller_abs = base32 + T_CALLER, tramp_abs = base32 + T_TRAMP, land_abs = base32 + T_LAND;
    uint32_t result_abs = base32 + T_RESULT, backptr_abs = base32 + T_BACKPTR, dispfar_abs = base32 + T_DISPFAR, retfar_abs = base32 + T_RETFAR, espsave_abs = base32 + T_ESPSAVE;
    uint32_t o = T_CALLER;
    page[o++] = 0xBC; wr32(page + o, base32 + T_STKTOP); o += 4;
    page[o++] = 0x6A; page[o++] = 0x07;
    page[o++] = 0x6A; page[o++] = 0x11;
    page[o++] = 0xE8; uint32_t after = base32 + o + 4; wr32(page + o, tramp_abs - after); o += 4;
    uint32_t caller_cont = base32 + o;
    page[o++] = 0xA3; wr32(page + o, result_abs); o += 4;
    page[o++] = 0xFF; page[o++] = 0x2D; wr32(page + o, backptr_abs); o += 4;
    o = T_TRAMP;
    page[o++] = 0xFF; page[o++] = 0x2D; wr32(page + o, dispfar_abs); o += 4;
    o = T_LAND;
    page[o++] = 0x89; page[o++] = 0xE4;
    page[o++] = 0x8B; page[o++] = 0x4C; page[o++] = 0x24; page[o++] = 0x04;
    page[o++] = 0x8B; page[o++] = 0x54; page[o++] = 0x24; page[o++] = 0x08;
    page[o++] = 0x48; page[o++] = 0xBF; wr64(page + o, (uint64_t)espsave_abs); o += 8;
    page[o++] = 0x48; page[o++] = 0x89; page[o++] = 0x27;
    page[o++] = 0x48; page[o++] = 0x83; page[o++] = 0xE4; page[o++] = 0xF0;
    page[o++] = 0x48; page[o++] = 0x83; page[o++] = 0xEC; page[o++] = 0x20;
    page[o++] = 0x48; page[o++] = 0xB8; wr64(page + o, (uint64_t)(uintptr_t)&tramp_handler); o += 8;
    page[o++] = 0xFF; page[o++] = 0xD0;
    page[o++] = 0x48; page[o++] = 0xBF; wr64(page + o, (uint64_t)espsave_abs); o += 8;
    page[o++] = 0x48; page[o++] = 0x8B; page[o++] = 0x27;
    page[o++] = 0x48; page[o++] = 0x83; page[o++] = 0xC4; page[o++] = 0x0C;
    page[o++] = 0xFF; page[o++] = 0x2C; page[o++] = 0x25; wr32(page + o, retfar_abs); o += 4;
    wr32(page + T_CALLERFAR, caller_abs); page[T_CALLERFAR + 4] = (uint8_t)sel32c; page[T_CALLERFAR + 5] = (uint8_t)(sel32c >> 8);
    page[T_BACKPTR + 4] = (uint8_t)cs64; page[T_BACKPTR + 5] = (uint8_t)(cs64 >> 8);
    wr32(page + T_DISPFAR, land_abs); page[T_DISPFAR + 4] = (uint8_t)cs64; page[T_DISPFAR + 5] = (uint8_t)(cs64 >> 8);
    wr32(page + T_RETFAR, caller_cont); page[T_RETFAR + 4] = (uint8_t)sel32c; page[T_RETFAR + 5] = (uint8_t)(sel32c >> 8);
    wr32(page + T_RESULT, 0);
}
int seg32_run_tramp_probe(uint8_t* page, uint32_t base32, uint16_t glim, uint64_t gbase, uint16_t cs64) {
    for (int i = 0; i < 4096; i++) page[i] = 0;
    uint32_t gdtsz = (uint32_t)glim + 1;
    for (uint32_t i = 0; i < gdtsz && i < 2048; i++) page[i] = ((uint8_t*)gbase)[i];
    seg32_make_desc(page + gdtsz, 0, 0xFFFFF, SEG32_ACCESS_CODE, SEG32_FLAGS_32);
    seg32_make_desc(page + gdtsz + 8, 0, 0xFFFFF, SEG32_ACCESS_DATA, SEG32_FLAGS_32);
    uint16_t sel32c = (uint16_t)gdtsz;
    uint16_t newlim = (uint16_t)(gdtsz + 16 - 1);
    seg32_emit_tramp(page, base32, sel32c, cs64);
    uint8_t oldg[10], newg[10];
    oldg[0] = (uint8_t)glim; oldg[1] = (uint8_t)(glim >> 8); for (int i = 0; i < 8; i++) oldg[2 + i] = (uint8_t)(gbase >> (i * 8));
    newg[0] = (uint8_t)newlim; newg[1] = (uint8_t)(newlim >> 8); for (int i = 0; i < 8; i++) newg[2 + i] = (uint8_t)(((uint64_t)base32) >> (i * 8));
    seg32_probe(page + T_RESULT, page + T_CALLERFAR, page + T_BACKPTR, oldg, newg);
    return (int)(page[T_RESULT] | (page[T_RESULT + 1] << 8) | (page[T_RESULT + 2] << 16) | (page[T_RESULT + 3] << 24));
}
int seg32_probe(uint8_t* sentbuf, const void* fwd6, uint8_t* backptr6, const void* oldgdtr10, const void* newgdtr10) {
    sentbuf[0] = 0; sentbuf[1] = 0; sentbuf[2] = 0; sentbuf[3] = 0;
    for (int i = 0; i < 10; i++) { g_seg32_oldg[i] = ((const uint8_t*)oldgdtr10)[i]; g_seg32_newg[i] = ((const uint8_t*)newgdtr10)[i]; }
    __asm__ volatile(
        "cli\n\t"
        "lgdt g_seg32_newg(%%rip)\n\t"
        "movq %%rsp, g_seg32_savedrsp(%%rip)\n\t"
        "leaq 1f(%%rip), %%rax\n\t"
        "movl %%eax, (%[bp])\n\t"
        "movq %[snt], %%rdi\n\t"
        "ljmp *%[fwd]\n\t"
        "1:\n\t"
        "movq g_seg32_savedrsp(%%rip), %%rsp\n\t"
        "lgdt g_seg32_oldg(%%rip)\n\t"
        "sti\n\t"
        :
        : [bp] "r"(backptr6), [snt] "r"(sentbuf), [fwd] "m"(*(const uint8_t(*)[6])fwd6)
        : "rax", "rbx", "rcx", "rdx", "rdi", "r8", "r9", "r10", "r11",
          "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "memory", "cc");
    return sentbuf[0] | (sentbuf[1] << 8) | (sentbuf[2] << 16) | (sentbuf[3] << 24);
}
