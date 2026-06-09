#include <stdio.h>
#include "amni_core/rsa.h"
static int fails = 0;
static int hx(char c) { return c <= '9' ? c - '0' : (c | 32) - 'a' + 10; }
static int unhex(const char* s, unsigned char* o) { int n = 0; while (s[0] && s[1]) { o[n++] = (unsigned char)((hx(s[0]) << 4) | hx(s[1])); s += 2; } return n; }
static void ck(int cond, const char* m) { if (!cond) { printf("  FAIL: %s\n", m); fails++; } }
static const char* NHEX = "fd2374673b3cd5d486e6901d3cd9d32aa3a367bca9242732f1575281b5452181ff801d9abe7540039fd42243f5ca8c9f0a5e47d4697c62ae3fc314689f7272f4a87c39f7488f1f8a5b28f0314552c2d0badf8b1082eaa6fa594361cd0621ba72050a001c55d84aff1a8669838be212fba5350ab3114f677d5919907d43b6fd76100850861e6e48829067ba936857652e972a9078f7692fed6773758bae726e2370180570a128e2e34c8ce5eaf1fc337f59d9ee841e6326af3afdef83cac1d8da3751ede46e264ddbc2ed355d7d86a41572100f7d5d9d9214fea5f6e38e0ea337fa7ada5cf8741a65b8117ea1d4a1cccfc5e9fa9aca8c761d07c8c2968a0e1d97";
static const char* SHEX = "23d5858880caa7f2a33ab1c013349955057ed32789b6ab05bba04fa862c4a6b24e0aff958a8ed3c6b5a61796578c197da635ceeb3dcfe33901ad26702d60b00a53d51f36a7795037a0f974e0d6346cf7c975c9fcc2e717df1f2bd8030290b457cabc24e53384dec4f9146c26e7687866afe1a20d945918dd22d69e19e401441f88b54db6c1029e24b2ce8be6402460567163e0099ea1ba930ddd683f05cad4b6ef534beba69abe6dfd96ce22dc2f8cecdc8bae54da0f304625b166df15221451ff6c613849e36128a50633042fc1539335923032239a0ec919893c38429a6a1ee7b45a9a582212e69c2772ed52690102381dd8b8f47ee8f59bbf14508c5f89c0";
static const char* HHEX = "685af929d3fef15c62d405853908dab5b583932c9cc1270316b54fb3680e3152";
int main(void) {
    unsigned char n[300], s[300], h[32];
    int nl = unhex(NHEX, n);
    int sl = unhex(SHEX, s);
    unhex(HHEX, h);
    unsigned char e[3] = { 0x01, 0x00, 0x01 };
    ck(amni_rsa_pkcs1_sha256_verify(n, nl, e, 3, s, sl, h) == 1, "RSA-2048 PKCS1-SHA256 verify (real openssl sig)");
    h[0] ^= 0x01;
    ck(amni_rsa_pkcs1_sha256_verify(n, nl, e, 3, s, sl, h) == 0, "tampered hash rejected");
    h[0] ^= 0x01;
    s[10] ^= 0x01;
    ck(amni_rsa_pkcs1_sha256_verify(n, nl, e, 3, s, sl, h) == 0, "tampered signature rejected");
    if (fails == 0) printf("test_rsa: ALL PASS (bignum modexp + RSA-PKCS1-SHA256 verify, real vector)\n");
    else printf("test_rsa: %d FAILED\n", fails);
    return fails ? 1 : 0;
}
