#include "amni_core/hivemq.h"
static void amhm_cp(char* d, const char* s, uint32_t m){ uint32_t i=0u; for(;i+1u<m&&s[i];++i) d[i]=s[i]; d[i]='\0'; }
void amni_hivemq_init(amni_hivemq_t* h){ h->n_sessions=0u; h->pubs_accepted=0u; h->rejected_session_expired=0u; }
uint32_t amni_hivemq_connect(amni_hivemq_t* h, const char* client, uint32_t keepalive){
  if(h->n_sessions>=AMNI_HIVEMQ_MAX_SESSIONS) return 0u;
  amni_hivemq_session_t* s=&h->sessions[h->n_sessions++]; amhm_cp(s->client,client,64u); s->keepalive=keepalive; s->counter=keepalive; s->expired=0u; return 1u;
}
uint32_t amni_hivemq_ping(amni_hivemq_t* h, uint32_t six){
  if(six>=h->n_sessions) return 0u; amni_hivemq_session_t* s=&h->sessions[six];
  s->counter=s->keepalive; return 1u;
}
uint32_t amni_hivemq_tick(amni_hivemq_t* h){
  uint32_t expired=0u;
  for(uint32_t i=0u;i<h->n_sessions;++i){ amni_hivemq_session_t* s=&h->sessions[i];
    if(s->expired) continue;
    if(s->counter==0u){ s->expired=1u; ++expired; continue; }
    --s->counter;
  }
  return expired;
}
uint32_t amni_hivemq_publish(amni_hivemq_t* h, uint32_t six){
  if(six>=h->n_sessions) return 0u; amni_hivemq_session_t* s=&h->sessions[six];
  if(s->expired){ ++h->rejected_session_expired; return 0u; }
  ++h->pubs_accepted; return 1u;
}
