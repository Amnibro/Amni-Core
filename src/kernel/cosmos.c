#include "amni_core/cosmos.h"
void amni_cosmos_init(amni_cosmos_t* c){ c->n_channels=0u; c->packets_total=0u; c->rejected_no_channel=0u; }
uint32_t amni_cosmos_open_channel(amni_cosmos_t* c, uint32_t src, uint32_t dst){
  if(c->n_channels>=AMNI_COSMOS_MAX_CHANNELS) return 0u;
  amni_cosmos_chan_t* ch=&c->channels[c->n_channels++]; ch->src_chain=src; ch->dst_chain=dst; ch->open=1u; ch->n_packets=0u; return 1u;
}
uint32_t amni_cosmos_close_channel(amni_cosmos_t* c, uint32_t ix){
  if(ix>=c->n_channels) return 0u; c->channels[ix].open=0u; return 1u;
}
uint32_t amni_cosmos_send_packet(amni_cosmos_t* c, uint32_t ix){
  if(ix>=c->n_channels){ ++c->rejected_no_channel; return 0u; }
  if(!c->channels[ix].open){ ++c->rejected_no_channel; return 0u; }
  if(c->channels[ix].n_packets>=AMNI_COSMOS_MAX_PACKETS) return 0u;
  ++c->channels[ix].n_packets; ++c->packets_total; return 1u;
}
