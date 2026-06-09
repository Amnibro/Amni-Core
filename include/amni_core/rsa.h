#ifndef AMNI_CORE_RSA_H
#define AMNI_CORE_RSA_H
#include <stdint.h>
int amni_rsa_pkcs1_sha256_verify(const uint8_t* n, uint32_t n_len, const uint8_t* e, uint32_t e_len, const uint8_t* sig, uint32_t sig_len, const uint8_t hash[32]);
#endif
