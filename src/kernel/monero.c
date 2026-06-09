#include "amni_core/monero.h"
static uint32_t amxmr_seen(amni_xmr_t* x, uint32_t ki){ for(uint32_t i=0u;i<x->n_images;++i) if(x->images[i].key_image==ki) return 1u; return 0u; }
void amni_xmr_init(amni_xmr_t* x){ x->n_images=0u; x->n_txs=0u; x->accepted=0u; x->rejected_key_image_seen=0u; }
uint32_t amni_xmr_submit(amni_xmr_t* x, uint32_t tx_id, uint32_t key_image){
  if(amxmr_seen(x,key_image)){ ++x->rejected_key_image_seen; return 0u; }
  if(x->n_images>=AMNI_XMR_MAX_KEYIMAGES) return 0u;
  if(x->n_txs>=AMNI_XMR_MAX_TXS) return 0u;
  x->images[x->n_images++].key_image=key_image;
  amni_xmr_tx_t* t=&x->txs[x->n_txs++]; t->tx_id=tx_id; t->key_image=key_image;
  ++x->accepted; return 1u;
}
