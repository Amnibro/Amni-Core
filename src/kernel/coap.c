#include "amni_core/coap.h"
static void amcp_cp(char* d, const char* s, uint32_t m){ uint32_t i=0u; for(;i+1u<m&&s[i];++i) d[i]=s[i]; d[i]='\0'; }
void amni_coap_init(amni_coap_t* c){ c->n_eps=0u; c->acks_total=0u; c->rejected_not_confirmed=0u; }
uint32_t amni_coap_endpoint(amni_coap_t* c, const char* path){
  if(c->n_eps>=AMNI_COAP_MAX_EPS) return 0u;
  amni_coap_ep_t* e=&c->eps[c->n_eps++]; amcp_cp(e->path,path,64u); e->n_msgs=0u; return 1u;
}
uint32_t amni_coap_send(amni_coap_t* c, uint32_t ep, uint32_t mid, uint32_t con){
  if(ep>=c->n_eps) return 0u; amni_coap_ep_t* e=&c->eps[ep];
  if(e->n_msgs>=AMNI_COAP_MAX_MSGS) return 0u;
  amni_coap_msg_t* m=&e->msgs[e->n_msgs++]; m->mid=mid; m->confirmable=con?1u:0u; m->acked=0u; return 1u;
}
uint32_t amni_coap_ack(amni_coap_t* c, uint32_t ep, uint32_t mid){
  if(ep>=c->n_eps) return 0u; amni_coap_ep_t* e=&c->eps[ep];
  for(uint32_t i=0u;i<e->n_msgs;++i) if(e->msgs[i].mid==mid && e->msgs[i].confirmable){ e->msgs[i].acked=1u; ++c->acks_total; return 1u; }
  return 0u;
}
uint32_t amni_coap_fetch(amni_coap_t* c, uint32_t ep, uint32_t mid){
  if(ep>=c->n_eps) return 0u; amni_coap_ep_t* e=&c->eps[ep];
  for(uint32_t i=0u;i<e->n_msgs;++i) if(e->msgs[i].mid==mid){
    if(e->msgs[i].confirmable && !e->msgs[i].acked){ ++c->rejected_not_confirmed; return 0u; }
    return 1u;
  }
  return 0u;
}
