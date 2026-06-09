#ifndef AMNI_CORE_EC_P256_H
#define AMNI_CORE_EC_P256_H
#include <stdint.h>
int amni_ecdsa_p256_verify(const uint8_t Qx[32], const uint8_t Qy[32], const uint8_t hash[32], const uint8_t r[32], const uint8_t s[32]);
#endif
