#include "amni_core/nsq.h"
static amni_nsq_channel_t* amnsq_find(amni_nsq_t* n, uint32_t cid){ for(uint32_t i=0u;i<n->n_channels;++i) if(n->channels[i].channel_id==cid) return &n->channels[i]; return 0; }
void amni_nsq_init(amni_nsq_t* n){ n->n_channels=0u; n->delivered=0u; n->rejected_channel_closed=0u; }
uint32_t amni_nsq_open(amni_nsq_t* n, uint32_t cid){
  if(n->n_channels>=AMNI_NSQ_MAX_CHANNELS) return 0u;
  n->channels[n->n_channels].channel_id=cid; n->channels[n->n_channels].open=1u; ++n->n_channels; return 1u;
}
uint32_t amni_nsq_close(amni_nsq_t* n, uint32_t cid){ amni_nsq_channel_t* c=amnsq_find(n,cid); return c?(c->open=0u,1u):0u; }
uint32_t amni_nsq_deliver(amni_nsq_t* n, uint32_t cid){
  amni_nsq_channel_t* c=amnsq_find(n,cid); if(!c) return 0u;
  if(!c->open){ ++n->rejected_channel_closed; return 0u; }
  ++n->delivered; return 1u;
}
