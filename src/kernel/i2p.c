#include "amni_core/i2p.h"
void amni_i2p_init(amni_i2p_t* i){ i->n_pairs=0u; i->sends_total=0u; i->rejected_not_ready=0u; }
uint32_t amni_i2p_create(amni_i2p_t* i, uint32_t dest){
  if(i->n_pairs>=AMNI_I2P_MAX_PAIRS) return 0u;
  amni_i2p_pair_t* p=&i->pairs[i->n_pairs++]; p->dest=dest; p->in_hs=0u; p->out_hs=0u; return 1u;
}
uint32_t amni_i2p_handshake_in(amni_i2p_t* i, uint32_t pix){
  if(pix>=i->n_pairs) return 0u; i->pairs[pix].in_hs=1u; return 1u;
}
uint32_t amni_i2p_handshake_out(amni_i2p_t* i, uint32_t pix){
  if(pix>=i->n_pairs) return 0u; i->pairs[pix].out_hs=1u; return 1u;
}
uint32_t amni_i2p_send(amni_i2p_t* i, uint32_t pix){
  if(pix>=i->n_pairs) return 0u; amni_i2p_pair_t* p=&i->pairs[pix];
  if(!(p->in_hs && p->out_hs)){ ++i->rejected_not_ready; return 0u; }
  ++i->sends_total; return 1u;
}
