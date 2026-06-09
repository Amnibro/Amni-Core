#ifndef AMNI_CORE_AESGCM_H
#define AMNI_CORE_AESGCM_H
#include <stdint.h>
void amni_aes128_block(const uint8_t key[16], const uint8_t in[16], uint8_t out[16]);
void amni_aes128_gcm_encrypt(const uint8_t key[16], const uint8_t iv[12], const uint8_t* aad, uint32_t aad_len, const uint8_t* pt, uint32_t pt_len, uint8_t* ct, uint8_t tag[16]);
int amni_aes128_gcm_decrypt(const uint8_t key[16], const uint8_t iv[12], const uint8_t* aad, uint32_t aad_len, const uint8_t* ct, uint32_t ct_len, const uint8_t tag[16], uint8_t* pt);
#endif
