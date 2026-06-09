#include "amni_core/bitcoin.h"
void amni_btc_init(amni_btc_t* b){ b->n_utxos=0u; b->spends_ok=0u; b->rejected_double_spend=0u; }
uint32_t amni_btc_add_utxo(amni_btc_t* b, uint32_t txid, uint32_t vout, uint32_t value){
  if(b->n_utxos>=AMNI_BTC_MAX_UTXO) return 0u;
  amni_btc_utxo_t* u=&b->utxos[b->n_utxos++]; u->txid=txid; u->vout=vout; u->value=value; u->spent=0u; return 1u;
}
uint32_t amni_btc_spend(amni_btc_t* b, uint32_t txid, uint32_t vout){
  for(uint32_t i=0u;i<b->n_utxos;++i){ amni_btc_utxo_t* u=&b->utxos[i];
    if(u->txid==txid && u->vout==vout){
      if(u->spent){ ++b->rejected_double_spend; return 0u; }
      u->spent=1u; ++b->spends_ok; return 1u;
    }
  }
  return 0u;
}
