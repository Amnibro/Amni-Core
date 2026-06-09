#ifndef AMNI_CORE_CHACHA20POLY1305_H
#define AMNI_CORE_CHACHA20POLY1305_H
#include <stdint.h>
#define AMNI_AEAD_KEY_LEN   32u
#define AMNI_AEAD_NONCE_LEN 12u
#define AMNI_AEAD_TAG_LEN   16u
void amni_chacha20_block(const uint8_t key[32], uint32_t counter, const uint8_t nonce[12], uint8_t out[64]);
void amni_chacha20_xor(const uint8_t key[32], uint32_t counter, const uint8_t nonce[12], const uint8_t* in, uint8_t* out, uint32_t len);
void amni_poly1305(const uint8_t key[32], const uint8_t* msg, uint32_t len, uint8_t tag[16]);
void amni_aead_chacha20poly1305_seal(const uint8_t key[32], const uint8_t nonce[12], const uint8_t* aad, uint32_t aad_len, const uint8_t* plain, uint32_t plen, uint8_t* cipher_out, uint8_t tag_out[16]);
int  amni_aead_chacha20poly1305_open(const uint8_t key[32], const uint8_t nonce[12], const uint8_t* aad, uint32_t aad_len, const uint8_t* cipher, uint32_t clen, const uint8_t tag[16], uint8_t* plain_out);
#endif
