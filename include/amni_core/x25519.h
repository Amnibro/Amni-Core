#ifndef AMNI_CORE_X25519_H
#define AMNI_CORE_X25519_H
#include <stdint.h>
int amni_x25519(uint8_t out[32], const uint8_t scalar[32], const uint8_t point[32]);
int amni_x25519_base(uint8_t out[32], const uint8_t scalar[32]);
#endif
