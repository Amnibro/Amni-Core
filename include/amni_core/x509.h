#ifndef AMNI_CORE_X509_H
#define AMNI_CORE_X509_H
#include <stdint.h>
#define AMNI_X509_MAX_SIZE 8192u
#define AMNI_X509_CN_MAX 64u
#define AMNI_X509_SAN_MAX 8u
#define AMNI_X509_SERIAL_MAX 32u
#define AMNI_X509_TAG_SEQUENCE 0x30u
#define AMNI_X509_TAG_INTEGER 0x02u
#define AMNI_X509_TAG_UTCTIME 0x17u
#define AMNI_X509_TAG_GENTIME 0x18u
typedef struct{
    char subject_cn[AMNI_X509_CN_MAX];
    char issuer_cn[AMNI_X509_CN_MAX];
    char sans[AMNI_X509_SAN_MAX][AMNI_X509_CN_MAX];
    uint32_t san_count;
    uint8_t serial[AMNI_X509_SERIAL_MAX];
    uint32_t serial_len;
    uint64_t not_before_ms;
    uint64_t not_after_ms;
    uint32_t version;
    uint32_t valid;
}amni_x509_cert_t;
typedef struct{
    uint64_t parsed;
    uint64_t rejected_size;
    uint64_t rejected_tag;
    uint64_t rejected_length;
    uint64_t rejected_time;
}amni_x509_ctx_t;
void amni_x509_ctx_init(amni_x509_ctx_t* ctx);
int amni_x509_parse(amni_x509_ctx_t* ctx, const uint8_t* der, uint32_t len, amni_x509_cert_t* out);
int amni_x509_host_matches(const amni_x509_cert_t* cert, const char* host);
uint64_t amni_x509_epoch_ms(uint32_t year, uint32_t mo, uint32_t da, uint32_t hh, uint32_t mi, uint32_t se);
int amni_x509_tbs(const uint8_t* der, uint32_t len, const uint8_t** tbs, uint32_t* tbs_len);
int amni_x509_signature(const uint8_t* der, uint32_t len, const uint8_t** sig, uint32_t* sig_len);
int amni_x509_rsa_pubkey(const uint8_t* der, uint32_t len, const uint8_t** n, uint32_t* n_len, const uint8_t** e, uint32_t* e_len);
int amni_x509_ec_pubkey(const uint8_t* der, uint32_t len, uint8_t x[48], uint8_t y[48], int* coordlen);
int amni_x509_ecdsa_sig(const uint8_t* sig, uint32_t sig_len, uint8_t r[48], uint8_t s[48], int coordlen);
int amni_x509_sigalg(const uint8_t* der, uint32_t len);
#endif
