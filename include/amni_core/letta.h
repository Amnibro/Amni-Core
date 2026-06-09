#ifndef AMNI_CORE_LETTA_H
#define AMNI_CORE_LETTA_H
#include <stdint.h>
#define AMNI_LTA_MAX 16u
typedef struct { uint32_t block_id; uint32_t last_touch_ts; uint32_t ttl; } amni_lta_block_t;
typedef struct { amni_lta_block_t b[AMNI_LTA_MAX]; uint32_t n; uint32_t recalled; uint32_t rejected_ttl_expired; } amni_lta_t;
void amni_lta_init(amni_lta_t* l);
uint32_t amni_lta_store(amni_lta_t* l, uint32_t block_id, uint32_t now_ts, uint32_t ttl);
uint32_t amni_lta_recall(amni_lta_t* l, uint32_t block_id, uint32_t now_ts);
#endif
