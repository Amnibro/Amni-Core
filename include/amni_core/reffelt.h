/*
 * Amni-Core OS -- Reffelt-256 SPN Block Cipher
 *
 * 16-round Substitution-Permutation Network adapted from amni-crypt.
 * AES-derived S-box + T-table MDS transform + SHAKE-256 shadow stream.
 * 256-byte blocks, 512-bit key.
 */

#ifndef AMNI_CORE_REFFELT_H
#define AMNI_CORE_REFFELT_H

#include <stdint.h>
#include "amni_core/keccak.h"

#define AMNI_REFFELT_BLOCK_SIZE  256u  /* 256 bytes per block */
#define AMNI_REFFELT_ROUNDS       16u
#define AMNI_REFFELT_KEY_SIZE     64u  /* 512-bit key */
#define AMNI_REFFELT_GRID_W        8u  /* 8x8 grid of 4-byte tuples */
#define AMNI_REFFELT_GRID_H        8u

typedef struct {
    uint8_t            key[AMNI_REFFELT_KEY_SIZE];
    amni_keccak_ctx_t  shadow_sponge;   /* SHAKE-256 for shadow stream */
    uint32_t           block_count;
} amni_reffelt_ctx_t;

/* Initialise cipher with a 64-byte key. Sets up SHAKE-256 shadow sponge. */
void amni_reffelt_init(amni_reffelt_ctx_t* ctx,
                       const uint8_t key[AMNI_REFFELT_KEY_SIZE]);

/* Encrypt data in 256-byte blocks. len must be a multiple of 256.
 * in and out may be the same buffer (in-place). */
void amni_reffelt_encrypt(amni_reffelt_ctx_t* ctx,
                          const uint8_t* in, uint8_t* out, uint32_t len);

/* Decrypt data in 256-byte blocks. len must be a multiple of 256.
 * in and out may be the same buffer (in-place). */
void amni_reffelt_decrypt(amni_reffelt_ctx_t* ctx,
                          const uint8_t* in, uint8_t* out, uint32_t len);

#endif /* AMNI_CORE_REFFELT_H */
