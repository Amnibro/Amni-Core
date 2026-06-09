#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "amni_core/seg32.h"
static int fails = 0;
static uint32_t rd(const uint8_t* p) { return p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24); }
static void chk(const char* nm, const uint8_t* got, const uint8_t* want, int n) {
    if (memcmp(got, want, n) != 0) {
        printf("FAIL %s\n  got: ", nm); for (int i = 0; i < n; i++) printf("%02X ", got[i]);
        printf("\n want: "); for (int i = 0; i < n; i++) printf("%02X ", want[i]); printf("\n"); fails++;
    } else printf("PASS %s\n", nm);
}
int main(void) {
    uint8_t d[8];
    seg32_make_desc(d, 0, 0xFFFFF, SEG32_ACCESS_CODE, SEG32_FLAGS_32);
    chk("flat 32-bit code descriptor", d, (const uint8_t[]){ 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x9A, 0xCF, 0x00 }, 8);
    seg32_make_desc(d, 0, 0xFFFFF, SEG32_ACCESS_DATA, SEG32_FLAGS_32);
    chk("flat 32-bit data descriptor", d, (const uint8_t[]){ 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x92, 0xCF, 0x00 }, 8);
    seg32_make_desc(d, 0x12345678, 0xABCDE, SEG32_ACCESS_CODE, SEG32_FLAGS_32);
    chk("based+limited descriptor", d, (const uint8_t[]){ 0xDE, 0xBC, 0x78, 0x56, 0x34, 0x9A, 0xCA, 0x12 }, 8);
    uint8_t b[16];
    int n = seg32_encode_stub(b, 0x17C0DE17, 0x12345678);
    if (n != 13) { printf("FAIL stub length %d != 13\n", n); fails++; } else printf("PASS stub length\n");
    chk("32-bit sentinel stub", b, (const uint8_t[]){ 0xB8, 0x17, 0xDE, 0xC0, 0x17, 0x89, 0x07, 0xFF, 0x2D, 0x78, 0x56, 0x34, 0x12 }, 13);
    static uint8_t page[4096];
    uint32_t base = 0x10000000;
    seg32_emit_tramp(page, base, 0x48, 0x38);
    #define CK(cond, nm) do { if (cond) printf("PASS %s\n", nm); else { printf("FAIL %s\n", nm); fails++; } } while (0)
    CK(page[0x400] == 0xBC && rd(page + 0x401) == base + 0x400, "caller mov esp,STACK_TOP");
    CK(page[0x405] == 0x6A && page[0x406] == 0x07 && page[0x407] == 0x6A && page[0x408] == 0x11, "caller push args 0x07,0x11");
    CK(page[0x409] == 0xE8 && rd(page + 0x40A) == 0x52, "caller call rel32 -> tramp (0x52)");
    CK(page[0x40E] == 0xA3 && rd(page + 0x40F) == base + 0x528, "caller mov [result],eax");
    CK(page[0x413] == 0xFF && page[0x414] == 0x2D && rd(page + 0x415) == base + 0x508, "caller jmp far [backptr]");
    CK(page[0x460] == 0xFF && page[0x461] == 0x2D && rd(page + 0x462) == base + 0x510, "tramp jmp far [dispfar]");
    CK(page[0x480] == 0x89 && page[0x481] == 0xE4, "land mov esp,esp (clean RSP high bits)");
    CK(page[0x482] == 0x8B && page[0x483] == 0x4C && page[0x484] == 0x24 && page[0x485] == 0x04, "land mov ecx,[rsp+4]");
    CK(page[0x486] == 0x8B && page[0x487] == 0x54 && page[0x488] == 0x24 && page[0x489] == 0x08, "land mov edx,[rsp+8]");
    CK(rd(page + 0x500) == base + 0x400 && page[0x504] == 0x48, "callerfar -> caller, sel 0x48");
    CK(page[0x508 + 4] == 0x38, "backptr selector = cs64 0x38");
    CK(rd(page + 0x510) == base + 0x480 && page[0x514] == 0x38, "dispfar -> land, sel cs64");
    CK(rd(page + 0x518) == base + 0x40E && page[0x51C] == 0x48, "retfar -> caller_cont, sel 0x48");
    printf(fails ? "\n%d FAILED\n" : "\nALL SEG32 TESTS PASS\n", fails);
    return fails ? 1 : 0;
}
