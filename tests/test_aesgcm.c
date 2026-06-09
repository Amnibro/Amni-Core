#include <stdio.h>
#include "amni_core/aesgcm.h"
static int fails = 0;
static int hx(char c) { return c <= '9' ? c - '0' : (c | 32) - 'a' + 10; }
static int unhex(const char* s, uint8_t* o) { int n = 0; while (s[0] && s[1]) { o[n++] = (uint8_t)((hx(s[0]) << 4) | hx(s[1])); s += 2; } return n; }
static void ck(int cond, const char* m) { if (!cond) { printf("  FAIL: %s\n", m); fails++; } }
static int eq(const uint8_t* a, const uint8_t* b, int n) { for (int i = 0; i < n; i++) if (a[i] != b[i]) return 0; return 1; }
int main(void) {
    uint8_t k[64], pt[128], ct[128], ec[128], tag[16], et[16], iv[16], aad[64], dec[128];
    int pn, cn, an;
    unhex("000102030405060708090a0b0c0d0e0f", k);
    unhex("00112233445566778899aabbccddeeff", pt);
    unhex("69c4e0d86a7b0430d8cdb78070b4c55a", ec);
    amni_aes128_block(k, pt, ct);
    ck(eq(ct, ec, 16), "FIPS-197 AES-128 block KAT");
    unhex("00000000000000000000000000000000", k);
    unhex("000000000000000000000000", iv);
    unhex("00000000000000000000000000000000", pt);
    unhex("0388dace60b6a392f328c2b971b2fe78", ec);
    unhex("ab6e47d42cec13bdf53a67b21257bddf", et);
    amni_aes128_gcm_encrypt(k, iv, 0, 0, pt, 16, ct, tag);
    ck(eq(ct, ec, 16), "GCM TC2 ciphertext");
    ck(eq(tag, et, 16), "GCM TC2 tag");
    ck(amni_aes128_gcm_decrypt(k, iv, 0, 0, ct, 16, tag, dec) == 1 && eq(dec, pt, 16), "GCM TC2 decrypt+auth");
    unhex("feffe9928665731c6d6a8f9467308308", k);
    unhex("cafebabefacedbaddecaf888", iv);
    pn = unhex("d9313225f88406e5a55909c5aff5269a86a7a9531534f7da2e4c303d8a318a721c3c0c95956809532fcf0e2449a6b525b16aedf5aa0de657ba637b391aafd255", pt);
    cn = unhex("42831ec2217774244b7221b784d0d49ce3aa212f2c02a4e035c17e2329aca12e21d514b25466931c7d8f6a5aac84aa051ba30b396a0aac973d58e091473f5985", ec);
    unhex("4d5c2af327cd64a62cf35abd2ba6fab4", et);
    amni_aes128_gcm_encrypt(k, iv, 0, 0, pt, (uint32_t)pn, ct, tag);
    ck(eq(ct, ec, cn), "GCM TC3 ciphertext (64B)");
    ck(eq(tag, et, 16), "GCM TC3 tag");
    unhex("feffe9928665731c6d6a8f9467308308", k);
    unhex("cafebabefacedbaddecaf888", iv);
    pn = unhex("d9313225f88406e5a55909c5aff5269a86a7a9531534f7da2e4c303d8a318a721c3c0c95956809532fcf0e2449a6b525b16aedf5aa0de657ba637b39", pt);
    an = unhex("feedfacedeadbeeffeedfacedeadbeefabaddad2", aad);
    cn = unhex("42831ec2217774244b7221b784d0d49ce3aa212f2c02a4e035c17e2329aca12e21d514b25466931c7d8f6a5aac84aa051ba30b396a0aac973d58e091", ec);
    unhex("5bc94fbc3221a5db94fae95ae7121a47", et);
    amni_aes128_gcm_encrypt(k, iv, aad, (uint32_t)an, pt, (uint32_t)pn, ct, tag);
    ck(eq(ct, ec, cn), "GCM TC4 ciphertext (60B)");
    ck(eq(tag, et, 16), "GCM TC4 tag (with AAD)");
    ck(amni_aes128_gcm_decrypt(k, iv, aad, (uint32_t)an, ct, (uint32_t)pn, tag, dec) == 1 && eq(dec, pt, pn), "GCM TC4 decrypt+auth");
    ct[0] ^= 0x01;
    ck(amni_aes128_gcm_decrypt(k, iv, aad, (uint32_t)an, ct, (uint32_t)pn, tag, dec) == 0, "GCM tamper rejected");
    if (fails == 0) printf("test_aesgcm: ALL PASS (FIPS-197 AES-128 + GCM TC2/TC3/TC4 + auth)\n");
    else printf("test_aesgcm: %d FAILED\n", fails);
    return fails ? 1 : 0;
}
