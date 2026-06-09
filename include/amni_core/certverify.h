#ifndef AMNI_CORE_CERTVERIFY_H
#define AMNI_CORE_CERTVERIFY_H
#include <stdint.h>
typedef struct { const uint8_t* der; uint32_t len; } amni_cert_t;
int amni_cert_signed_by(const uint8_t* child, uint32_t child_len, const uint8_t* issuer, uint32_t issuer_len);
int amni_cert_verify_chain(const amni_cert_t* chain, int count, const char* host, uint64_t now_ms, const amni_cert_t* roots, int nroots);
#endif
