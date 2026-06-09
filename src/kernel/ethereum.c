#include "amni_core/ethereum.h"
static amni_eth_acct_t* ameth_find(amni_eth_t* e, uint32_t addr){ for(uint32_t i=0u;i<e->n_accts;++i) if(e->accts[i].addr==addr) return &e->accts[i]; return 0; }
void amni_eth_init(amni_eth_t* e){ e->n_accts=0u; e->txs_ok=0u; e->rejected_out_of_gas=0u; }
uint32_t amni_eth_create_acct(amni_eth_t* e, uint32_t addr, uint32_t balance){
  if(e->n_accts>=AMNI_ETH_MAX_ACCOUNTS) return 0u;
  amni_eth_acct_t* a=&e->accts[e->n_accts++]; a->addr=addr; a->balance=balance; a->nonce=0u; return 1u;
}
uint32_t amni_eth_send_tx(amni_eth_t* e, uint32_t from, uint32_t to, uint32_t value, uint32_t gas){
  if(gas<21000u){ ++e->rejected_out_of_gas; return 0u; }
  amni_eth_acct_t* fa=ameth_find(e,from); amni_eth_acct_t* ta=ameth_find(e,to);
  if(!fa||!ta) return 0u;
  if(fa->balance<value) return 0u;
  fa->balance-=value; ta->balance+=value; ++fa->nonce; ++e->txs_ok; return 1u;
}
