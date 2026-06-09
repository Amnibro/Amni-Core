#ifndef AMNI_CORE_BITCOIN_H
#define AMNI_CORE_BITCOIN_H
#include <stdint.h>
#define AMNI_BTC_MAX_UTXO 256u
typedef struct { uint32_t txid; uint32_t vout; uint32_t value; uint32_t spent; } amni_btc_utxo_t;
typedef struct { amni_btc_utxo_t utxos[AMNI_BTC_MAX_UTXO]; uint32_t n_utxos; uint32_t spends_ok; uint32_t rejected_double_spend; } amni_btc_t;
void amni_btc_init(amni_btc_t*);
uint32_t amni_btc_add_utxo(amni_btc_t*, uint32_t, uint32_t, uint32_t);
uint32_t amni_btc_spend(amni_btc_t*, uint32_t, uint32_t);
#endif
