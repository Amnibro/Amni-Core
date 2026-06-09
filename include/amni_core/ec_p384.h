#ifndef AMNI_CORE_EC_P384_H
#define AMNI_CORE_EC_P384_H
#include <stdint.h>
int amni_ecdsa_p384_verify(const uint8_t Qx[48], const uint8_t Qy[48], const uint8_t hash[48], const uint8_t r[48], const uint8_t s[48]);
#endif
