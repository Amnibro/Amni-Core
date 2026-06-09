#ifndef AMNI_CORE_MONERO_H
#define AMNI_CORE_MONERO_H
#include <stdint.h>
#define AMNI_XMR_MAX_KEYIMAGES 256u
#define AMNI_XMR_MAX_TXS 16u
typedef struct { uint32_t key_image; } amni_xmr_ki_t;
typedef struct { uint32_t tx_id; uint32_t key_image; } amni_xmr_tx_t;
typedef struct { amni_xmr_ki_t images[AMNI_XMR_MAX_KEYIMAGES]; uint32_t n_images; amni_xmr_tx_t txs[AMNI_XMR_MAX_TXS]; uint32_t n_txs; uint32_t accepted; uint32_t rejected_key_image_seen; } amni_xmr_t;
void amni_xmr_init(amni_xmr_t*);
uint32_t amni_xmr_submit(amni_xmr_t*, uint32_t, uint32_t);
#endif
