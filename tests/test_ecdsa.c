#include <stdio.h>
#include "amni_core/ec_p256.h"
static int fails = 0;
static int hx(char c) { return c <= '9' ? c - '0' : (c | 32) - 'a' + 10; }
static void unhex(const char* s, unsigned char* o) { int n = 0; while (s[0] && s[1]) { o[n++] = (unsigned char)((hx(s[0]) << 4) | hx(s[1])); s += 2; } }
static void ck(int cond, const char* m) { if (!cond) { printf("  FAIL: %s\n", m); fails++; } }
int main(void) {
    unsigned char qx[32], qy[32], z[32], r[32], s[32];
    unhex("fc7864d9ea823ca237780fab3dee51fc287a2a83a1f1590db0f3fc4bcbdf083b", qx);
    unhex("18d352f6ca39fbffb24eb691a9747f4339aa5243c82d534a03133f0d3162d61c", qy);
    unhex("48677016b2e589543e2330e84c1109dc860179a1aae6eadd4c6f637c11d26352", z);
    unhex("86c3d4cbf30508db059e30bd67d2c5bdef7e823b1087693b6dabe8bb98ff561d", r);
    unhex("39a69f8205dd5e8b082e24e95e12385c011ff229728c80e4cebe5b9ec2dd71bd", s);
    ck(amni_ecdsa_p256_verify(qx, qy, z, r, s) == 1, "ECDSA-P256-SHA256 verify (real openssl sig)");
    z[0] ^= 0x01;
    ck(amni_ecdsa_p256_verify(qx, qy, z, r, s) == 0, "tampered hash rejected");
    z[0] ^= 0x01;
    s[31] ^= 0x01;
    ck(amni_ecdsa_p256_verify(qx, qy, z, r, s) == 0, "tampered s rejected");
    s[31] ^= 0x01;
    qx[0] ^= 0x01;
    ck(amni_ecdsa_p256_verify(qx, qy, z, r, s) == 0, "wrong pubkey rejected");
    if (fails == 0) printf("test_ecdsa: ALL PASS (NIST P-256 field+point math + ECDSA verify, real vector)\n");
    else printf("test_ecdsa: %d FAILED\n", fails);
    return fails ? 1 : 0;
}
