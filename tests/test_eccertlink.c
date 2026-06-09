#include <stdio.h>
#include "amni_core/x509.h"
#include "amni_core/ec_p256.h"
#include "amni_core/crypto.h"
static int fails = 0;
static int hx(char c) { return c <= '9' ? c - '0' : (c | 32) - 'a' + 10; }
static int unhex(const char* s, unsigned char* o) { int n = 0; while (s[0] && s[1]) { o[n++] = (unsigned char)((hx(s[0]) << 4) | hx(s[1])); s += 2; } return n; }
static void ck(int cond, const char* m) { if (!cond) { printf("  FAIL: %s\n", m); fails++; } }
static const char* LEAF = "308201763082011ca00302010202147ff0d0167ea1a888c7b70745bc43ad400fb6bda5300a06082a8648ce3d04030230173115301306035504030c0c416d6e6920454320526f6f74301e170d3236303630393038313834385a170d3236303732393038313834385a301b3119301706035504030c1065636c6561662e616d6e692e746573743059301306072a8648ce3d020106082a8648ce3d03010703420004d54336f1af8722c5f5368315271fc01e8f6662ae67d15c54f108904bb1aa3e7fa8792fba5495100a7d53b3edf43cc085263086f702bd551a8643f3916089199ea3423040301d0603551d0e041604140119cb33b234d4473b817e556bcdb37f95f37548301f0603551d230418301680142f0aa5f95784f3ee781c520a9fa6813ef8c9aec1300a06082a8648ce3d0403020348003045022100d96c96ddce442c669ed94fa5ff07391167dc362f235573fd42a460ee673a96aa02202fe2c1859ad2cd1a5af27f396d6584ef97c8c898c320fe616e4fbe238dfc1324";
static const char* CA = "3082018230820129a00302010202144e74609d4cb0f5fda0aeafbe894a318105971b09300a06082a8648ce3d04030230173115301306035504030c0c416d6e6920454320526f6f74301e170d3236303630393038313834385a170d3236303931373038313834385a30173115301306035504030c0c416d6e6920454320526f6f743059301306072a8648ce3d020106082a8648ce3d030107034200046fff4997536d5de908d10cde95269c98dfa37dcdfe2dfa8ab9e30de5e29ef70cd6a3c8b055b8166e07d24fae0d14806568a85d3de0638b30ffebbd74462600fca3533051301d0603551d0e041604142f0aa5f95784f3ee781c520a9fa6813ef8c9aec1301f0603551d230418301680142f0aa5f95784f3ee781c520a9fa6813ef8c9aec1300f0603551d130101ff040530030101ff300a06082a8648ce3d040302034700304402207e564687d7bf0de0410dd4765610c218c10fa8c865dfee71d00cf18d827b2180022068a25e636c44bd479a8fd2db4c1bb90e64e804c1a498e4fad7e3742ef447f32d";
int main(void) {
    static unsigned char leaf[2048], ca[2048];
    int leafn = unhex(LEAF, leaf), can = unhex(CA, ca);
    const unsigned char *tbs, *sigseq;
    unsigned int tbsl, sigl;
    unsigned char qx[48], qy[48], r[48], s[48], hash[32];
    int cl = 0;
    ck(amni_x509_tbs(leaf, leafn, &tbs, &tbsl) == 1, "extract EC leaf TBS");
    ck(amni_x509_signature(leaf, leafn, &sigseq, &sigl) == 1, "extract EC leaf signature SEQUENCE");
    ck(amni_x509_ec_pubkey(ca, can, qx, qy, &cl) == 1 && cl == 32, "extract CA EC pubkey (Qx,Qy) P-256");
    ck(amni_x509_ecdsa_sig(sigseq, sigl, r, s, cl) == 1, "parse ECDSA (r,s)");
    amni_sha256(tbs, tbsl, hash);
    ck(amni_ecdsa_p256_verify(qx, qy, hash, r, s) == 1, "EC leaf signature verifies against CA EC pubkey (real chain link)");
    leaf[tbsl / 2] ^= 0x01;
    amni_x509_tbs(leaf, leafn, &tbs, &tbsl);
    amni_sha256(tbs, tbsl, hash);
    ck(amni_ecdsa_p256_verify(qx, qy, hash, r, s) == 0, "tampered TBS breaks the EC link");
    if (fails == 0) printf("test_eccertlink: ALL PASS (real ECDSA-P256 cert chain-link: leaf signed-by CA)\n");
    else printf("test_eccertlink: %d FAILED\n", fails);
    return fails ? 1 : 0;
}
