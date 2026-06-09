#ifndef AMNI_CORE_HIGHTOUCH_H
#define AMNI_CORE_HIGHTOUCH_H
#include <stdint.h>
#define AMNI_HTC_MAX 16u
typedef struct { uint32_t dest_id; uint32_t schema_hash; } amni_htc_dest_t;
typedef struct { amni_htc_dest_t d[AMNI_HTC_MAX]; uint32_t n; uint32_t activated; uint32_t rejected_dest_schema_drift; } amni_htc_t;
void amni_htc_init(amni_htc_t* h);
uint32_t amni_htc_register(amni_htc_t* h, uint32_t dest_id, uint32_t schema_hash);
uint32_t amni_htc_activate(amni_htc_t* h, uint32_t dest_id, uint32_t observed_hash);
#endif
