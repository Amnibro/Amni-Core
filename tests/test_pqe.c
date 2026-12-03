#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void amni_pqe_init(void);
extern int32_t amni_pqe_is_strict(void);
extern void amni_pqe_kdf(uint64_t ikm, uint32_t ilen, uint64_t label, uint32_t llen, uint64_t out, uint32_t olen);
extern int32_t amni_mlkem768_keygen(uint64_t seed64, uint64_t ek_out, uint64_t dk_out);
extern int32_t amni_mlkem768_encaps(uint64_t ek, uint64_t rand32, uint64_t ct_out, uint64_t ss_out);
extern int32_t amni_mlkem768_decaps(uint64_t dk, uint64_t ct, uint64_t ss_out);
extern int32_t amni_pqe_hybrid_kex(uint64_t seed_a, uint64_t seed_b, uint64_t ss_out);
extern void amni_pqe_sig_keygen(uint64_t seed32, uint64_t pk_out);
extern void amni_pqe_sig_sign(uint64_t seed32, uint64_t msg, uint32_t mlen, uint64_t sig_out);
extern int32_t amni_pqe_sig_verify(uint64_t pk32, uint64_t msg, uint32_t mlen, uint64_t sig);
extern void amni_pqe_aead_seal(uint64_t key, uint64_t nonce, uint64_t aad, uint32_t alen, uint64_t pt, uint32_t plen, uint64_t ct, uint64_t tag);
extern int32_t amni_pqe_aead_open(uint64_t key, uint64_t nonce, uint64_t aad, uint32_t alen, uint64_t ct, uint32_t clen, uint64_t tag, uint64_t pt);
extern void amni_pqe_stats(uint64_t mlkem, uint64_t hybrid, uint64_t seals, uint64_t opens, uint64_t sigs);
extern int32_t amni_pqe_status(uint64_t out, int32_t cap);
extern int32_t amni_pqe_selftest(uint64_t out, int32_t cap);

static int g_pass = 0, g_fail = 0;
#define CHECK(cond, msg) do { if (cond) g_pass++; else { fprintf(stderr, "FAIL: %s\n", msg); g_fail++; } } while (0)

static int has_sub(const char *h, const char *n) {
    for (; *h; h++) {
        const char *a = h, *b = n;
        while (*a && *b && *a == *b) { a++; b++; }
        if (!*b) return 1;
    }
    return 0;
}

int main(void) {
    amni_pqe_init();
    CHECK(amni_pqe_is_strict() == 1, "PQE-Strict mode enabled by default");

    uint8_t seed64[64], rand32[32];
    for (int i = 0; i < 64; i++) seed64[i] = (uint8_t)(0x17 + i * 7);
    for (int i = 0; i < 32; i++) rand32[i] = (uint8_t)(0xA3 + i * 11);

    uint8_t ek[1184], dk[2400], ct[1088], ss1[32], ss2[32], ss_bad[32];
    memset(ek, 0, sizeof(ek));
    memset(dk, 0, sizeof(dk));
    CHECK(amni_mlkem768_keygen((uint64_t)(uintptr_t)seed64, (uint64_t)(uintptr_t)ek, (uint64_t)(uintptr_t)dk) == 0, "ML-KEM-768 keygen (1184B ek / 2400B dk)");
    CHECK(amni_mlkem768_encaps((uint64_t)(uintptr_t)ek, (uint64_t)(uintptr_t)rand32, (uint64_t)(uintptr_t)ct, (uint64_t)(uintptr_t)ss1) == 0, "ML-KEM-768 encaps (1088B ct / 32B ss)");
    CHECK(amni_mlkem768_decaps((uint64_t)(uintptr_t)dk, (uint64_t)(uintptr_t)ct, (uint64_t)(uintptr_t)ss2) == 0, "ML-KEM-768 decaps");
    CHECK(memcmp(ss1, ss2, 32) == 0, "ML-KEM-768 shared secrets match bit-for-bit");

    uint8_t ct_tampered[1088];
    memcpy(ct_tampered, ct, sizeof(ct));
    ct_tampered[17] ^= 0x01;
    CHECK(amni_mlkem768_decaps((uint64_t)(uintptr_t)dk, (uint64_t)(uintptr_t)ct_tampered, (uint64_t)(uintptr_t)ss_bad) == 0 && memcmp(ss1, ss_bad, 32) != 0, "ML-KEM-768 FO CCA2 implicit rejection on 1-bit ciphertext tamper");

    uint8_t sa[32], sb[32], hyb1[32], hyb2[32];
    for (int i = 0; i < 32; i++) { sa[i] = (uint8_t)(0x21 + i); sb[i] = (uint8_t)(0x89 + i * 3); }
    CHECK(amni_pqe_hybrid_kex((uint64_t)(uintptr_t)sa, (uint64_t)(uintptr_t)sb, (uint64_t)(uintptr_t)hyb1) == 0, "Hybrid X25519+ML-KEM-768 KEX");
    CHECK(amni_pqe_hybrid_kex((uint64_t)(uintptr_t)sa, (uint64_t)(uintptr_t)sb, (uint64_t)(uintptr_t)hyb2) == 0 && memcmp(hyb1, hyb2, 32) == 0, "Hybrid X25519+ML-KEM-768 deterministic agreement");

    uint8_t pk[32], sig[1072];
    const char *msg = "Amni-Core UEFI Quantum-Safe Kernel Image v0.17";
    amni_pqe_sig_keygen((uint64_t)(uintptr_t)sa, (uint64_t)(uintptr_t)pk);
    amni_pqe_sig_sign((uint64_t)(uintptr_t)sa, (uint64_t)(uintptr_t)msg, (uint32_t)strlen(msg), (uint64_t)(uintptr_t)sig);
    CHECK(amni_pqe_sig_verify((uint64_t)(uintptr_t)pk, (uint64_t)(uintptr_t)msg, (uint32_t)strlen(msg), (uint64_t)(uintptr_t)sig) == 1, "WOTS+-SHAKE256 post-quantum sign + verify");
    const char *bad_msg = "Amni-Core UEFI Quantum-Safe Kernel Image v0.18";
    CHECK(amni_pqe_sig_verify((uint64_t)(uintptr_t)pk, (uint64_t)(uintptr_t)bad_msg, (uint32_t)strlen(bad_msg), (uint64_t)(uintptr_t)sig) == 0, "WOTS+-SHAKE256 rejects modified message");
    sig[42] ^= 0x80;
    CHECK(amni_pqe_sig_verify((uint64_t)(uintptr_t)pk, (uint64_t)(uintptr_t)msg, (uint32_t)strlen(msg), (uint64_t)(uintptr_t)sig) == 0, "WOTS+-SHAKE256 rejects modified signature");

    uint8_t nonce[12] = { 1,2,3,4,5,6,7,8,9,10,11,12 };
    uint8_t pt[600], enc[600], dec[600], tag[16];
    for (int i = 0; i < 600; i++) pt[i] = (uint8_t)((i * 37 + 13) & 0xFF);
    amni_pqe_aead_seal((uint64_t)(uintptr_t)hyb1, (uint64_t)(uintptr_t)nonce, (uint64_t)(uintptr_t)"AMNI-AAD", 8, (uint64_t)(uintptr_t)pt, 600, (uint64_t)(uintptr_t)enc, (uint64_t)(uintptr_t)tag);
    CHECK(memcmp(pt, enc, 600) != 0, "Reffelt-256 + SHAKE-256 PQE-AEAD encrypts multi-block payload");
    CHECK(amni_pqe_aead_open((uint64_t)(uintptr_t)hyb1, (uint64_t)(uintptr_t)nonce, (uint64_t)(uintptr_t)"AMNI-AAD", 8, (uint64_t)(uintptr_t)enc, 600, (uint64_t)(uintptr_t)tag, (uint64_t)(uintptr_t)dec) == 1 && memcmp(pt, dec, 600) == 0, "Reffelt-256 + SHAKE-256 PQE-AEAD decrypts bit-for-bit");
    CHECK(amni_pqe_aead_open((uint64_t)(uintptr_t)hyb1, (uint64_t)(uintptr_t)nonce, (uint64_t)(uintptr_t)"BAD-AAD!", 8, (uint64_t)(uintptr_t)enc, 600, (uint64_t)(uintptr_t)tag, (uint64_t)(uintptr_t)dec) == 0, "PQE-AEAD rejects tampered AAD");
    enc[311] ^= 0x04;
    CHECK(amni_pqe_aead_open((uint64_t)(uintptr_t)hyb1, (uint64_t)(uintptr_t)nonce, (uint64_t)(uintptr_t)"AMNI-AAD", 8, (uint64_t)(uintptr_t)enc, 600, (uint64_t)(uintptr_t)tag, (uint64_t)(uintptr_t)dec) == 0, "PQE-AEAD rejects tampered ciphertext");

    char audit[256] = {0}, st[256] = {0};
    CHECK(amni_pqe_selftest((uint64_t)(uintptr_t)audit, sizeof(audit)) == 1 && has_sub(audit, "PQE AUDIT PASS"), "OS-wide amni_pqe_selftest PASS");
    amni_pqe_status((uint64_t)(uintptr_t)st, sizeof(st));
    CHECK(has_sub(st, "ML-KEM-768") && has_sub(st, "Reffelt-256"), "amni_pqe_status reports ML-KEM-768 + Reffelt-256");

    uint64_t mk = 0, hy = 0, sl = 0, op = 0, sg = 0;
    amni_pqe_stats((uint64_t)(uintptr_t)&mk, (uint64_t)(uintptr_t)&hy, (uint64_t)(uintptr_t)&sl, (uint64_t)(uintptr_t)&op, (uint64_t)(uintptr_t)&sg);
    CHECK(mk >= 9 && hy >= 3 && sl >= 2 && op >= 2 && sg >= 4, "PQE telemetry counters tracked");

    printf("test_pqe: %d passed, %d failed (mlkem=%llu hyb=%llu aead=%llu sig=%llu)\n",
           g_pass, g_fail, (unsigned long long)mk, (unsigned long long)hy,
           (unsigned long long)(sl + op), (unsigned long long)sg);
    return g_fail ? 1 : 0;
}
