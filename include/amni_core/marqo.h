#ifndef AMNI_CORE_MARQO_H
#define AMNI_CORE_MARQO_H
#include <stdint.h>
#define AMNI_MQ_MAX 16u
typedef struct { uint32_t index_id; uint32_t model_hash; } amni_mq_index_t;
typedef struct { amni_mq_index_t x[AMNI_MQ_MAX]; uint32_t n; uint32_t queried; uint32_t rejected_model_hash; } amni_mq_t;
void amni_mq_init(amni_mq_t* m);
uint32_t amni_mq_pin(amni_mq_t* m, uint32_t index_id, uint32_t model_hash);
uint32_t amni_mq_search(amni_mq_t* m, uint32_t index_id, uint32_t query_model_hash);
#endif
