#include "amni_core/wireguard_hub.h"
void amni_wghub_init(amni_wghub_t* w){ w->n_peers=0u; w->forwards=0u; w->rejected_not_allowed=0u; }
uint32_t amni_wghub_add_peer(amni_wghub_t* w, uint32_t pubkey){
  if(w->n_peers>=AMNI_WGHUB_MAX_PEERS) return 0u;
  amni_wghub_peer_t* p=&w->peers[w->n_peers++]; p->pubkey=pubkey; p->n_prefixes=0u; return 1u;
}
uint32_t amni_wghub_add_prefix(amni_wghub_t* w, uint32_t peer, uint32_t prefix, uint32_t mask){
  if(peer>=w->n_peers) return 0u; amni_wghub_peer_t* p=&w->peers[peer];
  if(p->n_prefixes>=AMNI_WGHUB_MAX_PREFIXES) return 0u;
  p->prefixes[p->n_prefixes]=prefix; p->masks[p->n_prefixes]=mask; ++p->n_prefixes; return 1u;
}
uint32_t amni_wghub_forward(amni_wghub_t* w, uint32_t src_ip, uint32_t dst_ip){
  (void)dst_ip;
  for(uint32_t i=0u;i<w->n_peers;++i){ amni_wghub_peer_t* p=&w->peers[i];
    for(uint32_t j=0u;j<p->n_prefixes;++j){
      if((src_ip & p->masks[j]) == (p->prefixes[j] & p->masks[j])){ ++w->forwards; return 1u; }
    }
  }
  ++w->rejected_not_allowed; return 0u;
}
