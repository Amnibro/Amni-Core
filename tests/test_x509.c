#include <stdio.h>
#include <string.h>
#include "amni_core/x509.h"
static int fails = 0;
static void ck(int cond, const char* msg) { if (!cond) { printf("  FAIL: %s\n", msg); fails++; } }
static void set(char* d, const char* s) { while ((*d++ = *s++)) {} }
int main(void) {
    amni_x509_cert_t c;
    memset(&c, 0, sizeof(c));
    set(c.subject_cn, "example.com");
    ck(amni_x509_host_matches(&c, "example.com") == 1, "exact CN match");
    ck(amni_x509_host_matches(&c, "EXAMPLE.COM") == 1, "case-insensitive CN match");
    ck(amni_x509_host_matches(&c, "www.example.com") == 0, "CN no false subdomain match");
    memset(&c, 0, sizeof(c));
    set(c.subject_cn, "cloudflare");
    set(c.sans[0], "example.com");
    set(c.sans[1], "*.example.com");
    c.san_count = 2;
    ck(amni_x509_host_matches(&c, "example.com") == 1, "SAN exact match");
    ck(amni_x509_host_matches(&c, "www.example.com") == 1, "SAN wildcard one-label match");
    ck(amni_x509_host_matches(&c, "a.b.example.com") == 0, "SAN wildcard only one label");
    ck(amni_x509_host_matches(&c, "example.org") == 0, "SAN no cross-domain match");
    ck(amni_x509_host_matches(&c, "notexample.com") == 0, "SAN no suffix-confusion match");
    memset(&c, 0, sizeof(c));
    ck(amni_x509_host_matches(&c, "example.com") == 0, "empty cert never matches");
    ck(amni_x509_host_matches(&c, "") == 0, "empty host never matches");
    ck(amni_x509_epoch_ms(1970, 1, 1, 0, 0, 0) == 0ull, "epoch 1970-01-01 = 0");
    ck(amni_x509_epoch_ms(2000, 1, 1, 0, 0, 0) == 946684800000ull, "epoch 2000-01-01");
    ck(amni_x509_epoch_ms(2026, 1, 1, 0, 0, 0) == 1767225600000ull, "epoch 2026-01-01");
    ck(amni_x509_epoch_ms(2024, 3, 1, 0, 0, 0) == 1709251200000ull, "epoch 2024-03-01 (leap-year Feb)");
    ck(amni_x509_epoch_ms(2026, 6, 9, 12, 0, 0) > amni_x509_epoch_ms(2020, 1, 1, 0, 0, 0), "epoch ordering");
    if (fails == 0) printf("test_x509: ALL PASS (host-match + wildcard SAN + epoch converter)\n");
    else printf("test_x509: %d FAILED\n", fails);
    return fails ? 1 : 0;
}
