#ifndef AMNI_CORE_AIRBYTE_H
#define AMNI_CORE_AIRBYTE_H
#include <stdint.h>
#define AMNI_ABT_MAX 16u
typedef struct { uint32_t conn_id; uint32_t token_exp; } amni_abt_conn_t;
typedef struct { amni_abt_conn_t c[AMNI_ABT_MAX]; uint32_t n; uint32_t synced; uint32_t rejected_token_expired; } amni_abt_t;
void amni_abt_init(amni_abt_t* a);
uint32_t amni_abt_register(amni_abt_t* a, uint32_t conn_id, uint32_t token_exp);
uint32_t amni_abt_sync(amni_abt_t* a, uint32_t conn_id, uint32_t now);
#endif
