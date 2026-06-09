#ifndef AMNI_CORE_ZIPKIN_H
#define AMNI_CORE_ZIPKIN_H
#include <stdint.h>
#define AMNI_ZPK_MAX_SPANS 32u
typedef struct { uint32_t span_id; } amni_zpk_span_t;
typedef struct { amni_zpk_span_t spans[AMNI_ZPK_MAX_SPANS]; uint32_t n_spans; uint32_t sample_rate; uint32_t seen; uint32_t recorded; uint32_t rejected_sampled_out; } amni_zpk_t;
void amni_zpk_init(amni_zpk_t*, uint32_t);
uint32_t amni_zpk_record(amni_zpk_t*, uint32_t);
#endif
