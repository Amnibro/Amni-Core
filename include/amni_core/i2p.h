#ifndef AMNI_CORE_I2P_H
#define AMNI_CORE_I2P_H
#include <stdint.h>
#define AMNI_I2P_MAX_PAIRS 16u
typedef struct { uint32_t dest; uint32_t in_hs; uint32_t out_hs; } amni_i2p_pair_t;
typedef struct { amni_i2p_pair_t pairs[AMNI_I2P_MAX_PAIRS]; uint32_t n_pairs; uint32_t sends_total; uint32_t rejected_not_ready; } amni_i2p_t;
void amni_i2p_init(amni_i2p_t*);
uint32_t amni_i2p_create(amni_i2p_t*, uint32_t);
uint32_t amni_i2p_handshake_in(amni_i2p_t*, uint32_t);
uint32_t amni_i2p_handshake_out(amni_i2p_t*, uint32_t);
uint32_t amni_i2p_send(amni_i2p_t*, uint32_t);
#endif
