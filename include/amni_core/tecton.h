#ifndef AMNI_CORE_TECTON_H
#define AMNI_CORE_TECTON_H
#include <stdint.h>
#define AMNI_TCT_MAX 16u
typedef struct { uint32_t feat_id; uint32_t event_ts; } amni_tct_feat_t;
typedef struct { amni_tct_feat_t f[AMNI_TCT_MAX]; uint32_t n; uint32_t read; uint32_t rejected_point_in_time; } amni_tct_t;
void amni_tct_init(amni_tct_t* t);
uint32_t amni_tct_ingest(amni_tct_t* t, uint32_t feat_id, uint32_t event_ts);
uint32_t amni_tct_read(amni_tct_t* t, uint32_t feat_id, uint32_t query_ts);
#endif
