#ifndef AMNI_CORE_ETHEREUM_H
#define AMNI_CORE_ETHEREUM_H
#include <stdint.h>
#define AMNI_ETH_MAX_ACCOUNTS 64u
typedef struct { uint32_t addr; uint32_t balance; uint32_t nonce; } amni_eth_acct_t;
typedef struct { amni_eth_acct_t accts[AMNI_ETH_MAX_ACCOUNTS]; uint32_t n_accts; uint32_t txs_ok; uint32_t rejected_out_of_gas; } amni_eth_t;
void amni_eth_init(amni_eth_t*);
uint32_t amni_eth_create_acct(amni_eth_t*, uint32_t, uint32_t);
uint32_t amni_eth_send_tx(amni_eth_t*, uint32_t, uint32_t, uint32_t, uint32_t);
#endif
