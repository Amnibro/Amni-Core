#include "amni_core/zipkin.h"
void amni_zpk_init(amni_zpk_t* z, uint32_t sample_rate){ z->n_spans=0u; z->sample_rate=(sample_rate>100u)?100u:sample_rate; z->seen=0u; z->recorded=0u; z->rejected_sampled_out=0u; }
uint32_t amni_zpk_record(amni_zpk_t* z, uint32_t span_id){
  ++z->seen;
  if(z->sample_rate<100u && (span_id%100u)>=z->sample_rate){ ++z->rejected_sampled_out; return 0u; }
  if(z->n_spans>=AMNI_ZPK_MAX_SPANS) return 0u;
  z->spans[z->n_spans++].span_id=span_id; ++z->recorded; return 1u;
}
