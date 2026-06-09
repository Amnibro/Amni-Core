#ifndef AMNI_CORE_STITCH_H
#define AMNI_CORE_STITCH_H
#include <stdint.h>
#define AMNI_STC_MAX 16u
typedef struct { uint32_t stream_id; uint32_t source_rows; uint32_t target_rows; uint32_t max_delta; } amni_stc_stream_t;
typedef struct { amni_stc_stream_t s[AMNI_STC_MAX]; uint32_t n; uint32_t replicated; uint32_t rejected_rowcount_drift; } amni_stc_t;
void amni_stc_init(amni_stc_t* st);
uint32_t amni_stc_configure(amni_stc_t* st, uint32_t stream_id, uint32_t max_delta);
uint32_t amni_stc_replicate(amni_stc_t* st, uint32_t stream_id, uint32_t source_rows, uint32_t target_rows);
#endif
