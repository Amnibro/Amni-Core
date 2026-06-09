#ifndef AMNI_CORE_AGE_CRYPTO_H
#define AMNI_CORE_AGE_CRYPTO_H
#include <stdint.h>
#define AMNI_AGE_MAX_CTS 16u
#define AMNI_AGE_MAX_RECIPS 8u
typedef struct { uint32_t recipients[AMNI_AGE_MAX_RECIPS]; uint32_t n_recips; uint32_t payload; } amni_age_ct_t;
typedef struct { amni_age_ct_t cts[AMNI_AGE_MAX_CTS]; uint32_t n_cts; uint32_t decrypts; uint32_t rejected_no_recipient; } amni_age_t;
void amni_age_init(amni_age_t*);
uint32_t amni_age_encrypt(amni_age_t*, uint32_t, const uint32_t*, uint32_t);
uint32_t amni_age_decrypt(amni_age_t*, uint32_t, uint32_t);
#endif
